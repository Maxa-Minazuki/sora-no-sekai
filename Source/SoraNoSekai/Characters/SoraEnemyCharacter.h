#pragma once

#include "CoreMinimal.h"
#include "Characters/SoraCharacterBase.h"
#include "SoraEnemyCharacter.generated.h"

UENUM(BlueprintType)
enum class ESoraEnemyState : uint8
{
	Idle,
	Chase,
	Attack,
	Stagger,
	Dead
};

/** A Kage creature. Simple finite-state AI that needs no navmesh (islands are open arenas). */
UCLASS()
class SORANOSEKAI_API ASoraEnemyCharacter : public ASoraCharacterBase
{
	GENERATED_BODY()

public:
	ASoraEnemyCharacter();

	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintPure, Category = "Sora|AI")
	ESoraEnemyState GetState() const { return State; }

	/** Actively fighting (drives the battle music). */
	bool IsEngaged() const
	{
		return State == ESoraEnemyState::Chase || State == ESoraEnemyState::Attack || State == ESoraEnemyState::Stagger;
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sora|AI")
	float AggroRadius = 1400.f;

	/** Enemy gives up the chase beyond this distance. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sora|AI")
	float LeashRadius = 2600.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sora|AI")
	float AttackRange = 170.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sora|AI")
	float AttackCooldown = 1.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sora|AI")
	float StaggerTime = 0.5f;

	/** Damage needed (within a short window) to stagger this enemy. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sora|AI")
	float Poise = 45.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sora|Loot")
	float DropChance = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sora|Loot")
	bool bIsBoss = false;

	/** Name shown above the health bar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sora")
	FString DisplayName = TEXT("Кагэ");

	/** Poise damage recovered per second. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sora|AI")
	float PoiseRecovery = 20.f;

protected:
	virtual void BeginPlay() override;
	virtual void HandleHealthChanged(USoraAttributeComponent* InAttributes, float NewHealth, float Delta) override;
	virtual void HandleDeath(AActor* Killer) override;

	/** Boss hook: return true if a special move was started (enemy enters Attack state). */
	virtual bool TrySpecialAttack(APawn* TargetPawn, float Distance) { return false; }

	/** Attack state lasts at least until this time (for scripted special moves). */
	float BusyUntil = 0.f;

	void SetState(ESoraEnemyState NewState);
	// STATE pattern: one object per behaviour; they read/write the enemy's data directly.
	friend class USoraEnemyState_Idle;
	friend class USoraEnemyState_Chase;
	friend class USoraEnemyState_Attack;
	friend class USoraEnemyState_Stagger;

	UPROPERTY()
	TMap<ESoraEnemyState, TObjectPtr<class USoraEnemyState>> States;

	class USoraEnemyState* CurrentState() const;

	ESoraEnemyState State = ESoraEnemyState::Idle;
	TWeakObjectPtr<APawn> Target;
	float StateTime = 0.f;
	float LastAttackTime = -100.f;
	float PoiseDamage = 0.f;
	FVector HomeLocation = FVector::ZeroVector;
};
