#include "Characters/SoraPlayerCharacter.h"
#include "Components/SoraAttributeComponent.h"
#include "Components/SoraCombatComponent.h"
#include "Components/SoraSkillComponent.h"
#include "Components/SoraInventoryComponent.h"
#include "Items/SoraItem.h"
#include "Characters/SoraNPC.h"
#include "UI/SoraHUD.h"
#include "TimerManager.h"
#include "Core/SoraSaveGame.h"
#include "Animation/SoraAnimInstance.h"
#include "Components/PointLightComponent.h"
#include "Input/SoraCommand.h"
#include "Core/SoraGameFacade.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/Engine.h"
#include "Core/SoraAudio.h"
#include "Core/SoraAutoTest.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/CapsuleComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "EngineUtils.h"
#include "Kismet/KismetMathLibrary.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ASoraPlayerCharacter::ASoraPlayerCharacter()
{
	Team = TEXT("Player");

	// The hero keeps the knight's own textures; enemies are recoloured as shadow Kage.

	GetCapsuleComponent()->InitCapsuleSize(38.f, 92.f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.f, 720.f, 0.f);
	Movement->MaxWalkSpeed = WalkSpeed;
	Movement->JumpZVelocity = 620.f;
	Movement->AirControl = 0.35f;
	Movement->BrakingDecelerationWalking = 2000.f;

	Skills = CreateDefaultSubobject<USoraSkillComponent>(TEXT("Skills"));
	Inventory = CreateDefaultSubobject<USoraInventoryComponent>(TEXT("Inventory"));

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 420.f;
	CameraBoom->SocketOffset = FVector(0.f, 45.f, 60.f);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 12.f;
	CameraBoom->CameraLagMaxDistance = 220.f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->FieldOfView = 80.f;

	// Character fill light from the camera side so the dark armour never turns into a silhouette.
	CharacterLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("CharacterLight"));
	CharacterLight->SetupAttachment(FollowCamera);
	CharacterLight->SetRelativeLocation(FVector(120.f, 0.f, 40.f));
	CharacterLight->SetIntensity(350.f);
	CharacterLight->SetAttenuationRadius(900.f);
	CharacterLight->SetLightColor(FLinearColor(0.85f, 0.9f, 1.f));
	CharacterLight->SetCastShadows(false);
	CharacterLight->LightingChannels.bChannel0 = false; // characters only: no white disc on the ground
	CharacterLight->LightingChannels.bChannel1 = true;
}

void ASoraPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	CorpseLifeSpan = 0.f; // the hero is never removed
	RespawnLocation = GetActorLocation();
	RespawnRotation = GetActorRotation();

	// Starting kit: the guardian's katana and some food for the road.
	if (Inventory->GetItems().Num() == 0 && !Inventory->GetEquipped(ESoraItemSlot::Weapon).IsValid())
	{
		Inventory->AddItem(FSoraItemDatabase::Get().Clone(TEXT("katana_kaze")));
		Inventory->UseOrEquip(0);
		FSoraItem Food = FSoraItemDatabase::Get().Clone(TEXT("onigiri"));
		Food.Count = 2;
		Inventory->AddItem(Food);
	}
}

// ---------------------------------------------------------------------------
// Input
// ---------------------------------------------------------------------------

namespace
{
	UInputAction* MakeAction(UObject* Outer, const TCHAR* Name, EInputActionValueType Type)
	{
		UInputAction* Action = NewObject<UInputAction>(Outer, Name);
		Action->ValueType = Type;
		return Action;
	}
}

