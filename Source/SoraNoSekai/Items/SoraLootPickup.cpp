#include "Items/SoraLootPickup.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SoraInventoryComponent.h"
#include "Characters/SoraPlayerCharacter.h"
#include "FX/SoraFXActor.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

ASoraLootPickup::ASoraLootPickup()
{
	PrimaryActorTick.bCanEverTick = true;

	Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("Trigger"));
	Trigger->InitSphereRadius(40.f);
	Trigger->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RootComponent = Trigger;

	Crystal = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Crystal"));
	Crystal->SetupAttachment(Trigger);
	Crystal->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Crystal->SetCastShadow(false);
	Crystal->SetRelativeScale3D(FVector(0.22f, 0.22f, 0.42f));
	Crystal->SetRelativeRotation(FRotator(0.f, 0.f, 45.f));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube.Succeeded())
	{
		Crystal->SetStaticMesh(Cube.Object);
	}

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Trigger);
	Glow->SetIntensity(800.f);
	Glow->SetAttenuationRadius(260.f);
	Glow->SetCastShadows(false);
}

ASoraLootPickup* ASoraLootPickup::SpawnLoot(UWorld* World, const FVector& Location, const FSoraItem& InItem)
{
	if (!World || !InItem.IsValid())
	{
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ASoraLootPickup* Loot = World->SpawnActor<ASoraLootPickup>(Location, FRotator::ZeroRotator, Params);
	if (Loot)
	{
		Loot->Item = InItem;
		// Pop out of the body in a little arc
		Loot->Velocity = FVector(FMath::FRandRange(-180.f, 180.f), FMath::FRandRange(-180.f, 180.f), 420.f);
	}
	return Loot;
}

void ASoraLootPickup::BeginPlay()
{
	Super::BeginPlay();
	BaseLocation = GetActorLocation();
	HoverZ = BaseLocation.Z - 45.f; // spawned at a body centre: hover a bit above the ground

	const FLinearColor Color = FSoraItemDatabase::RarityColor(Item.Rarity);
	if (UMaterialInterface* FX = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Sora/Materials/M_FX.M_FX")))
	{
		Material = UMaterialInstanceDynamic::Create(FX, this);
		Material->SetVectorParameterValue(TEXT("Color"), Color);
		Material->SetScalarParameterValue(TEXT("Opacity"), 0.95f);
		Material->SetScalarParameterValue(TEXT("Glow"), 3.f);
		Crystal->SetMaterial(0, Material);
	}
	Glow->SetLightColor(Color);
	SetLifeSpan(90.f);
}

void ASoraLootPickup::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;

	ASoraPlayerCharacter* Hero = Cast<ASoraPlayerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));

	if (Age < 0.6f)
	{
		// Toss arc, then settle at hover height
		Velocity.Z -= 1400.f * DeltaSeconds;
		BaseLocation += Velocity * DeltaSeconds;
		BaseLocation.Z = FMath::Max(BaseLocation.Z, HoverZ);
	}
	else if (Hero && !Hero->IsDead())
	{
		// Magnet: fly into the hero when close
		const FVector ToHero = Hero->GetActorLocation() - BaseLocation;
		const float Dist = ToHero.Size();
		if (Dist < 320.f)
		{
			BaseLocation += ToHero.GetSafeNormal() * FMath::Max(600.f, 2400.f - Dist * 5.f) * DeltaSeconds;
		}
		if (Dist < 70.f)
		{
			if (USoraInventoryComponent* Inv = Hero->FindComponentByClass<USoraInventoryComponent>())
			{
				if (Inv->AddItem(Item))
				{
					ASoraFXActor::SpawnBurst(GetWorld(), GetActorLocation(), 45.f, FSoraItemDatabase::RarityColor(Item.Rarity), 0.25f);
					Destroy();
					return;
				}
			}
		}
	}

	const float Bob = FMath::Sin(Age * 3.f) * 10.f;
	SetActorLocation(BaseLocation + FVector(0.f, 0.f, Bob));
	Crystal->AddLocalRotation(FRotator(0.f, 140.f * DeltaSeconds, 0.f));
}
