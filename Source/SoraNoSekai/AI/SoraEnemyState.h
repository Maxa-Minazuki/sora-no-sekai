#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "SoraEnemyState.generated.h"

class ASoraEnemyCharacter;

/**
 * STATE pattern: each behaviour of a Kage is its own class.
 * The enemy only forwards Tick to its current state object; states decide when to switch.
 */
UCLASS(Abstract)
class SORANOSEKAI_API USoraEnemyState : public UObject
{
	GENERATED_BODY()
public:
	virtual void Enter(ASoraEnemyCharacter* Enemy) {}
	virtual void Tick(ASoraEnemyCharacter* Enemy, float DeltaSeconds) {}
	virtual void Exit(ASoraEnemyCharacter* Enemy) {}
	virtual FString GetName() const PURE_VIRTUAL(USoraEnemyState::GetName, return FString(););
};

/** Standing guard; returns home; notices the hero inside the aggro radius. */
UCLASS() class USoraEnemyState_Idle : public USoraEnemyState
{
	GENERATED_BODY()
public:
	virtual void Tick(ASoraEnemyCharacter* Enemy, float DeltaSeconds) override;
	virtual FString GetName() const override { return TEXT("Покой"); }
};

/** Runs at the target; attacks when in range and off cooldown; gives up past the leash. */
UCLASS() class USoraEnemyState_Chase : public USoraEnemyState
{
	GENERATED_BODY()
public:
	virtual void Tick(ASoraEnemyCharacter* Enemy, float DeltaSeconds) override;
	virtual FString GetName() const override { return TEXT("Погоня"); }
};

/** Committed to a swing or a scripted special move. */
UCLASS() class USoraEnemyState_Attack : public USoraEnemyState
{
	GENERATED_BODY()
public:
	virtual void Tick(ASoraEnemyCharacter* Enemy, float DeltaSeconds) override;
	virtual FString GetName() const override { return TEXT("Атака"); }
};

/** Stance broken by a flurry of hits: cannot act for a moment. */
UCLASS() class USoraEnemyState_Stagger : public USoraEnemyState
{
	GENERATED_BODY()
public:
	virtual void Enter(ASoraEnemyCharacter* Enemy) override;
	virtual void Tick(ASoraEnemyCharacter* Enemy, float DeltaSeconds) override;
	virtual FString GetName() const override { return TEXT("Оглушение"); }
};

UCLASS() class USoraEnemyState_Dead : public USoraEnemyState
{
	GENERATED_BODY()
public:
	virtual FString GetName() const override { return TEXT("Повержен"); }
};
