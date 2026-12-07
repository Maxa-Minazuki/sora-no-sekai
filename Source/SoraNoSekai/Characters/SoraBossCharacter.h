#pragma once

#include "CoreMinimal.h"
#include "Characters/SoraEnemyCharacter.h"
#include "SoraBossCharacter.generated.h"

/**
 * Tsukiyomi no Kage — boss of island 1.
 * Phase 1: moon slam (telegraphed AoE) and shadow dash.
 * Phase 2 (below 50% HP): faster, summons Kage, crescent wave ring.
 */
UCLASS()
class SORANOSEKAI_API ASoraBossCharacter : public ASoraEnemyCharacter
{
	GENERATED_BODY()

public:
	ASoraBossCharacter();

	bool IsPhaseTwo() const { return bPhaseTwo; }

protected:
	virtual void BeginPlay() override;
	virtual bool TrySpecialAttack(APawn* TargetPawn, float Distance) override;
	virtual void HandleHealthChanged(USoraAttributeComponent* InAttributes, float NewHealth, float Delta) override;

private:
	void MoonSlam();
	void ShadowDash(APawn* TargetPawn);
	void CrescentWave();
	void SummonKage();

	float NextSpecialTime = 0.f;
	bool bPhaseTwo = false;
	int32 MoveCounter = 0;
};
