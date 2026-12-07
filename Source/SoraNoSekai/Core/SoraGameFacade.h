#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SoraGameFacade.generated.h"

class ASoraPlayerCharacter;

/**
 * FACADE pattern: one small, simple API for "game-level" actions.
 * The title screen, HUD and player call these instead of talking to the save system,
 * the quest subsystem, the inventory and the HUD directly.
 */
UCLASS()
class SORANOSEKAI_API USoraGameFacade : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static USoraGameFacade* Get(const UObject* WorldContext);

	/** Wipes the save and starts the story from the beginning. */
	void NewGame(ASoraPlayerCharacter* Hero);

	/** Loads the save (stats, gear, skills, quest step). Returns false if there is none. */
	bool ContinueGame(ASoraPlayerCharacter* Hero);

	/** Writes the current progress (ignored during automated tests). */
	void SaveGame(const ASoraPlayerCharacter* Hero);

	bool HasSave() const;
	FString GetObjectiveText() const;
	FString GetIslandName() const;
	void ShowBanner(const FString& Title, const FString& Subtitle, float Duration = 3.f) const;
	void QuitGame() const;
};
