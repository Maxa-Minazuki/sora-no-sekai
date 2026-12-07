#include "Characters/SoraBossCharacter.h"
#include "Characters/SoraPlayerCharacter.h"
#include "Components/SoraAttributeComponent.h"
#include "Components/SoraCombatComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "FX/SoraFXActor.h"
#include "UI/SoraHUD.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "TimerManager.h"
#include "World/SoraEnemyFactory.h"
#include "Quests/SoraQuestSubsystem.h"

namespace
{
	const FLinearColor MoonViolet(0.7f, 0.3f, 1.f, 1.f);
	const FLinearColor DangerRed(1.f, 0.25f, 0.35f, 1.f);
}

ASoraBossCharacter::ASoraBossCharacter()
{
	DisplayName = TEXT("Цукиёми-но Кагэ");
	bIsBoss = true;
	DropChance = 1.f;
	ExperienceReward = 400;

	SetActorScale3D(FVector(1.7f));
	// The boss is huge: unlike small Kage, its body must stop the camera instead of letting it clip inside.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);
	Attributes->BaseMaxHealth = 700.f;
	Attributes->Level = 5;
	Poise = 220.f;
	PoiseRecovery = 35.f;
	AggroRadius = 3000.f;
	LeashRadius = 6000.f;
	AttackRange = 260.f;
	AttackCooldown = 1.3f;
	GetCharacterMovement()->MaxWalkSpeed = 430.f;

	FSoraAttackData& Swing = Combat->LightCombo[0];
	Swing.Damage = 22.f;
	Swing.Duration = 1.1f;
	Swing.HitTime = 0.6f;
	Swing.Range = 240.f;
	Swing.Radius = 150.f;
	Swing.Lunge = 450.f;
	Combat->SlashColor = MoonViolet;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BossMat(TEXT("/Game/Sora/Materials/MI_KageBody.MI_KageBody"));
	if (BossMat.Succeeded())
	{
		BodyMaterial = BossMat.Object;
	}
}

void ASoraBossCharacter::BeginPlay()
{
	Super::BeginPlay();
	NextSpecialTime = GetWorld()->GetTimeSeconds() + 3.f;
	Target = UGameplayStatics::GetPlayerPawn(this, 0);
	SetState(ESoraEnemyState::Chase);
}

bool ASoraBossCharacter::TrySpecialAttack(APawn* TargetPawn, float Distance)
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now < NextSpecialTime || Combat->IsBusy())
	{
		return false;
	}
	NextSpecialTime = Now + (bPhaseTwo ? 3.2f : 4.5f);

	// Rotate through the move list; phase two adds the crescent wave.
	const int32 NumMoves = bPhaseTwo ? 3 : 2;
	const int32 Move = MoveCounter++ % NumMoves;
	if (Move == 0 && Distance < 900.f)
	{
		MoonSlam();
	}
	else if (Move == 1 || Distance >= 900.f)
	{
		ShadowDash(TargetPawn);
	}
	else
	{
		CrescentWave();
	}
	return true;
}

void ASoraBossCharacter::MoonSlam()
{
	// Big red telegraph ring: the player has ~1 s to dodge out.
	const float Radius = 420.f;
	const float Windup = bPhaseTwo ? 0.75f : 1.0f;
	ASoraFXActor::SpawnRing(GetWorld(), GetActorLocation(), Radius, DangerRed, Windup, 1.f);
	BusyUntil = GetWorld()->GetTimeSeconds() + Windup + 0.6f;
	PlayAnim(TEXT("BossSlam"), Windup + 0.3f);
	LaunchCharacter(FVector(0.f, 0.f, 650.f), false, true);

	TWeakObjectPtr<ASoraBossCharacter> WeakThis = this;
	FTimerHandle Handle;
	GetWorldTimerManager().SetTimer(Handle, [WeakThis, Radius]()
	{
		ASoraBossCharacter* Boss = WeakThis.Get();
		if (!Boss || Boss->IsDead()) return;
		const FVector C = Boss->GetActorLocation();
		Boss->Combat->DealDamageInSphere(C, Radius, 32.f, 900.f);
		ASoraFXActor::SpawnRing(Boss->GetWorld(), C, Radius * 1.3f, MoonViolet, 0.5f, 0.2f);
		ASoraFXActor::SpawnBurst(Boss->GetWorld(), C, 260.f, MoonViolet, 0.35f);
		if (ASoraPlayerCharacter* Hero = Cast<ASoraPlayerCharacter>(UGameplayStatics::GetPlayerPawn(Boss, 0)))
		{
			Hero->AddCameraShake(1.8f);
		}
	}, Windup, false);
}

