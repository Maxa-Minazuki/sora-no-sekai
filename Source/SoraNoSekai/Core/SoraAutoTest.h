#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SoraAutoTest.generated.h"

/**
 * Scripted play-through of island 1 used to verify builds without a human:
 *   UnrealEditor.exe SoraNoSekai.uproject -game -SoraAutoTest [-SoraShots=<dir>]
 * Talks to the elder, clears the wave, enters the rift, fights the boss, takes screenshots, quits.
 */
UCLASS()
class SORANOSEKAI_API ASoraAutoTest : public AActor
{
	GENERATED_BODY()

public:
	ASoraAutoTest();
	virtual void Tick(float DeltaSeconds) override;

	static bool IsRequested();
	/** -SoraFilm: the same play-through paced for a demo video (no screenshots, slower dialogue, opening fly-around). */
	static bool IsFilm();

private:
	void Shot(const TCHAR* Name);
	void NextStep();
	void LogBlockers(APawn* Player);

	float Elapsed = 0.f;
	float StepTime = 0.f;
	int32 Step = 0;
	bool bFlag = false;
	float MaxHipDrift = 0.f;
	float DialogueStart = 0.f;
	TWeakObjectPtr<AActor> PortraitCam;
	TWeakObjectPtr<AActor> FilmCam;
	FVector FilmCenter = FVector::ZeroVector;
	int32 LoggedStep = -1;
	FString ShotDir;
};
