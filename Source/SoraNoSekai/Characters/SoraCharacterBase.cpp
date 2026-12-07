#include "Characters/SoraCharacterBase.h"
#include "Components/SoraAttributeComponent.h"
#include "Components/SoraCombatComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "SoraNoSekai.h"
#include "Animation/AnimInstance.h"
#include "Engine/SkeletalMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Animation/SoraAnimInstance.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/CommandLine.h"
#include "Core/SoraAudio.h"

ASoraCharacterBase::ASoraCharacterBase()
{
	PrimaryActorTick.bCanEverTick = true;

	// The follow camera must never get pushed in by other characters' bodies.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	// Katana built from basic shapes along +Z: handle 0..24, guard at 25, blade 26..106 cm.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> SteelMat(TEXT("/Game/Sora/Materials/MI_Steel.MI_Steel"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GoldMat(TEXT("/Game/Sora/Materials/MI_Gold.MI_Gold"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GripMat(TEXT("/Game/Sora/Materials/MI_ToriiBlack.MI_ToriiBlack"));

	KatanaRoot = CreateDefaultSubobject<USceneComponent>(TEXT("KatanaRoot"));
	KatanaRoot->SetupAttachment(GetMesh());
	auto MakePart = [this](const TCHAR* Name, UStaticMesh* PartMesh, UMaterialInterface* Mat, const FVector& Loc, const FVector& Scale)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(KatanaRoot);
		Part->SetStaticMesh(PartMesh);
		Part->SetMaterial(0, Mat);
		Part->SetRelativeLocation(Loc);
		Part->SetRelativeScale3D(Scale);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(true);
		Part->SetRenderCustomDepth(true); // outlined like the characters
		return Part;
	};
	UStaticMesh* Cube = CubeMesh.Succeeded() ? CubeMesh.Object : nullptr;
	UStaticMesh* Cyl = CylMesh.Succeeded() ? CylMesh.Object : nullptr;
	KatanaHandle = MakePart(TEXT("KatanaHandle"), Cyl, GripMat.Succeeded() ? GripMat.Object : nullptr, FVector(0.f, 0.f, 12.f), FVector(0.035f, 0.035f, 0.24f));
	KatanaGuard = MakePart(TEXT("KatanaGuard"), Cyl, GoldMat.Succeeded() ? GoldMat.Object : nullptr, FVector(0.f, 0.f, 25.f), FVector(0.085f, 0.085f, 0.012f));
	KatanaBlade = MakePart(TEXT("KatanaBlade"), Cube, SteelMat.Succeeded() ? SteelMat.Object : nullptr, FVector(0.f, 0.f, 66.f), FVector(0.032f, 0.008f, 0.8f));

	Attributes = CreateDefaultSubobject<USoraAttributeComponent>(TEXT("Attributes"));
	Combat = CreateDefaultSubobject<USoraCombatComponent>(TEXT("Combat"));

	// Body: the imported Mixamo knight driven by our C++ animation system.
	// Falls back to the engine tutorial mannequin if the knight has not been imported yet.
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> KnightMesh(
		TEXT("/Game/Sora/Characters/Knight/SK_Knight.SK_Knight"));
	if (KnightMesh.Succeeded())
	{
		GetMesh()->SetSkeletalMesh(KnightMesh.Object);
		GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -92.f), FRotator(0.f, -90.f, 0.f));
		GetMesh()->SetAnimInstanceClass(USoraAnimInstance::StaticClass());
	}
	else
	{
		static ConstructorHelpers::FObjectFinder<USkeletalMesh> PlaceholderMesh(
			TEXT("/Engine/Tutorial/SubEditors/TutorialAssets/Character/TutorialTPP.TutorialTPP"));
		static ConstructorHelpers::FClassFinder<UAnimInstance> PlaceholderAnim(
			TEXT("/Engine/Tutorial/SubEditors/TutorialAssets/Character/TutorialTPP_AnimBlueprint"));
		if (PlaceholderMesh.Succeeded())
		{
			GetMesh()->SetSkeletalMesh(PlaceholderMesh.Object);
			GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -90.f), FRotator(0.f, -90.f, 0.f));
		}
		if (PlaceholderAnim.Succeeded())
		{
			GetMesh()->SetAnimInstanceClass(PlaceholderAnim.Class);
		}
	}
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	GetMesh()->SetRenderCustomDepth(true); // anime outline is drawn only around characters
	GetMesh()->LightingChannels.bChannel1 = true; // receives the hero's camera fill light (world does not)
}

