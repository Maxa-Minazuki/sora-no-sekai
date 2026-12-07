#include "FX/SoraFXActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	UMaterialInterface* FXMaterial()
	{
		static TWeakObjectPtr<UMaterialInterface> Cached;
		if (!Cached.IsValid())
		{
			Cached = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Sora/Materials/M_FX.M_FX"));
		}
		return Cached.Get();
	}

	UStaticMesh* BasicShape(const TCHAR* Name)
	{
		return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Name, Name));
	}
}

ASoraFXActor::ASoraFXActor()
{
	PrimaryActorTick.bCanEverTick = true;
	MeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MeshComp->SetCastShadow(false);
	RootComponent = MeshComp;
}

void ASoraFXActor::Setup(UStaticMesh* Mesh, const FVector& InStartScale, const FVector& InEndScale,
	const FLinearColor& Color, float InLifetime)
{
	MeshComp->SetStaticMesh(Mesh);
	StartScale = InStartScale;
	EndScale = InEndScale;
	Lifetime = FMath::Max(0.05f, InLifetime);
	SetActorScale3D(StartScale);

	if (UMaterialInterface* Base = FXMaterial())
	{
		Material = UMaterialInstanceDynamic::Create(Base, this);
		Material->SetVectorParameterValue(TEXT("Color"), Color);
		Material->SetScalarParameterValue(TEXT("Opacity"), StartOpacity);
		MeshComp->SetMaterial(0, Material);
	}
	SetLifeSpan(Lifetime + 0.05f);
}

void ASoraFXActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	const float T = FMath::Clamp(Age / Lifetime, 0.f, 1.f);
	const float EaseOut = 1.f - FMath::Square(1.f - T);

	SetActorScale3D(FMath::Lerp(StartScale, EndScale, EaseOut));
	if (Material)
	{
		Material->SetScalarParameterValue(TEXT("Opacity"), StartOpacity * (1.f - T));
	}
}

ASoraFXActor* ASoraFXActor::SpawnRing(UWorld* World, const FVector& Location, float Radius, const FLinearColor& Color,
	float InLifetime, float StartFraction)
{
	if (!World) return nullptr;
	ASoraFXActor* FX = World->SpawnActor<ASoraFXActor>(Location + FVector(0.f, 0.f, -85.f), FRotator::ZeroRotator);
	if (FX)
	{
		// Cylinder is 100 units wide: scale 1 = radius 50.
		const float S = Radius / 50.f;
		FX->Setup(BasicShape(TEXT("Cylinder")), FVector(S * StartFraction, S * StartFraction, 0.03f),
			FVector(S, S, 0.03f), Color, InLifetime);
	}
	return FX;
}

ASoraFXActor* ASoraFXActor::SpawnBurst(UWorld* World, const FVector& Location, float Radius, const FLinearColor& Color,
	float InLifetime)
{
	if (!World) return nullptr;
	ASoraFXActor* FX = World->SpawnActor<ASoraFXActor>(Location, FRotator::ZeroRotator);
	if (FX)
	{
		const float S = Radius / 50.f;
		FX->Setup(BasicShape(TEXT("Sphere")), FVector(S * 0.3f), FVector(S), Color, InLifetime);
	}
	return FX;
}

ASoraFXActor* ASoraFXActor::SpawnSlash(UWorld* World, const FVector& Location, const FRotator& Rotation, float Length,
	const FLinearColor& Color, float InLifetime)
{
	if (!World) return nullptr;
	ASoraFXActor* FX = World->SpawnActor<ASoraFXActor>(Location, Rotation);
	if (FX)
	{
		// Flattened sphere stretched sideways = a crescent-ish blade trail.
		const float L = Length / 100.f;
		FX->Setup(BasicShape(TEXT("Sphere")), FVector(0.25f, L * 0.4f, 0.04f), FVector(0.6f, L, 0.06f), Color, InLifetime);
	}
	return FX;
}
