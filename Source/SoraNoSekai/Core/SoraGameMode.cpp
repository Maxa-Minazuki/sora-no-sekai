#include "Core/SoraGameMode.h"
#include "Core/SoraPlayerController.h"
#include "Core/SoraAutoTest.h"
#include "Characters/SoraPlayerCharacter.h"
#include "UI/SoraHUD.h"

ASoraGameMode::ASoraGameMode()
{
	DefaultPawnClass = ASoraPlayerCharacter::StaticClass();
	PlayerControllerClass = ASoraPlayerController::StaticClass();
	HUDClass = ASoraHUD::StaticClass();
}

void ASoraGameMode::StartPlay()
{
	Super::StartPlay();

	if (ASoraAutoTest::IsRequested())
	{
		GetWorld()->SpawnActor<ASoraAutoTest>();
	}
}