void ASoraPlayerCharacter::BuildInput()
{
	if (MappingContext)
	{
		return;
	}

	MoveAction = MakeAction(this, TEXT("IA_Move"), EInputActionValueType::Axis2D);
	LookAction = MakeAction(this, TEXT("IA_Look"), EInputActionValueType::Axis2D);
	JumpAction = MakeAction(this, TEXT("IA_Jump"), EInputActionValueType::Boolean);
	SprintAction = MakeAction(this, TEXT("IA_Sprint"), EInputActionValueType::Boolean);
	DodgeAction = MakeAction(this, TEXT("IA_Dodge"), EInputActionValueType::Boolean);
	LightAttackAction = MakeAction(this, TEXT("IA_LightAttack"), EInputActionValueType::Boolean);
	HeavyAttackAction = MakeAction(this, TEXT("IA_HeavyAttack"), EInputActionValueType::Boolean);
	LockOnAction = MakeAction(this, TEXT("IA_LockOn"), EInputActionValueType::Boolean);

	MappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Default"));
	UInputMappingContext* Ctx = MappingContext;

	// WASD -> 2D axis. W/S feed Y (swizzle), S and A are negated.
	auto MapMoveKey = [Ctx, this](FKey Key, bool bSwizzle, bool bNegate)
	{
		FEnhancedActionKeyMapping& Mapping = Ctx->MapKey(MoveAction, Key);
		if (bSwizzle)
		{
			UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(Ctx);
			Swizzle->Order = EInputAxisSwizzle::YXZ;
			Mapping.Modifiers.Add(Swizzle);
		}
		if (bNegate)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(Ctx));
		}
	};
	MapMoveKey(EKeys::W, true, false);
	MapMoveKey(EKeys::S, true, true);
	MapMoveKey(EKeys::D, false, false);
	MapMoveKey(EKeys::A, false, true);
	Ctx->MapKey(MoveAction, EKeys::Gamepad_Left2D);

	// Mouse: invert Y so moving the mouse up looks up.
	{
		FEnhancedActionKeyMapping& Mapping = Ctx->MapKey(LookAction, EKeys::Mouse2D);
		UInputModifierNegate* NegateY = NewObject<UInputModifierNegate>(Ctx);
		NegateY->bX = false;
		NegateY->bY = true;
		NegateY->bZ = false;
		Mapping.Modifiers.Add(NegateY);
	}
	{
		FEnhancedActionKeyMapping& Mapping = Ctx->MapKey(LookAction, EKeys::Gamepad_Right2D);
		UInputModifierNegate* NegateY = NewObject<UInputModifierNegate>(Ctx);
		NegateY->bX = false;
		NegateY->bY = true;
		NegateY->bZ = false;
		Mapping.Modifiers.Add(NegateY);
		UInputModifierScalar* Scale = NewObject<UInputModifierScalar>(Ctx);
		Scale->Scalar = FVector(2.5f, 2.5f, 1.f);
		Mapping.Modifiers.Add(Scale);
	}

	Ctx->MapKey(JumpAction, EKeys::SpaceBar);
	Ctx->MapKey(JumpAction, EKeys::Gamepad_FaceButton_Bottom);

	Ctx->MapKey(SprintAction, EKeys::LeftShift);
	Ctx->MapKey(SprintAction, EKeys::Gamepad_LeftThumbstick);

	Ctx->MapKey(DodgeAction, EKeys::LeftAlt);
	Ctx->MapKey(DodgeAction, EKeys::C);
	Ctx->MapKey(DodgeAction, EKeys::Gamepad_FaceButton_Right);

	Ctx->MapKey(LightAttackAction, EKeys::LeftMouseButton);
	Ctx->MapKey(LightAttackAction, EKeys::Gamepad_FaceButton_Left);

	Ctx->MapKey(HeavyAttackAction, EKeys::RightMouseButton);
	Ctx->MapKey(HeavyAttackAction, EKeys::Gamepad_FaceButton_Top);

	Ctx->MapKey(LockOnAction, EKeys::MiddleMouseButton);
	Ctx->MapKey(LockOnAction, EKeys::Tab);
	Ctx->MapKey(LockOnAction, EKeys::Gamepad_RightThumbstick);

	InteractAction = MakeAction(this, TEXT("IA_Interact"), EInputActionValueType::Boolean);
	Ctx->MapKey(InteractAction, EKeys::E);
	Ctx->MapKey(InteractAction, EKeys::F);
	Ctx->MapKey(InteractAction, EKeys::Gamepad_DPad_Down);

	QuickHealAction = MakeAction(this, TEXT("IA_QuickHeal"), EInputActionValueType::Boolean);
	Ctx->MapKey(QuickHealAction, EKeys::Q);
	Ctx->MapKey(QuickHealAction, EKeys::Gamepad_DPad_Up);

	// Menu actions must keep working while the game is paused.
	MenuAction = MakeAction(this, TEXT("IA_Menu"), EInputActionValueType::Boolean);
	MenuUpAction = MakeAction(this, TEXT("IA_MenuUp"), EInputActionValueType::Boolean);
	MenuDownAction = MakeAction(this, TEXT("IA_MenuDown"), EInputActionValueType::Boolean);
	MenuConfirmAction = MakeAction(this, TEXT("IA_MenuConfirm"), EInputActionValueType::Boolean);
	for (UInputAction* A : { MenuAction.Get(), MenuUpAction.Get(), MenuDownAction.Get(), MenuConfirmAction.Get() })
	{
		A->bTriggerWhenPaused = true;
	}
	Ctx->MapKey(MenuAction, EKeys::I);
	Ctx->MapKey(MenuAction, EKeys::K);
	Ctx->MapKey(MenuAction, EKeys::Gamepad_Special_Right);
	Ctx->MapKey(MenuUpAction, EKeys::W);
	Ctx->MapKey(MenuUpAction, EKeys::Up);
	Ctx->MapKey(MenuDownAction, EKeys::S);
	Ctx->MapKey(MenuDownAction, EKeys::Down);
	Ctx->MapKey(MenuConfirmAction, EKeys::E);
	Ctx->MapKey(MenuConfirmAction, EKeys::Enter);
	Ctx->MapKey(MenuConfirmAction, EKeys::SpaceBar);
	Ctx->MapKey(MenuConfirmAction, EKeys::Gamepad_FaceButton_Bottom);

	PauseAction = MakeAction(this, TEXT("IA_Pause"), EInputActionValueType::Boolean);
	MenuLeftAction = MakeAction(this, TEXT("IA_MenuLeft"), EInputActionValueType::Boolean);
	MenuRightAction = MakeAction(this, TEXT("IA_MenuRight"), EInputActionValueType::Boolean);
	for (UInputAction* A : { PauseAction.Get(), MenuLeftAction.Get(), MenuRightAction.Get() })
	{
		A->bTriggerWhenPaused = true;
	}
	Ctx->MapKey(PauseAction, EKeys::Escape);      // packaged game
	Ctx->MapKey(PauseAction, EKeys::P);           // in the editor Esc stops play, so P works too
	Ctx->MapKey(PauseAction, EKeys::Gamepad_Special_Left);
	Ctx->MapKey(MenuLeftAction, EKeys::A);
	Ctx->MapKey(MenuLeftAction, EKeys::Left);
	Ctx->MapKey(MenuLeftAction, EKeys::Gamepad_DPad_Left);
	Ctx->MapKey(MenuRightAction, EKeys::D);
	Ctx->MapKey(MenuRightAction, EKeys::Right);
	Ctx->MapKey(MenuRightAction, EKeys::Gamepad_DPad_Right);
	Ctx->MapKey(MenuUpAction, EKeys::Gamepad_DPad_Up);
	Ctx->MapKey(MenuDownAction, EKeys::Gamepad_DPad_Down);

	const FKey SkillKeys[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four };
	const FKey SkillPad[] = { EKeys::Gamepad_LeftShoulder, EKeys::Gamepad_RightShoulder,
		EKeys::Gamepad_LeftTrigger, EKeys::Gamepad_RightTrigger };
	for (int32 i = 0; i < 4; ++i)
	{
		UInputAction* Action = MakeAction(this, *FString::Printf(TEXT("IA_Skill%d"), i + 1), EInputActionValueType::Boolean);
		Action->bTriggerWhenPaused = true; // upgrades skills from the menu
		SkillActions.Add(Action);
		Ctx->MapKey(Action, SkillKeys[i]);
		Ctx->MapKey(Action, SkillPad[i]);
	}
}

void ASoraPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	BuildInput();

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Subsystem->ClearAllMappings();
			Subsystem->AddMappingContext(MappingContext, 0);
		}
	}

	// First possession: show the title screen (skipped by the automated test).
	if (!bTitleShown)
	{
		bTitleShown = true;
		if (!ASoraAutoTest::IsRequested())
		{
			OpenTitle();
		}
		Attributes->OnLevelUp.AddDynamic(this, &ASoraPlayerCharacter::HandleLevelUpSave);
		if (USoraQuestSubsystem* Quests = USoraQuestSubsystem::Get(this))
		{
			Quests->OnQuestChanged.AddUObject(this, &ASoraPlayerCharacter::SaveProgress);
		}
	}

	UEnhancedInputComponent* Input = CastChecked<UEnhancedInputComponent>(PlayerInputComponent);
	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ASoraPlayerCharacter::Move);
	Input->BindAction(MoveAction, ETriggerEvent::Completed, this, &ASoraPlayerCharacter::MoveCompleted);
	Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &ASoraPlayerCharacter::Look);
	Input->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
	Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	Input->BindAction(SprintAction, ETriggerEvent::Started, this, &ASoraPlayerCharacter::StartSprint);
	Input->BindAction(SprintAction, ETriggerEvent::Completed, this, &ASoraPlayerCharacter::StopSprint);
	CreateCommands();
	Input->BindAction(DodgeAction, ETriggerEvent::Started, this, &ASoraPlayerCharacter::OnDodgePressed);
	Input->BindAction(LightAttackAction, ETriggerEvent::Started, this, &ASoraPlayerCharacter::OnLightPressed);
	Input->BindAction(HeavyAttackAction, ETriggerEvent::Started, this, &ASoraPlayerCharacter::OnHeavyPressed);
	Input->BindAction(LockOnAction, ETriggerEvent::Started, this, &ASoraPlayerCharacter::ToggleLockOn);
	Input->BindAction(SkillActions[0], ETriggerEvent::Started, this, &ASoraPlayerCharacter::Skill1);
	Input->BindAction(SkillActions[1], ETriggerEvent::Started, this, &ASoraPlayerCharacter::Skill2);
	Input->BindAction(SkillActions[2], ETriggerEvent::Started, this, &ASoraPlayerCharacter::Skill3);
	Input->BindAction(SkillActions[3], ETriggerEvent::Started, this, &ASoraPlayerCharacter::Skill4);
	Input->BindAction(QuickHealAction, ETriggerEvent::Started, this, &ASoraPlayerCharacter::OnHealPressed);
	Input->BindAction(InteractAction, ETriggerEvent::Started, this, &ASoraPlayerCharacter::OnInteractPressed);
	Input->BindAction(MenuAction, ETriggerEvent::Started, this, &ASoraPlayerCharacter::ToggleMenu);
	Input->BindAction(MenuUpAction, ETriggerEvent::Started, this, &ASoraPlayerCharacter::MenuUp);
	Input->BindAction(MenuDownAction, ETriggerEvent::Started, this, &ASoraPlayerCharacter::MenuDown);
	Input->BindAction(MenuConfirmAction, ETriggerEvent::Started, this, &ASoraPlayerCharacter::MenuConfirm);
	Input->BindAction(PauseAction, ETriggerEvent::Started, this, &ASoraPlayerCharacter::TogglePause);
	Input->BindAction(MenuLeftAction, ETriggerEvent::Started, this, &ASoraPlayerCharacter::PauseLeft);
	Input->BindAction(MenuRightAction, ETriggerEvent::Started, this, &ASoraPlayerCharacter::PauseRight);
}

