#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SoraScatter.generated.h"

class UHierarchicalInstancedStaticMeshComponent;
class UStaticMesh;
class UMaterialInterface;

/**
 * Scatters many copies of one mesh (grass, flowers, rocks, trees) in a ring around the actor,
 * snapped to the ground with a line trace. One HISM component = cheap to render on a laptop GPU.
 */
UCLASS()
class SORANOSEKAI_API ASoraScatter : public AActor
{
	GENERATED_BODY()

public:
	ASoraScatter();

	UPROPERTY(EditAnywhere, Category = "Scatter") TObjectPtr<UStaticMesh> Mesh;
	/** Optional override for every material slot (e.g. pink sakura leaves). */
	UPROPERTY(EditAnywhere, Category = "Scatter") TObjectPtr<UMaterialInterface> OverrideMaterial;
	/** Slot index the override applies to (-1 = all slots). */
	UPROPERTY(EditAnywhere, Category = "Scatter") int32 OverrideSlot = -1;
	UPROPERTY(EditAnywhere, Category = "Scatter") int32 Count = 100;
	UPROPERTY(EditAnywhere, Category = "Scatter") float InnerRadius = 0.f;
	UPROPERTY(EditAnywhere, Category = "Scatter") float OuterRadius = 2000.f;
	/** Final height range in cm (the mesh is scaled from its bounds). */
	UPROPERTY(EditAnywhere, Category = "Scatter") float MinHeight = 30.f;
	UPROPERTY(EditAnywhere, Category = "Scatter") float MaxHeight = 60.f;
	UPROPERTY(EditAnywhere, Category = "Scatter") int32 Seed = 1;
	UPROPERTY(EditAnywhere, Category = "Scatter") bool bCastShadow = false;
	UPROPERTY(EditAnywhere, Category = "Scatter") bool bCollide = false;
	UPROPERTY(EditAnywhere, Category = "Scatter") float CullDistance = 9000.f;
	/** Sink into the ground a little (avoids floating rocks). */
	UPROPERTY(EditAnywhere, Category = "Scatter") float Sink = 2.f;
	/** Keep instances away from these XY points (paths, arena, spawn). Z = radius. */
	UPROPERTY(EditAnywhere, Category = "Scatter") TArray<FVector> Exclusions;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere) TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Instances;
};

/** Sakura petals drifting on the wind around the player (a cheap instanced "particle" system). */
UCLASS()
class SORANOSEKAI_API ASoraPetals : public AActor
{
	GENERATED_BODY()

public:
	ASoraPetals();
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, Category = "Petals") TObjectPtr<UStaticMesh> PetalMesh;
	UPROPERTY(EditAnywhere, Category = "Petals") TObjectPtr<UMaterialInterface> PetalMaterial;
	UPROPERTY(EditAnywhere, Category = "Petals") int32 Count = 160;
	UPROPERTY(EditAnywhere, Category = "Petals") float Radius = 1800.f;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere) TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Instances;

	struct FPetal { FVector Pos; FVector Vel; FRotator Rot; FRotator Spin; float Phase; };
	TArray<FPetal> Petals;
	float BaseScale = 1.f;
};