void ASoraBossCharacter::ShadowDash(APawn* TargetPawn)
{
	const FVector Dir = (TargetPawn->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	SetActorRotation(Dir.Rotation());

	// Short flash of warning, then a lunge that hits along the way.
	ASoraFXActor::SpawnSlash(GetWorld(), GetActorLocation() + Dir * 200.f, Dir.Rotation(), 600.f, DangerRed, 0.45f);
	BusyUntil = GetWorld()->GetTimeSeconds() + 1.1f;
	PlayAnim(TEXT("BossDash"), 1.1f);

	TWeakObjectPtr<ASoraBossCharacter> WeakThis = this;
	FTimerHandle Handle;
	GetWorldTimerManager().SetTimer(Handle, [WeakThis, Dir]()
	{
		ASoraBossCharacter* Boss = WeakThis.Get();
		if (!Boss || Boss->IsDead()) return;
		Boss->LaunchCharacter(Dir * 3000.f, true, false);
		FTimerHandle HitHandle;
		Boss->GetWorldTimerManager().SetTimer(HitHandle, [WeakThis]()
		{
			if (ASoraBossCharacter* B = WeakThis.Get())
			{
				B->Combat->DealDamageInSphere(B->GetActorLocation(), 260.f, 26.f, 600.f);
				ASoraFXActor::SpawnBurst(B->GetWorld(), B->GetActorLocation(), 180.f, MoonViolet, 0.3f);
			}
		}, 0.22f, false);
	}, 0.45f, false);
}

void ASoraBossCharacter::CrescentWave()
{
	// Expanding ring of moonlight: jump or dodge through it.
	BusyUntil = GetWorld()->GetTimeSeconds() + 1.4f;
	PlayAnim(TEXT("BossWave"), 1.2f);
	ASoraFXActor::SpawnBurst(GetWorld(), GetActorLocation(), 200.f, MoonViolet, 0.6f);

	TWeakObjectPtr<ASoraBossCharacter> WeakThis = this;
	for (int32 i = 1; i <= 3; ++i)
	{
		FTimerHandle Handle;
		GetWorldTimerManager().SetTimer(Handle, [WeakThis, i]()
		{
			ASoraBossCharacter* Boss = WeakThis.Get();
			if (!Boss || Boss->IsDead()) return;
			const float R = 300.f * i;
			ASoraFXActor::SpawnRing(Boss->GetWorld(), Boss->GetActorLocation(), R, MoonViolet, 0.35f, 0.85f);
			// Only the band near the ring's edge hurts.
			APawn* Hero = UGameplayStatics::GetPlayerPawn(Boss, 0);
			if (Hero)
			{
				const float D = FVector::Dist2D(Hero->GetActorLocation(), Boss->GetActorLocation());
				if (FMath::Abs(D - R) < 120.f)
				{
					Boss->Combat->DealDamageInSphere(Hero->GetActorLocation(), 60.f, 20.f, 400.f);
				}
			}
		}, 0.35f * i, false);
	}
}

void ASoraBossCharacter::SummonKage()
{
	PlayAnim(TEXT("Summon"), 1.5f);
	const USoraQuestSubsystem* Quests = USoraQuestSubsystem::Get(this);
	const ISoraEnemyFactory& Factory = ISoraEnemyFactory::ForIsland(Quests ? Quests->IslandIndex : 1);
	for (int32 i = 0; i < 3; ++i)
	{
		const float A = i * 2.f * PI / 3.f;
		const FVector Loc = GetActorLocation() + FVector(FMath::Cos(A) * 500.f, FMath::Sin(A) * 500.f, 0.f);
		if (ASoraEnemyCharacter* Kage = Factory.CreateGrunt(GetWorld(), Loc)) // same island family as the boss
		{
			Kage->AggroRadius = 3000.f;
			Kage->DropChance = 0.3f;
			ASoraFXActor::SpawnBurst(GetWorld(), Loc, 120.f, MoonViolet, 0.5f);
		}
	}
}

void ASoraBossCharacter::HandleHealthChanged(USoraAttributeComponent* InAttributes, float NewHealth, float Delta)
{
	Super::HandleHealthChanged(InAttributes, NewHealth, Delta);

	if (!bPhaseTwo && NewHealth > 0.f && NewHealth < InAttributes->GetMaxHealth() * 0.5f)
	{
		bPhaseTwo = true;
		GetCharacterMovement()->MaxWalkSpeed = 560.f;
		AttackCooldown = 0.9f;
		SummonKage();
		ASoraFXActor::SpawnRing(GetWorld(), GetActorLocation(), 900.f, MoonViolet, 0.8f, 0.1f);
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
		{
			if (ASoraHUD* HUD = Cast<ASoraHUD>(PC->GetHUD()))
			{
				HUD->ShowBanner(TEXT("ВТОРАЯ ФАЗА"), DisplayName + TEXT(" призывает подмогу"), 2.5f);
			}
		}
	}
}