void ASoraPlayerCharacter::CreateCommands()
{
	if (Commands)
	{
		return;
	}
	Commands = NewObject<USoraCommandInvoker>(this);
	CmdLight = NewObject<USoraCommand_LightAttack>(this);
	CmdHeavy = NewObject<USoraCommand_HeavyAttack>(this);
	CmdDodge = NewObject<USoraCommand_Dodge>(this);
	CmdInteract = NewObject<USoraCommand_Interact>(this);
	CmdHeal = NewObject<USoraCommand_QuickHeal>(this);
	for (int32 i = 0; i < USoraSkillComponent::NumSlots; ++i)
	{
		USoraCommand_Skill* Cmd = NewObject<USoraCommand_Skill>(this);
		Cmd->Slot = i;
		CmdSkills.Add(Cmd);
	}
}

const TArray<FString>& ASoraPlayerCharacter::GetCommandHistory() const
{
	static const TArray<FString> Empty;
	return Commands ? Commands->GetHistory() : Empty;
}

void ASoraPlayerCharacter::OnSkillPressed(int32 Slot)
{
	if (bMenuOpen)
	{
		Skills->UpgradeSkill(Slot); // in the menu the number keys upgrade skills
		return;
	}
	if (CmdSkills.IsValidIndex(Slot))
	{
		RunCommand(CmdSkills[Slot]);
	}
}

bool ASoraPlayerCharacter::UseSkill(int32 Slot)
{
	if (IsDead() || IsInDialogue())
	{
		return false;
	}
	FaceAttackDirection();
	return Skills->TryActivate(Slot);
}

void ASoraPlayerCharacter::UpdateDialogueCamera(float DeltaSeconds)
{
	// Over-the-shoulder close-up on the speaker while talking, smooth return afterwards.
	const AActor* Partner = IsInDialogue() ? DialoguePartner.Get() : nullptr;
	const float TargetArm = Partner ? 260.f : DefaultArmLength;
	const FVector TargetOffset = Partner ? FVector(0.f, 75.f, 25.f) : FVector(0.f, 45.f, 60.f);
	CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, TargetArm, DeltaSeconds, 4.f);
	CameraBoom->SocketOffset = FMath::VInterpTo(CameraBoom->SocketOffset, TargetOffset, DeltaSeconds, 4.f);
	if (Partner && Controller)
	{
		const FVector Face = Partner->GetActorLocation() + FVector(0.f, 0.f, 60.f);
		const FRotator Desired = (Face - FollowCamera->GetComponentLocation()).Rotation();
		Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(), Desired, DeltaSeconds, 3.f));
	}
}

void ASoraPlayerCharacter::HandleDeath(AActor* Killer)
{
	Super::HandleDeath(Killer);
	SetLockOnTarget(nullptr);

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (ASoraHUD* HUD = Cast<ASoraHUD>(PC->GetHUD()))
		{
			HUD->ShowBanner(TEXT("ПОВЕРЖЕН"), TEXT("Ветер возвращает стража к началу острова..."), 3.f);
		}
	}

	FTimerHandle Handle;
	GetWorldTimerManager().SetTimer(Handle, this, &ASoraPlayerCharacter::Respawn, 3.5f, false);
}

