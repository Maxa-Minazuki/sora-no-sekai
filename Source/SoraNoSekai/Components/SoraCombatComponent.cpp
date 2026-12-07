#include "Components/SoraCombatComponent.h"
#include "Components/SoraAttributeComponent.h"
#include "Characters/SoraPlayerCharacter.h"
#include "FX/SoraFXActor.h"
#include "Engine/OverlapResult.h"
#include "Animation/SoraAnimInstance.h"
#include "Combat/SoraWeapon.h"
#include "Core/SoraAudio.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "CollisionQueryParams.h"
#include "DrawDebugHelpers.h"

static TAutoConsoleVariable<int32> CVarSoraDebugHits(
	TEXT("sora.DebugHits"), 0, TEXT("Draw melee hit spheres (1 = on)."));

USoraCombatComponent::USoraCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	// Defaults so combat works before any animation is assigned (editable in the editor).
	FSoraAttackData A;
	A.AnimKey = TEXT("Light0"); A.Damage = 18.f; A.Duration = 0.55f; A.HitTime = 0.22f;
	LightCombo.Add(A);
	A.AnimKey = TEXT("Light1"); A.Damage = 22.f; A.Duration = 0.6f; A.HitTime = 0.25f;
	LightCombo.Add(A);
	A.AnimKey = TEXT("Light2"); A.Damage = 34.f; A.Duration = 0.8f; A.HitTime = 0.36f; A.Lunge = 450.f; A.Radius = 120.f;
	LightCombo.Add(A);

	HeavyAttack.AnimKey = TEXT("Heavy");
	HeavyAttack.Damage = 55.f;
	HeavyAttack.StaminaCost = 25.f;
	HeavyAttack.Duration = 0.9f;
	HeavyAttack.HitTime = 0.45f;
	HeavyAttack.Radius = 140.f;
	HeavyAttack.Lunge = 350.f;
}

void USoraCombatComponent::BeginPlay()
{
	Super::BeginPlay();
}

USoraAttributeComponent* USoraCombatComponent::GetAttributes() const
{
	return GetOwner() ? GetOwner()->FindComponentByClass<USoraAttributeComponent>() : nullptr;
}

void USoraCombatComponent::RequestLightAttack()
{
	if (bIsDodging || LightCombo.Num() == 0)
	{
		return;
	}
	if (bIsAttacking)
	{
		bComboQueued = true; // buffered input: next hit fires when this one ends
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - LastAttackEndTime > ComboResetTime)
	{
		ComboIndex = 0;
	}
	StartAttack(LightCombo[ComboIndex]);
	ComboIndex = (ComboIndex + 1) % LightCombo.Num();
}

void USoraCombatComponent::RequestHeavyAttack()
{
	if (IsBusy())
	{
		return;
	}
	ComboIndex = 0;
	StartAttack(HeavyAttack);
}

void USoraCombatComponent::SetWeapon(USoraWeapon* NewWeapon)
{
	Weapon = NewWeapon;
	if (Weapon)
	{
		SlashColor = Weapon->GetSlashColor();
	}
}

void USoraCombatComponent::StartAttack(const FSoraAttackData& InAttack)
{
	// The weapon shapes the swing: heavier blades are slower but reach further and hit harder.
	FSoraAttackData Attack = InAttack;
	if (Weapon)
	{
		const float Speed = Weapon->GetSpeedMultiplier();
		Attack.Duration /= Speed;
		Attack.HitTime /= Speed;
		Attack.Damage *= Weapon->GetDamageMultiplier();
		Attack.Range *= Weapon->GetReachMultiplier();
		Attack.Radius *= Weapon->GetReachMultiplier();
	}

	USoraAttributeComponent* Attributes = GetAttributes();
	if (Attributes && !Attributes->SpendStamina(Attack.StaminaCost))
	{
		bComboQueued = false;
		return;
	}

	CurrentAttack = Attack;
	bIsAttacking = true;
	bComboQueued = false;

	if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		if (ASoraCharacterBase* SoraChar = Cast<ASoraCharacterBase>(Character))
		{
			SoraChar->PlayAnim(Attack.AnimKey, Attack.Duration + 0.15f);
			USoraAudioSubsystem::Play(this, TEXT("swing"), Character->GetActorLocation(), 0.7f);
		}
		if (Attack.Lunge > 0.f)
		{
			Character->LaunchCharacter(Character->GetActorForwardVector() * Attack.Lunge, true, false);
		}
	}

	FTimerManager& Timers = GetWorld()->GetTimerManager();
	Timers.SetTimer(HitTimer, this, &USoraCombatComponent::PerformHit, FMath::Max(0.01f, Attack.HitTime), false);
	Timers.SetTimer(AttackEndTimer, this, &USoraCombatComponent::FinishAttack, FMath::Max(0.05f, Attack.Duration), false);
}

