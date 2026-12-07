#pragma once

#include "CoreMinimal.h"
#include "Characters/SoraCharacterBase.h"
#include "SoraNPC.generated.h"

/** Friendly villager the hero can talk to (E). The elder Saigo drives the quest dialogue. */
UCLASS()
class SORANOSEKAI_API ASoraNPC : public ASoraCharacterBase
{
	GENERATED_BODY()

public:
	ASoraNPC();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sora")
	FString DisplayName = TEXT("Старейшина Сайго");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sora")
	float InteractRadius = 330.f;

	/** Turns to face the hero while talking. */
	void FaceActor(const AActor* Other);
};