void ASoraPlayerCharacter::Respawn()
{
	bIsDead = false;
	if (USoraAnimInstance* Anim = Cast<USoraAnimInstance>(GetMesh()->GetAnimInstance()))
	{
		Anim->StopAction(0.25f);
	}
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	TeleportTo(RespawnLocation, RespawnRotation);
	Attributes->RestoreFull();
}

ASoraNPC* ASoraPlayerCharacter::FindTalkableNPC() const
{
	for (TActorIterator<ASoraNPC> It(GetWorld()); It; ++It)
	{
		if (FVector::Dist(It->GetActorLocation(), GetActorLocation()) <= It->InteractRadius)
		{
			return *It;
		}
	}
	return nullptr;
}

bool ASoraPlayerCharacter::Interact()
{
	if (IsDead() || bMenuOpen)
	{
		return false;
	}

	if (IsInDialogue())
	{
		// First press finishes the typewriter, the next one turns the page.
		if (DialogueReveal < Dialogue[DialogueIndex].Text.Len())
		{
			DialogueReveal = 10000.f;
			return true;
		}
		USoraAudioSubsystem::Play(this, TEXT("page"), FVector::ZeroVector, 0.6f);
		DialogueReveal = 0.f;
		++DialogueIndex;
		if (!IsInDialogue())
		{
			Dialogue.Reset();
			DialogueIndex = INDEX_NONE;
			if (USoraQuestSubsystem* Quests = USoraQuestSubsystem::Get(this))
			{
				Quests->FinishDialogue(); // the story moves on only now
			}
		}
		return true;
	}

	ASoraNPC* NPC = FindTalkableNPC();
	USoraQuestSubsystem* Quests = USoraQuestSubsystem::Get(this);
	if (NPC && Quests)
	{
		NPC->FaceActor(this);
		NPC->PlayAnim(TEXT("Talk"));
		const FVector ToNPC = (NPC->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		SetActorRotation(ToNPC.Rotation());
		Dialogue = Quests->Talk();
		DialogueIndex = Dialogue.Num() > 0 ? 0 : INDEX_NONE;
		DialogueReveal = 0.f;
		DialoguePartner = NPC;
		return true;
	}
	return false;
}

bool ASoraPlayerCharacter::QuickHeal()
{
	return !IsDead() && !bMenuOpen && Inventory->QuickHeal();
}

bool ASoraPlayerCharacter::HasSave() const
{
	const USoraGameFacade* Game = USoraGameFacade::Get(this);
	return Game && Game->HasSave();
}

void ASoraPlayerCharacter::OpenTitle()
{
	bTitleOpen = true;
	// Cinematic view of the island behind the title (a CameraActor tagged "TitleCam" placed by the map script).
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
			if (It->ActorHasTag(TEXT("TitleCam")))
			{
				PC->SetViewTarget(*It); // instant: blends do not advance while the game is paused
				break;
			}
		}
	}
	TitleIndex = HasSave() ? 1 : 0; // default to "Continue" when there is a save
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetPause(true);
	}
}

void ASoraPlayerCharacter::ConfirmTitle()
{
	USoraGameFacade* Game = USoraGameFacade::Get(this);
	if (!Game)
	{
		return;
	}
	switch (TitleIndex)
	{
	case 0: // new game
		StartPlaying(false);
		Game->NewGame(this);
		break;
	case 1: // continue
		if (Game->HasSave())
		{
			StartPlaying(true);
			Game->ContinueGame(this);
		}
		break;
	default:
		Game->QuitGame();
		break;
	}
}

void ASoraPlayerCharacter::StartPlaying(bool bLoaded)
{
	bTitleOpen = false;
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetPause(false);
		PC->SetViewTargetWithBlend(this, 1.6f, VTBlend_Cubic); // swoop down from the title view to the hero
	}
	if (!bLoaded && ASoraAutoTest::IsRequested())
	{
		if (const USoraGameFacade* Game = USoraGameFacade::Get(this))
		{
			Game->ShowBanner(Game->GetIslandName().ToUpper(), TEXT("Остров Ветров — Сора но Сэкай"), 4.f);
		}
	}
}

void ASoraPlayerCharacter::SaveProgress()
{
	if (bTitleOpen)
	{
		return;
	}
	if (USoraGameFacade* Game = USoraGameFacade::Get(this))
	{
		Game->SaveGame(this);
	}
}

void ASoraPlayerCharacter::ToggleMenu()
{
	if (IsDead() || bTitleOpen || bPauseOpen)
	{
		return;
	}
	bMenuOpen = !bMenuOpen;
	MenuIndex = 0;
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetPause(bMenuOpen);
	}
}

// ---------------------------------------------------------------------------
// Pause menu: Continue / Graphics / FPS / Main menu / Quit
// ---------------------------------------------------------------------------

void ASoraPlayerCharacter::ContinueFromEnding()
{
	bEndingOpen = false;
	bEndingSeen = true;
	if (APlayerController* PC = Cast<APlayerController>(GetController())) PC->SetPause(bPauseOpen);
}

