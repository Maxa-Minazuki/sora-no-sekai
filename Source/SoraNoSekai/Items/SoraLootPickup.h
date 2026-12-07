#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Items/SoraItem.h"
#include "SoraLootPickup.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;

/** A glowing crystal holding one item. Floats, spins, flies to the hero when close. */
UCLASS()
class SORANOSEKAI_API ASoraLootPickup : public AActor
{
	GENERATED_BODY()

public:
	ASoraLootPickup();
	virtual void Tick(float DeltaSeconds) override;

	static ASoraLootPickup* SpawnLoot(UWorld* World, const FVector& Location, const FSoraItem& Item);

	FSoraItem Item;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere) TObjectPtr<USphereComponent> Trigger;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Crystal;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> Glow;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Material;

	FVector BaseLocation;
	FVector Velocity;
	float Age = 0.f;
	float HoverZ = 0.f;
};
