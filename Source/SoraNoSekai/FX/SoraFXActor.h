#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SoraFXActor.generated.h"

class UStaticMeshComponent;
class UMaterialInstanceDynamic;

/**
 * Tiny code-only VFX: a glowing mesh that grows and fades out.
 * Used for skill rings, hit bursts and slash arcs until Niagara effects are added.
 */
UCLASS()
class SORANOSEKAI_API ASoraFXActor : public AActor
{
	GENERATED_BODY()

public:
	ASoraFXActor();
	virtual void Tick(float DeltaSeconds) override;

	/** Flat ring on the ground (shockwaves, AoE telegraphs). */
	static ASoraFXActor* SpawnRing(UWorld* World, const FVector& Location, float Radius, const FLinearColor& Color,
		float Lifetime = 0.45f, float StartFraction = 0.2f);

	/** Glowing ball that pops (hit sparks, bursts). */
	static ASoraFXActor* SpawnBurst(UWorld* World, const FVector& Location, float Radius, const FLinearColor& Color,
		float Lifetime = 0.25f);

	/** Thin stretched arc in front of the attacker (sword slash). */
	static ASoraFXActor* SpawnSlash(UWorld* World, const FVector& Location, const FRotator& Rotation, float Length,
		const FLinearColor& Color, float Lifetime = 0.18f);

private:
	void Setup(UStaticMesh* Mesh, const FVector& InStartScale, const FVector& InEndScale, const FLinearColor& Color, float InLifetime);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> MeshComp;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Material;

	FVector StartScale = FVector::OneVector;
	FVector EndScale = FVector::OneVector;
	float Lifetime = 0.3f;
	float Age = 0.f;
	float StartOpacity = 0.55f;
};