void ASoraPlayerCharacter::TogglePause()
{
	if (bTitleOpen || IsDead())
	{
		return;
	}
	if (bEndingOpen)
	{
		bEndingOpen = false; // Esc on the ending goes straight to the pause menu
		bEndingSeen = true;
	}
	if (bMenuOpen)
	{
		ToggleMenu(); // Esc closes the character menu first
		return;
	}
	bPauseOpen = !bPauseOpen;
	PauseIndex = 0;
	USoraAudioSubsystem::Play(this, TEXT("ui_ok"), FVector::ZeroVector, 0.7f);
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetPause(bPauseOpen);
	}
}

int32 ASoraPlayerCharacter::GetGraphicsQuality() const
{
	const UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	const int32 Level = Settings ? Settings->GetOverallScalabilityLevel() : 3;
	return Level < 0 ? 3 : FMath::Clamp(Level, 0, 3); // -1 = "custom" (engine default = Epic)
}

void ASoraPlayerCharacter::SetGraphicsQuality(int32 Level)
{
	if (UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr)
	{
		Settings->SetOverallScalabilityLevel(FMath::Clamp(Level, 0, 3));
		Settings->ApplySettings(false);
		Settings->SaveSettings();
	}
}

void ASoraPlayerCharacter::ChangePauseValue(int32 Direction)
{
	if (!bPauseOpen)
	{
		return;
	}
	if (PauseIndex == 1)
	{
		SetGraphicsQuality(FMath::Clamp(GetGraphicsQuality() + Direction, 0, 3));
	}
	else if (PauseIndex == 2)
	{
		if (USoraAudioSubsystem* Audio = USoraAudioSubsystem::Get(this))
		{
			float V = USoraAudioSubsystem::GetMasterVolume() + 0.1f * Direction;
			if (V > 1.05f) V = 0.f; // Enter past 100% wraps to mute
			Audio->SetMasterVolume(FMath::Clamp(V, 0.f, 1.f));
		}
	}
	else if (PauseIndex == 3)
	{
		bShowFPS = !bShowFPS;
	}
	USoraAudioSubsystem::Play(this, TEXT("ui_move"), FVector::ZeroVector, 0.6f);
}

void ASoraPlayerCharacter::ConfirmPause()
{
	switch (PauseIndex)
	{
	case 0: TogglePause(); break;                       // continue
	case 1: SetGraphicsQuality((GetGraphicsQuality() + 1) % 4); break; // Enter cycles Low..Ultra
	case 2: ChangePauseValue(+1); break;                // volume +10%
	case 3: bShowFPS = !bShowFPS; break;                // toggle FPS
	case 4:                                             // back to the title screen
		SaveProgress();
		bPauseOpen = false;
		OpenTitle();
		break;
	default:
		SaveProgress();
		if (USoraGameFacade* Game = USoraGameFacade::Get(this)) Game->QuitGame();
		break;
	}
}

void ASoraPlayerCharacter::PauseLeft()  { ChangePauseValue(-1); }
void ASoraPlayerCharacter::PauseRight() { ChangePauseValue(+1); }

void ASoraPlayerCharacter::MenuUp()
{
	if (bTitleOpen)
	{
		TitleIndex = (TitleIndex + 2) % 3;
		if (TitleIndex == 1 && !HasSave()) TitleIndex = 0;
		return;
	}
	if (bPauseOpen)
	{
		PauseIndex = (PauseIndex + 5) % 6;
		USoraAudioSubsystem::Play(this, TEXT("ui_move"), FVector::ZeroVector, 0.6f);
		return;
	}
	if (bMenuOpen)
	{
		MenuIndex = FMath::Max(0, MenuIndex - 1);
	}
}

void ASoraPlayerCharacter::MenuDown()
{
	if (bTitleOpen)
	{
		TitleIndex = (TitleIndex + 1) % 3;
		if (TitleIndex == 1 && !HasSave()) TitleIndex = 2;
		return;
	}
	if (bPauseOpen)
	{
		PauseIndex = (PauseIndex + 1) % 6;
		USoraAudioSubsystem::Play(this, TEXT("ui_move"), FVector::ZeroVector, 0.6f);
		return;
	}
	if (bMenuOpen)
	{
		MenuIndex = FMath::Min(FMath::Max(0, Inventory->GetItems().Num() - 1), MenuIndex + 1);
	}
}

