#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Items/SoraItem.h"
#include "SoraSaveGame.generated.h"

class ASoraPlayerCharacter;

/** Everything needed to continue the adventure. Written automatically on level-ups and quest steps. */
UCLASS()
class SORANOSEKAI_API USoraSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	static const FString SlotName;

	UPROPERTY() int32 Level = 1;
	UPROPERTY() int32 Experience = 0;
	UPROPERTY() int32 Strength = 10;
	UPROPERTY() int32 Agility = 10;
	UPROPERTY() int32 Spirit = 10;
	UPROPERTY() int32 SkillPoints = 0;
	UPROPERTY() TArray<int32> SkillRanks;
	UPROPERTY() TArray<FSoraItem> Items;
	UPROPERTY() TArray<FSoraItem> Equipped;
	UPROPERTY() int32 QuestStep = 0;
	UPROPERTY() FDateTime SavedAt;

	static bool Exists();
	static void Delete();
	static bool SaveFrom(const ASoraPlayerCharacter* Player);
	/** Returns false if there is no save. */
	static bool LoadInto(ASoraPlayerCharacter* Player);
};
