#include "Characters/SoraNPC.h"
#include "Components/SoraAttributeComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ASoraNPC::ASoraNPC()
{
	Team = TEXT("Player"); // same team as the hero: cannot be hurt or targeted
	CorpseLifeSpan = 0.f;
	bShowKatana = false; // the elder carries no blade
	Attributes->BaseMaxHealth = 9999.f;
	GetCharacterMovement()->MaxWalkSpeed = 0.f;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Robe(TEXT("/Game/Sora/Materials/MI_Ruin.MI_Ruin"));
	if (Robe.Succeeded())
	{
		BodyMaterial = Robe.Object;
	}
}

void ASoraNPC::FaceActor(const AActor* Other)
{
	if (Other)
	{
		const FVector Dir = (Other->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		SetActorRotation(Dir.Rotation());
	}
}