void ASoraPlayerCharacter::MenuConfirm()
{
	if (bTitleOpen || bPauseOpen || bMenuOpen)
	{
		USoraAudioSubsystem::Play(this, TEXT("ui_ok"), FVector::ZeroVector, 0.7f);
	}
	if (bTitleOpen)
	{
		ConfirmTitle();
		return;
	}
	if (bEndingOpen)
	{
		ContinueFromEnding();
		return;
	}
	if (bPauseOpen)
	{
		ConfirmPause();
		return;
	}
	if (bMenuOpen)
	{
		Inventory->UseOrEquip(MenuIndex);
		MenuIndex = FMath::Clamp(MenuIndex, 0, FMath::Max(0, Inventory->GetItems().Num() - 1));
	}
}

// ---------------------------------------------------------------------------
// Movement
// ---------------------------------------------------------------------------

FVector ASoraPlayerCharacter::GetDesiredMoveDirection() const
{
	if (!Controller || LastMoveInput.IsNearlyZero())
	{
		return FVector::ZeroVector;
	}
	const FRotator YawRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);
	const FVector Forward = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector Right = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);
	return (Forward * LastMoveInput.Y + Right * LastMoveInput.X).GetSafeNormal();
}

void ASoraPlayerCharacter::Move(const FInputActionValue& Value)
{
	LastMoveInput = Value.Get<FVector2D>();

	if (IsDead() || Combat->IsAttacking() || IsInDialogue())
	{
		return; // committed to the swing / listening
	}

	const FVector Direction = GetDesiredMoveDirection();
	if (!Direction.IsNearlyZero())
	{
		AddMovementInput(Direction, FMath::Min(1.f, LastMoveInput.Size()));
	}
}

void ASoraPlayerCharacter::MoveCompleted(const FInputActionValue& Value)
{
	LastMoveInput = FVector2D::ZeroVector;
}

void ASoraPlayerCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(Axis.Y);
}

void ASoraPlayerCharacter::StartSprint()
{
	bWantsSprint = true;
}

void ASoraPlayerCharacter::StopSprint()
{
	bWantsSprint = false;
}

void ASoraPlayerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (Commands)
	{
		Commands->Tick(this, GetWorld()->GetTimeSeconds()); // retry buffered input
	}
	if (!bTitleOpen)
	{
		PlayTime += DeltaSeconds;
	}

	if (IsInDialogue())
	{
		DialogueReveal += DeltaSeconds * 42.f; // characters per second
	}
	UpdateDialogueCamera(DeltaSeconds);

	// Ending: a few seconds after the island is cleared, show the epilogue screen once.
	if (!bEndingSeen && !bEndingOpen)
	{
		const USoraQuestSubsystem* Quests = USoraQuestSubsystem::Get(this);
		if (Quests && Quests->GetCurrentStep().Objective == ESoraObjective::Done)
		{
			EndingTimer += DeltaSeconds;
			if (EndingTimer > 5.f)
			{
				bEndingOpen = true;
				EndingTime = 0.f;
				if (APlayerController* PC = Cast<APlayerController>(GetController())) PC->SetPause(true);
			}
		}
	}

	// Footsteps: one every ~1.6 m on the ground.
	if (!GetCharacterMovement()->IsFalling())
	{
		StepDistance += GetVelocity().Size2D() * DeltaSeconds;
		if (StepDistance > 160.f)
		{
			StepDistance = 0.f;
			bLeftStep = !bLeftStep;
			USoraAudioSubsystem::Play(this, bLeftStep ? TEXT("step1") : TEXT("step2"), GetActorLocation() - FVector(0, 0, 90), 0.35f);
		}
	}

	// Camera shake: random offset scaled by trauma², trauma decays quickly.
	if (CameraTrauma > 0.f)
	{
		CameraTrauma = FMath::Max(0.f, CameraTrauma - DeltaSeconds * 3.5f);
		const float Amount = FMath::Square(FMath::Min(CameraTrauma, 1.f)) * 9.f;
		FollowCamera->SetRelativeLocation(FVector(0.f, FMath::FRandRange(-Amount, Amount), FMath::FRandRange(-Amount, Amount)));
	}
	else
	{
		FollowCamera->SetRelativeLocation(FVector::ZeroVector);
	}

	if (IsDead())
	{
		return;
	}

	// Sprint drains stamina while actually moving.
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	const bool bMoving = GetVelocity().SizeSquared2D() > 100.f;
	bool bSprinting = bWantsSprint && bMoving && !Combat->IsBusy();
	if (bSprinting && !Attributes->SpendStamina(SprintStaminaPerSecond * DeltaSeconds))
	{
		bSprinting = false;
		bWantsSprint = false;
	}
	Movement->MaxWalkSpeed = bSprinting ? SprintSpeed : WalkSpeed;

	// Lock-on: keep the camera and the hero facing the target.
	AActor* Target = LockOnTarget.Get();
	if (Target)
	{
		const ASoraCharacterBase* TargetCharacter = Cast<ASoraCharacterBase>(Target);
		const float Distance = FVector::Dist(Target->GetActorLocation(), GetActorLocation());
		if ((TargetCharacter && TargetCharacter->IsDead()) || Distance > LockOnRange * 1.3f)
		{
			SetLockOnTarget(FindBestLockOnTarget()); // auto-switch to the next enemy
			return;
		}

		if (Controller)
		{
			const FVector AimPoint = Target->GetActorLocation() - FVector(0.f, 0.f, 60.f);
			const FRotator Desired = UKismetMathLibrary::FindLookAtRotation(FollowCamera->GetComponentLocation(), AimPoint);
			const FRotator Current = Controller->GetControlRotation();
			FRotator Smoothed = FMath::RInterpTo(Current, Desired, DeltaSeconds, 8.f);
			Smoothed.Pitch = FMath::ClampAngle(Smoothed.Pitch, -35.f, 10.f);
			Controller->SetControlRotation(Smoothed);
		}
	}
}

