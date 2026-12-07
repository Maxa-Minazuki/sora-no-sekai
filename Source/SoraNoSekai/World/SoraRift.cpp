#include "World/SoraRift.h"
#include "Quests/SoraQuestSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

ASoraRift::ASoraRift()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	// Tall thin glowing slit = the crack
	Core = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Core"));
	Core->SetupAttachment(RootComponent);
	Core->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Core->SetCastShadow(false);
	Core->SetRelativeScale3D(FVector(0.15f, 1.2f, 4.5f));
	Core->SetRelativeRotation(FRotator(0.f, 0.f, 12.f));

	// Soft disc of light around it
	Halo = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Halo"));
	Halo->SetupAttachment(RootComponent);
	Halo->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Halo->SetCastShadow(false);
	Halo->SetRelativeScale3D(FVector(0.05f, 5.f, 6.f));

	if (Sphere.Succeeded())
	{
		Core->SetStaticMesh(Sphere.Object);
		Halo->SetStaticMesh(Sphere.Object);
	}

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(RootComponent);
	Light->SetLightColor(FLinearColor(0.7f, 0.3f, 1.f));
	Light->SetIntensity(3000.f);
	Light->SetAttenuationRadius(1500.f);
	Light->SetCastShadows(false);
}

void ASoraRift::BeginPlay()
{
	Super::BeginPlay();
	if (UMaterialInterface* FX = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Sora/Materials/M_FX.M_FX")))
	{
		CoreMat = UMaterialInstanceDynamic::Create(FX, this);
		CoreMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.95f, 0.85f, 1.f));
		CoreMat->SetScalarParameterValue(TEXT("Glow"), 6.f);
		Core->SetMaterial(0, CoreMat);

		HaloMat = UMaterialInstanceDynamic::Create(FX, this);
		HaloMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.55f, 0.2f, 1.f));
		HaloMat->SetScalarParameterValue(TEXT("Opacity"), 0.35f);
		Halo->SetMaterial(0, HaloMat);
	}
}

void ASoraRift::Activate()
{
	if (State == EState::Dormant)
	{
		State = EState::Active;
	}
}

void ASoraRift::Close()
{
	State = EState::Closed;
}

void ASoraRift::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;

	const float TargetSize = State == EState::Active ? 1.f : State == EState::Dormant ? 0.35f : 0.f;
	Size = FMath::FInterpTo(Size, TargetSize, DeltaSeconds, 1.5f);

	const float Pulse = 1.f + 0.06f * FMath::Sin(Age * 4.f);
	SetActorScale3D(FVector(FMath::Max(0.01f, Size * Pulse)));
	SetActorHiddenInGame(Size < 0.02f);
	Light->SetIntensity(3000.f * Size);
	Halo->AddLocalRotation(FRotator(0.f, 0.f, 15.f * DeltaSeconds));

	if (State == EState::Active && !bTriggered)
	{
		if (const APawn* Hero = UGameplayStatics::GetPlayerPawn(this, 0))
		{
			FVector Ground = GetActorLocation();
			Ground.Z -= HeightAboveGround;
			if (FVector::Dist2D(Hero->GetActorLocation(), Ground) < TriggerRadius)
			{
				bTriggered = true;
				if (USoraQuestSubsystem* Quests = USoraQuestSubsystem::Get(this))
				{
					Quests->NotifyRiftReached();
				}
			}
		}
	}
}
