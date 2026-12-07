#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SoraAudio.generated.h"

class UAudioComponent;
class USoundBase;

/**
 * Music + ambience + one-shot sound effects. All sounds are procedurally generated (Scripts/synth_audio.py).
 * Exploration music crossfades to battle music while Kage are fighting the hero or the boss is alive.
 */
UCLASS()
class SORANOSEKAI_API USoraAudioSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static USoraAudioSubsystem* Get(const UObject* WorldContext);

	/** Plays SW_<Name> (2D if Location is zero). Pitch is randomised a little so repeats don't sound robotic. */
	static void Play(const UObject* WorldContext, FName Name, const FVector& Location = FVector::ZeroVector, float Volume = 1.f);

	/** 0..1, saved to the user settings ini. */
	static float GetMasterVolume();
	void SetMasterVolume(float Volume);

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(USoraAudioSubsystem, STATGROUP_Tickables); }
	virtual bool IsTickableWhenPaused() const override { return true; }

private:
	static USoundBase* LoadSound(FName Name);
	UAudioComponent* StartLoop(FName Name, float Volume);
	bool IsBattle() const;

	UPROPERTY() TObjectPtr<UAudioComponent> ExploreMusic;
	UPROPERTY() TObjectPtr<UAudioComponent> BattleMusic;
	UPROPERTY() TObjectPtr<UAudioComponent> Wind;

	bool bBattle = false;
	float BattleHold = 0.f;
	static float MasterVolume;
	static bool bVolumeLoaded;
};