// ---------------------------------------------------------------------------
// Combat
// ---------------------------------------------------------------------------

void ASoraPlayerCharacter::FaceAttackDirection()
{
	FVector Direction = FVector::ZeroVector;
	if (AActor* Target = LockOnTarget.Get())
	{
		Direction = Target->GetActorLocation() - GetActorLocation();
	}
	else
	{
		Direction = GetDesiredMoveDirection();
	}

	Direction.Z = 0.f;
	if (!Direction.IsNearlyZero())
	{
		SetActorRotation(Direction.Rotation());
	}
}

void ASoraPlayerCharacter::AddCameraShake(float Intensity)
{
	CameraTrauma = FMath::Min(1.5f, CameraTrauma + Intensity * 0.35f);
}

bool ASoraPlayerCharacter::Dodge()
{
	if (IsDead() || IsInDialogue())
	{
		return false;
	}
	Combat->RequestDodge(GetDesiredMoveDirection());
	return Combat->IsInvulnerable();
}

bool ASoraPlayerCharacter::LightAttack()
{
	if (IsInDialogue())
	{
		return Interact(); // clicking also advances dialogue
	}
	if (IsDead() || GetCharacterMovement()->IsFalling())
	{
		return false;
	}
	if (Combat->IsBusy() && !Combat->IsAttacking())
	{
		return false; // mid-dodge: the command gets buffered
	}
	if (!Combat->IsBusy())
	{
		FaceAttackDirection();
	}
	Combat->RequestLightAttack(); // while attacking this queues the next combo hit
	return true;
}

bool ASoraPlayerCharacter::HeavyAttack()
{
	if (IsDead() || IsInDialogue() || GetCharacterMovement()->IsFalling() || Combat->IsBusy())
	{
		return false;
	}
	FaceAttackDirection();
	Combat->RequestHeavyAttack();
	return Combat->IsAttacking();
}

void ASoraPlayerCharacter::RunCommand(USoraCommand* Command)
{
	if (!bMenuOpen && !bTitleOpen)
	{
		Commands->Run(Command, this, GetWorld()->GetTimeSeconds());
	}
}

void ASoraPlayerCharacter::ToggleLockOn()
{
	SetLockOnTarget(LockOnTarget.IsValid() ? nullptr : FindBestLockOnTarget());
}

void ASoraPlayerCharacter::SetLockOnTarget(AActor* NewTarget)
{
	LockOnTarget = NewTarget;

	// While locked the hero strafes facing the target instead of turning toward movement.
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = (NewTarget == nullptr);
	Movement->bUseControllerDesiredRotation = (NewTarget != nullptr);
}

AActor* ASoraPlayerCharacter::FindBestLockOnTarget() const
{
	if (!Controller)
	{
		return nullptr;
	}

	const FVector ViewDir = Controller->GetControlRotation().Vector().GetSafeNormal2D();
	const FVector MyLocation = GetActorLocation();

	AActor* Best = nullptr;
	float BestScore = -FLT_MAX;

	for (TActorIterator<ASoraCharacterBase> It(GetWorld()); It; ++It)
	{
		ASoraCharacterBase* Candidate = *It;
		if (Candidate == this || Candidate->IsDead() || Candidate->Team == Team)
		{
			continue;
		}

		const FVector ToCandidate = Candidate->GetActorLocation() - MyLocation;
		const float Distance = ToCandidate.Size();
		if (Distance > LockOnRange)
		{
			continue;
		}

		const float Facing = FVector::DotProduct(ViewDir, ToCandidate.GetSafeNormal2D());
		if (Facing < 0.2f)
		{
			continue; // behind the camera
		}

		// Prefer enemies near the screen centre, then closer ones.
		const float Score = Facing * 2.f - Distance / LockOnRange;
		if (Score > BestScore)
		{
			BestScore = Score;
			Best = Candidate;
		}
	}
	return Best;
}
