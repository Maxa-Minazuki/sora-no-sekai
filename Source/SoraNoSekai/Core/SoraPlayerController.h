#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "SoraPlayerController.generated.h"

UCLASS()
class SORANOSEKAI_API ASoraPlayerController : public APlayerController
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
};