void ASoraCharacterBase::BeginPlay()
{
	// Team tag goes first so the combat component can compare teams cheaply.
	Tags.Remove(Team);
	Tags.Insert(Team, 0);

	Super::BeginPlay();

	if (BodyMaterial)
	{
		for (int32 i = 0; i < GetMesh()->GetNumMaterials(); ++i)
		{
			UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BodyMaterial, this);
			GetMesh()->SetMaterial(i, MID);
			BodyMaterials.Add(MID);
		}
	}

	AttachKatana();

	Attributes->OnHealthChanged.AddDynamic(this, &ASoraCharacterBase::HandleHealthChanged);
	Attributes->OnDeath.AddDynamic(this, &ASoraCharacterBase::HandleDeath);
}

void ASoraCharacterBase::AttachKatana()
{
	if (!bShowKatana)
	{
		KatanaRoot->SetVisibility(false, true);
		return;
	}
	if (BladeMaterial)
	{
		KatanaBlade->SetMaterial(0, BladeMaterial);
	}

	// Mixamo bone names vary ("mixamorig:RightHand", "mixamorig_RightHand", "RightHand"): find it.
	FName HandBone = NAME_None;
	for (int32 i = 0; i < GetMesh()->GetNumBones(); ++i)
	{
		const FString Name = GetMesh()->GetBoneName(i).ToString();
		if (Name.EndsWith(TEXT("RightHand")))
		{
			HandBone = GetMesh()->GetBoneName(i);
			break;
		}
	}
	if (HandBone.IsNone())
	{
		KatanaRoot->SetVisibility(false, true);
		return;
	}
	// Tuning aid: -SoraKatanaRot=P,Y,R overrides the grip rotation for quick visual checks.
	FString RotArg;
	if (FParse::Value(FCommandLine::Get(), TEXT("SoraKatanaRot="), RotArg))
	{
		TArray<FString> Parts;
		RotArg.ParseIntoArray(Parts, TEXT(","));
		if (Parts.Num() == 3)
		{
			KatanaRotation = FRotator(FCString::Atof(*Parts[0]), FCString::Atof(*Parts[1]), FCString::Atof(*Parts[2]));
		}
	}
	KatanaRoot->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, HandBone);
	// Grip the middle of the handle; scale compensates for the actor scale (bosses are bigger).
	KatanaRoot->SetRelativeLocationAndRotation(KatanaOffset + FVector(0.f, 0.f, -12.f), KatanaRotation);
}

bool ASoraCharacterBase::PlayAnim(FName Key, float Duration, bool bHoldLastFrame)
{
	USoraAnimInstance* Anim = Cast<USoraAnimInstance>(GetMesh()->GetAnimInstance());
	return Anim && Anim->PlayAction(Key, Duration, bHoldLastFrame);
}

void ASoraCharacterBase::HandleHealthChanged(USoraAttributeComponent* InAttributes, float NewHealth, float Delta)
{
	if (Delta < 0.f)
	{
		FlashAmount = 3.f; // white hit flash, fades in Tick
	}
}

void ASoraCharacterBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (FlashAmount > 0.f)
	{
		FlashAmount = FMath::Max(0.f, FlashAmount - DeltaSeconds * 18.f);
		for (UMaterialInstanceDynamic* MID : BodyMaterials)
		{
			MID->SetScalarParameterValue(TEXT("Flash"), FlashAmount);
		}
	}
}

void ASoraCharacterBase::HandleDeath(AActor* Killer)
{
	if (bIsDead)
	{
		return;
	}
	bIsDead = true;
	USoraAudioSubsystem::Play(this, TEXT("death"), GetActorLocation(), 0.7f);

	Combat->Interrupt();

	if (ExperienceReward > 0 && Killer)
	{
		if (USoraAttributeComponent* KillerAttributes = Killer->FindComponentByClass<USoraAttributeComponent>())
		{
			KillerAttributes->AddExperience(ExperienceReward);
		}
	}

	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	const bool bAnimatedDeath = PlayAnim(TEXT("Death"), 1.6f, true);

	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!bAnimatedDeath && MeshComp && MeshComp->GetPhysicsAsset() && ShouldRagdollOnDeath())
	{
		MeshComp->SetCollisionProfileName(TEXT("Ragdoll"));
		MeshComp->SetSimulatePhysics(true);
	}

	if (CorpseLifeSpan > 0.f)
	{
		SetLifeSpan(CorpseLifeSpan);
	}

	UE_LOG(LogSora, Log, TEXT("%s died (killer: %s)"), *GetName(), *GetNameSafe(Killer));
}