void USoraCombatComponent::PerformHit()
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	const FVector Forward = Owner->GetActorForwardVector();
	const FVector Center = Owner->GetActorLocation() + Forward * CurrentAttack.Range * 0.75f;

	// Slash trail across the front of the attacker
	const float Tilt = (ComboIndex % 2 == 0) ? 25.f : -25.f;
	ASoraFXActor::SpawnSlash(GetWorld(), Owner->GetActorLocation() + Forward * 90.f + FVector(0.f, 0.f, 20.f),
		Owner->GetActorRotation() + FRotator(0.f, 0.f, Tilt), CurrentAttack.Radius * 2.6f, SlashColor);

	if (CVarSoraDebugHits.GetValueOnGameThread() > 0)
	{
		DrawDebugSphere(GetWorld(), Center, CurrentAttack.Radius, 12, FColor::Red, false, 0.5f);
	}

	DealDamageInSphere(Center, CurrentAttack.Radius + CurrentAttack.Range * 0.35f, CurrentAttack.Damage,
		CurrentAttack.Damage > 40.f ? 500.f : 0.f);
}

int32 USoraCombatComponent::DealDamageInSphere(const FVector& Center, float Radius, float BaseDamage, float Knockback)
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return 0;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(SoraMelee), false, Owner);
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);

	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, ObjectParams,
		FCollisionShape::MakeSphere(Radius), Params);

	const USoraAttributeComponent* MyAttributes = GetAttributes();
	const float Multiplier = MyAttributes ? MyAttributes->GetAttackMultiplier() : 1.f;

	int32 NumHit = 0;
	TSet<AActor*> AlreadyHit;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Target = Overlap.GetActor();
		if (!Target || Target == Owner || AlreadyHit.Contains(Target))
		{
			continue;
		}
		AlreadyHit.Add(Target);

		// Same team (e.g. enemy hitting enemy) is ignored via tags.
		if (Owner->Tags.Num() > 0 && Target->Tags.Num() > 0 && Owner->Tags[0] == Target->Tags[0])
		{
			continue;
		}

		const USoraCombatComponent* TargetCombat = Target->FindComponentByClass<USoraCombatComponent>();
		if (TargetCombat && TargetCombat->IsInvulnerable())
		{
			continue; // perfect dodge
		}
		if (const ASoraPlayerCharacter* Listener = Cast<ASoraPlayerCharacter>(Target); Listener && Listener->IsInDialogue())
		{
			continue; // nobody is hurt mid-conversation
		}

		USoraAttributeComponent* TargetAttributes = Target->FindComponentByClass<USoraAttributeComponent>();
		if (!TargetAttributes || !TargetAttributes->IsAlive())
		{
			continue;
		}

		const float Applied = TargetAttributes->ApplyDamage(BaseDamage * Multiplier, Owner);
		if (Applied <= 0.f)
		{
			continue;
		}
		++NumHit;
		OnHitLanded.Broadcast(Target, Applied);
		USoraAudioSubsystem::Play(this, Applied > 40.f ? TEXT("hit_heavy") : TEXT("hit"), Target->GetActorLocation(), 0.9f);
		if (Weapon)
		{
			Weapon->OnHit(Owner, Target, Applied); // element effect (Bridge implementor)
		}

		// --- Hit feedback ---
		const FVector HitPoint = Target->GetActorLocation() + FVector(0.f, 0.f, 30.f);
		ASoraFXActor::SpawnBurst(GetWorld(), HitPoint, 25.f + Applied * 0.5f, SlashColor, 0.16f);

		if (Knockback > 0.f)
		{
			if (ACharacter* TargetChar = Cast<ACharacter>(Target))
			{
				const FVector Dir = (Target->GetActorLocation() - Owner->GetActorLocation()).GetSafeNormal2D();
				TargetChar->LaunchCharacter(Dir * Knockback + FVector(0.f, 0.f, 220.f), true, true);
			}
		}

		// Hit-stop: freeze both fighters for a few frames so blows feel heavy.
		const float Freeze = FMath::Clamp(Applied / 400.f, 0.04f, 0.11f);
		Owner->CustomTimeDilation = 0.05f;
		Target->CustomTimeDilation = 0.05f;
		TWeakObjectPtr<AActor> WeakOwner = Owner, WeakTarget = Target;
		FTimerHandle Unfreeze;
		GetWorld()->GetTimerManager().SetTimer(Unfreeze, [WeakOwner, WeakTarget]()
		{
			if (WeakOwner.IsValid()) WeakOwner->CustomTimeDilation = 1.f;
			if (WeakTarget.IsValid()) WeakTarget->CustomTimeDilation = 1.f;
		}, Freeze, false);

		if (ASoraPlayerCharacter* Hero = Cast<ASoraPlayerCharacter>(Owner))
		{
			Hero->AddCameraShake(FMath::Clamp(Applied / 30.f, 0.4f, 2.f));
		}
		else if (ASoraPlayerCharacter* HitHero = Cast<ASoraPlayerCharacter>(Target))
		{
			HitHero->AddCameraShake(1.5f);
		}
	}
	return NumHit;
}

