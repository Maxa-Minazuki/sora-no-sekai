#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SoraRift.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;

/** Hibiki — a crack in the sky. Dormant, active (quest target), or closed after the boss. */
UCLASS()
class SORANOSEKAI_API ASoraRift : public AActor
{
	GENERATED_BODY()

public:
	ASoraRift();
	virtual void Tick(float DeltaSeconds) override;

	void Activate();
	void Close();

	/** How high above the ground the rift floats (spawns use the ground below it). */
	UPROPERTY(EditAnywhere, Category = "Sora")
	float HeightAboveGround = 450.f;

	UPROPERTY(EditAnywhere, Category = "Sora")
	float TriggerRadius = 450.f;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Core;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Halo;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> Light;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> CoreMat;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> HaloMat;

	enum class EState : uint8 { Dormant, Active, Closed } State = EState::Dormant;
	float Size = 0.35f;
	float Age = 0.f;
	bool bTriggered = false;
};
