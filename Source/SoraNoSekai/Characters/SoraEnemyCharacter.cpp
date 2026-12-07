#include "Characters/SoraEnemyCharacter.h"
#include "Components/SoraAttributeComponent.h"
#include "Components/SoraCombatComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Items/SoraLootPickup.h"
#include "Quests/SoraQuestSubsystem.h"
#include "AI/SoraEnemyState.h"
#include "UObject/ConstructorHelpers.h"

ASoraEnemyCharacter::ASoraEnemyCharacter()
{
	Team = TEXT("Kage");
	ExperienceReward = 35;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> KageMat(TEXT("/Game/Sora/Materials/MI_KageBody.MI_KageBody"));
	if (KageMat.Succeeded())
	{
		BodyMaterial = KageMat.Object;
		BladeMaterial = KageMat.Object; // shadow blades
	}

	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.f, 360.f, 0.f);
	Movement->MaxWalkSpeed = 380.f;

	Attributes->BaseMaxHealth = 90.f;

	// Kage telegraph their swings: slow wind-up gives the player time to dodge.
	Combat->LightCombo.SetNum(1);
	FSoraAttackData& Swing = Combat->LightCombo[0];
	Swing.AnimKey = TEXT("EnemySwing");
	Swing.Damage = 14.f;
	Swing.StaminaCost = 0.f;
	Swing.Duration = 1.0f;
	Swing.HitTime = 0.55f;
	Swing.Lunge = 300.f;
}

void ASoraEnemyCharacter::BeginPlay()
{
	HomeLocation = GetActorLocation();

	States.Add(ESoraEnemyState::Idle, NewObject<USoraEnemyState_Idle>(this));
	States.Add(ESoraEnemyState::Chase, NewObject<USoraEnemyState_Chase>(this));
	States.Add(ESoraEnemyState::Attack, NewObject<USoraEnemyState_Attack>(this));
	States.Add(ESoraEnemyState::Stagger, NewObject<USoraEnemyState_Stagger>(this));
	States.Add(ESoraEnemyState::Dead, NewObject<USoraEnemyState_Dead>(this));

	Super::BeginPlay(); // after the states exist: subclasses may switch state in their BeginPlay
}

void ASoraEnemyCharacter::SetState(ESoraEnemyState NewState)
{
	if (USoraEnemyState* Old = CurrentState())
	{
		Old->Exit(this);
	}
	State = NewState;
	StateTime = 0.f;
	if (USoraEnemyState* New = CurrentState())
	{
		New->Enter(this);
	}
}

USoraEnemyState* ASoraEnemyCharacter::CurrentState() const
{
	const TObjectPtr<USoraEnemyState>* Found = States.Find(State);
	return Found ? Found->Get() : nullptr;
}

void ASoraEnemyCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	StateTime += DeltaSeconds;
	PoiseDamage = FMath::Max(0.f, PoiseDamage - PoiseRecovery * DeltaSeconds);

	if (USoraEnemyState* Current = CurrentState())
	{
		Current->Tick(this, DeltaSeconds);
	}
}

void ASoraEnemyCharacter::HandleHealthChanged(USoraAttributeComponent* InAttributes, float NewHealth, float Delta)
{
	Super::HandleHealthChanged(InAttributes, NewHealth, Delta);

	if (Delta < 0.f && NewHealth > 0.f)
	{
		if (!Target.IsValid())
		{
			Target = UGameplayStatics::GetPlayerPawn(this, 0);
			SetState(ESoraEnemyState::Chase);
		}

		// Only a flurry of hits (or a heavy blow) breaks the enemy's stance.
		PoiseDamage += -Delta;
		if (PoiseDamage >= Poise)
		{
			PoiseDamage = 0.f;
			SetState(ESoraEnemyState::Stagger); // the Stagger state interrupts and plays the hit reaction
		}
	}
}

void ASoraEnemyCharacter::HandleDeath(AActor* Killer)
{
	SetState(ESoraEnemyState::Dead);
	Super::HandleDeath(Killer);

	if (FMath::FRand() < DropChance)
	{
		ASoraLootPickup::SpawnLoot(GetWorld(), GetActorLocation(),
			FSoraItemDatabase::Get().RollDrop(Attributes->Level, bIsBoss));
	}

	if (USoraQuestSubsystem* Quests = USoraQuestSubsystem::Get(this))
	{
		Quests->NotifyEnemyKilled(this);
	}
}