void USoraCombatComponent::FinishAttack()
{
	bIsAttacking = false;
	LastAttackEndTime = GetWorld()->GetTimeSeconds();

	if (bComboQueued)
	{
		bComboQueued = false;
		RequestLightAttack();
	}
}

void USoraCombatComponent::RequestDodge(FVector WorldDirection)
{
	if (bIsDodging)
	{
		return;
	}

	ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Character)
	{
		return;
	}

	USoraAttributeComponent* Attributes = GetAttributes();
	if (Attributes && !Attributes->SpendStamina(DodgeStaminaCost))
	{
		return;
	}

	// Dodge cancels an attack in progress.
	if (bIsAttacking)
	{
		Interrupt();
	}

	WorldDirection.Z = 0.f;
	if (WorldDirection.IsNearlyZero())
	{
		WorldDirection = -Character->GetActorForwardVector();
	}
	WorldDirection.Normalize();

	bIsDodging = true;
	bInvulnerable = true;

	if (ASoraCharacterBase* SoraChar = Cast<ASoraCharacterBase>(Character))
	{
		SoraChar->PlayAnim(TEXT("Dodge"), DodgeDuration + 0.1f);
		USoraAudioSubsystem::Play(this, TEXT("dodge"), Character->GetActorLocation(), 0.8f);
	}
	Character->LaunchCharacter(WorldDirection * DodgeStrength + FVector(0.f, 0.f, 120.f), true, true);

	FTimerManager& Timers = GetWorld()->GetTimerManager();
	Timers.SetTimer(InvulnTimer, this, &USoraCombatComponent::EndInvulnerability, InvulnerabilityTime, false);
	Timers.SetTimer(DodgeEndTimer, this, &USoraCombatComponent::FinishDodge, DodgeDuration, false);
}

void USoraCombatComponent::FinishDodge()
{
	bIsDodging = false;
}

void USoraCombatComponent::EndInvulnerability()
{
	bInvulnerable = false;
}

void USoraCombatComponent::Interrupt()
{
	FTimerManager& Timers = GetWorld()->GetTimerManager();
	Timers.ClearTimer(HitTimer);
	Timers.ClearTimer(AttackEndTimer);

	if (bIsAttacking)
	{
		if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
		{
			if (USoraAnimInstance* Anim = Cast<USoraAnimInstance>(Character->GetMesh()->GetAnimInstance()))
			{
				Anim->StopAction(0.12f);
			}
		}
	}

	bIsAttacking = false;
	bComboQueued = false;
	LastAttackEndTime = GetWorld()->GetTimeSeconds();
}
