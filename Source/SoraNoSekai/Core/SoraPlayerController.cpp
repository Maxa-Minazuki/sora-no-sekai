#include "Core/SoraPlayerController.h"
#include "Camera/PlayerCameraManager.h"

void ASoraPlayerController::BeginPlay()
{
	Super::BeginPlay();

	bShowMouseCursor = false;
	SetInputMode(FInputModeGameOnly());

	// Gentle camera limits: no looking straight down through the floor.
	if (PlayerCameraManager)
	{
		PlayerCameraManager->ViewPitchMin = -60.f;
		PlayerCameraManager->ViewPitchMax = 35.f;
	}

	// Start looking slightly down at the hero, not at the sky.
	FRotator Start = GetControlRotation();
	Start.Pitch = -15.f;
	SetControlRotation(Start);
}
