#include "World/SoraScatter.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	float MeshHeight(const UStaticMesh* Mesh)
	{
		return Mesh ? FMath::Max(1.f, (float)Mesh->GetBoundingBox().GetSize().Z) : 100.f;
	}
}

// ---------------------------------------------------------------- scatter

ASoraScatter::ASoraScatter()
{
	PrimaryActorTick.bCanEverTick = false;
	Instances = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("Instances"));
	RootComponent = Instances;
	Instances->SetMobility(EComponentMobility::Static);
}

void ASoraScatter::BeginPlay()
{
	Super::BeginPlay();
	if (!Mesh)
	{
		return;
	}

	Instances->SetMobility(EComponentMobility::Movable);
	Instances->SetStaticMesh(Mesh);
	Instances->SetCastShadow(bCastShadow);
	Instances->SetCollisionEnabled(bCollide ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	Instances->SetCullDistances(CullDistance * 0.8f, CullDistance);
	if (OverrideMaterial)
	{
		for (int32 i = 0; i < Instances->GetNumMaterials(); ++i)
		{
			if (OverrideSlot < 0 || OverrideSlot == i)
			{
				Instances->SetMaterial(i, OverrideMaterial);
			}
		}
	}

	FRandomStream Rng(Seed);
	const float BaseHeight = MeshHeight(Mesh);
	const FVector Center = GetActorLocation();
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SoraScatter), false, this);

	TArray<FTransform> Transforms;
	Transforms.Reserve(Count);
	int32 Attempts = 0;
	while (Transforms.Num() < Count && Attempts++ < Count * 4)
	{
		// Uniform in a ring
		const float Angle = Rng.FRandRange(0.f, 2.f * PI);
		const float R = FMath::Sqrt(Rng.FRandRange(FMath::Square(InnerRadius), FMath::Square(OuterRadius)));
		const FVector XY = Center + FVector(FMath::Cos(Angle) * R, FMath::Sin(Angle) * R, 0.f);

		bool bBlocked = false;
		for (const FVector& Ex : Exclusions)
		{
			if (FVector::Dist2D(XY, FVector(Ex.X, Ex.Y, 0.f)) < Ex.Z)
			{
				bBlocked = true;
				break;
			}
		}
		if (bBlocked)
		{
			continue;
		}

		FHitResult Hit;
		const FVector Start = XY + FVector(0.f, 0.f, 3000.f);
		const FVector End = XY - FVector(0.f, 0.f, 6000.f);
		if (!GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_WorldStatic, Params) || Hit.Normal.Z < 0.7f)
		{
			continue; // off the island or on a steep side
		}

		const float Height = Rng.FRandRange(MinHeight, MaxHeight);
		const float Scale = Height / BaseHeight;
		const FRotator Rot(Rng.FRandRange(-4.f, 4.f), Rng.FRandRange(0.f, 360.f), Rng.FRandRange(-4.f, 4.f));
		Transforms.Emplace(Rot, Hit.ImpactPoint - FVector(0.f, 0.f, Sink), FVector(Scale));
	}

	// Instances are added in world space.
	Instances->AddInstances(Transforms, false, true);
}

// ---------------------------------------------------------------- petals

ASoraPetals::ASoraPetals()
{
	PrimaryActorTick.bCanEverTick = true;
	Instances = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("Instances"));
	RootComponent = Instances;
	Instances->SetCastShadow(false);
	Instances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ASoraPetals::BeginPlay()
{
	Super::BeginPlay();
	if (!PetalMesh)
	{
		SetActorTickEnabled(false);
		return;
	}
	Instances->SetStaticMesh(PetalMesh);
	UMaterialInterface* Mat = PetalMaterial;
	if (!Mat)
	{
		// Glowing, two-sided soft-pink flakes (M_FX is unlit, so they never turn into dark specks against the sun).
		if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Sora/Materials/M_FX.M_FX")))
		{
			UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base, this);
			MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, 0.6f, 0.76f));
			MID->SetScalarParameterValue(TEXT("Glow"), 1.2f);
			MID->SetScalarParameterValue(TEXT("Opacity"), 0.95f);
			Mat = MID;
		}
	}
	if (Mat)
	{
		for (int32 i = 0; i < Instances->GetNumMaterials(); ++i)
		{
			Instances->SetMaterial(i, Mat);
		}
	}
	// ~7 cm petals regardless of the source mesh size (a plane has zero height, so use its largest side).
	BaseScale = 7.f / FMath::Max(1.f, (float)PetalMesh->GetBoundingBox().GetSize().GetMax());

	const FVector C = GetActorLocation();
	TArray<FTransform> Transforms;
	for (int32 i = 0; i < Count; ++i)
	{
		FPetal P;
		P.Pos = C + FVector(FMath::FRandRange(-Radius, Radius), FMath::FRandRange(-Radius, Radius), FMath::FRandRange(0.f, 900.f));
		P.Vel = FVector(FMath::FRandRange(60.f, 120.f), FMath::FRandRange(-30.f, 30.f), FMath::FRandRange(-60.f, -35.f));
		P.Rot = FRotator(FMath::FRandRange(0.f, 360.f), FMath::FRandRange(0.f, 360.f), FMath::FRandRange(0.f, 360.f));
		P.Spin = FRotator(FMath::FRandRange(-90.f, 90.f), FMath::FRandRange(-120.f, 120.f), FMath::FRandRange(-90.f, 90.f));
		P.Phase = FMath::FRandRange(0.f, 6.f);
		Petals.Add(P);
		Transforms.Emplace(P.Rot, P.Pos, FVector(BaseScale));
	}
	Instances->AddInstances(Transforms, false, true);
}

void ASoraPetals::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Follow the player so the air around the hero is always full of petals.
	FVector Center = GetActorLocation();
	if (const APawn* Hero = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		Center = Hero->GetActorLocation();
	}
	const float Time = GetWorld()->GetTimeSeconds();

	TArray<FTransform> Transforms;
	Transforms.Reserve(Petals.Num());
	for (FPetal& P : Petals)
	{
		const FVector Flutter(FMath::Sin(Time * 1.7f + P.Phase) * 40.f, FMath::Cos(Time * 1.3f + P.Phase) * 40.f, 0.f);
		P.Pos += (P.Vel + Flutter) * DeltaSeconds;
		P.Rot += P.Spin * DeltaSeconds;

		// Recycle petals that drift out of the box around the hero
		FVector Rel = P.Pos - Center;
		if (Rel.Z < -150.f || FMath::Abs(Rel.X) > Radius || FMath::Abs(Rel.Y) > Radius)
		{
			P.Pos = Center + FVector(FMath::FRandRange(-Radius, Radius * 0.3f), FMath::FRandRange(-Radius, Radius), FMath::FRandRange(500.f, 1000.f));
		}
		Transforms.Emplace(P.Rot, P.Pos, FVector(BaseScale));
	}
	Instances->BatchUpdateInstancesTransforms(0, Transforms, true, true, true);
}
