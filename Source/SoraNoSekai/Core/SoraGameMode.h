#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SoraGameMode.generated.h"

UCLASS()
class SORANOSEKAI_API ASoraGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASoraGameMode();
	virtual void StartPlay() override;
};
