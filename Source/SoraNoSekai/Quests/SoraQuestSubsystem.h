#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SoraQuestSubsystem.generated.h"

class ASoraEnemyCharacter;

UENUM(BlueprintType)
enum class ESoraObjective : uint8
{
	Talk,     // speak to the elder
	Kill,     // defeat N Kage
	Reach,    // walk into the sky rift
	Boss,     // defeat the boss
	Done
};

USTRUCT(BlueprintType)
struct FSoraDialogueLine
{
	GENERATED_BODY()
	UPROPERTY(BlueprintReadOnly) FString Speaker;
	UPROPERTY(BlueprintReadOnly) FString Text;
};

USTRUCT(BlueprintType)
struct FSoraQuestStep
{
	GENERATED_BODY()
	UPROPERTY(BlueprintReadOnly) FString Title;
	UPROPERTY(BlueprintReadOnly) ESoraObjective Objective = ESoraObjective::Talk;
	UPROPERTY(BlueprintReadOnly) int32 Required = 1;
	/** Lines the elder says when this Talk step is completed. */
	TArray<FSoraDialogueLine> Dialogue;
};

DECLARE_MULTICAST_DELEGATE(FSoraOnQuestChanged);

/**
 * Singleton pattern (one per world, created by the engine): owns the story of island 1.
 * Enemies report deaths here (Observer), the elder asks it what to say, the HUD reads the current objective.
 */
UCLASS()
class SORANOSEKAI_API USoraQuestSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	static USoraQuestSubsystem* Get(const UObject* WorldContext);

	const FSoraQuestStep& GetCurrentStep() const;
	int32 GetStepIndex() const { return StepIndex; }
	int32 GetProgress() const { return Progress; }
	FString GetObjectiveText() const;

	/** The hero talked to the elder. Returns the lines to show (may be empty). */
	TArray<FSoraDialogueLine> Talk();

	/** Called by the hero when the last dialogue line is closed. */
	void FinishDialogue();

	/** Where the HUD waypoint should point for the current objective. */
	bool GetObjectiveLocation(FVector& OutLocation) const;

	void NotifyEnemyKilled(ASoraEnemyCharacter* Enemy);
	void NotifyRiftReached();

	/** Jumps straight to a step (save loading, testing). */
	void SetStep(int32 NewStep);

	FSoraOnQuestChanged OnQuestChanged;

	/** Which island's enemy family is used (Abstract Factory). Set with -SoraIsland=2. */
	int32 IslandIndex = 1;
	const class ISoraEnemyFactory& GetEnemyFactory() const;

private:
	void Advance();
	void OnStepStarted();
	void SpawnKageWave();
	void SpawnBoss();
	void ShowBanner(const FString& Title, const FString& Subtitle);

	TArray<FSoraQuestStep> Steps;
	int32 StepIndex = 0;
	int32 Progress = 0;
	bool bAdvanceAfterDialogue = false;
	FVector WaveCenter = FVector::ZeroVector;
};
