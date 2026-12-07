#pragma once

#include "CoreMinimal.h"
#include "Characters/SoraCharacterBase.h"
#include "InputActionValue.h"
#include "Quests/SoraQuestSubsystem.h"
#include "SoraPlayerCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class USoraSkillComponent;
class USoraInventoryComponent;

/**
 * Kaito Amemiya - the playable hero.
 * Input actions are created in code, so the project works without any input assets.
 */
UCLASS()
class SORANOSEKAI_API ASoraPlayerCharacter : public ASoraCharacterBase
{
	GENERATED_BODY()

public:
	ASoraPlayerCharacter();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	UFUNCTION(BlueprintPure, Category = "Sora")
	AActor* GetLockOnTarget() const { return LockOnTarget.Get(); }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sora|Movement")
	float WalkSpeed = 450.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sora|Movement")
	float SprintSpeed = 720.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sora|Movement")
	float SprintStaminaPerSecond = 14.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sora|Combat")
	float LockOnRange = 1800.f;

	/** Adds trauma to the camera; it shakes and settles over ~0.3 s. */
	void AddCameraShake(float Intensity);

	// Actions (bound to input; public so the auto-test can drive the hero)
	// Hero actions. Each returns true if it actually happened (Command pattern uses this for buffering).
	bool Dodge();
	bool LightAttack();
	bool HeavyAttack();
	void ToggleLockOn();
	bool UseSkill(int32 Slot);
	bool QuickHeal();

	/** Command invoker: keys -> command objects -> hero actions. */
	void RunCommand(class USoraCommand* Command);
	const TArray<FString>& GetCommandHistory() const;

	UFUNCTION(BlueprintPure, Category = "Sora")
	USoraSkillComponent* GetSkills() const { return Skills; }

	UFUNCTION(BlueprintPure, Category = "Sora")
	USoraInventoryComponent* GetInventory() const { return Inventory; }

	// Dialogue with NPCs (E): starts a conversation or advances to the next line.
	bool Interact();
	bool IsInDialogue() const { return Dialogue.IsValidIndex(DialogueIndex); }
	/** Typewriter: how many characters of the current line are visible. */
	int32 GetDialogueRevealed() const { return FMath::FloorToInt(DialogueReveal); }
	const FSoraDialogueLine* GetDialogueLine() const { return IsInDialogue() ? &Dialogue[DialogueIndex] : nullptr; }
	/** Nearest NPC the hero could talk to right now (for the HUD prompt). */
	class ASoraNPC* FindTalkableNPC() const;

	// Title screen shown at launch (New game / Continue / Quit). The game is paused behind it.
	bool IsTitleOpen() const { return bTitleOpen; }
	int32 GetTitleIndex() const { return TitleIndex; }
	bool HasSave() const;
	void OpenTitle();
	void StartPlaying(bool bLoaded);

	// Pause menu (Esc / P): Continue, Graphics quality, FPS counter, Main menu, Quit.
	bool IsPauseOpen() const { return bPauseOpen; }
	int32 GetPauseIndex() const { return PauseIndex; }
	int32 GetGraphicsQuality() const;
	bool IsFPSShown() const { return bShowFPS; }
	void TogglePause();

	/** Ending screen after the island is saved (E continues free roaming). */
	bool IsEndingOpen() const { return bEndingOpen; }
	float GetEndingTime() const { return EndingTime; }
	void ContinueFromEnding();

	/** Seconds since the player pressed "New game"/"Continue" (drives the beginner hints). */
	float GetPlayTime() const { return bTitleOpen ? 0.f : PlayTime; }

	// Character menu (inventory + skills). Opening it pauses the game.
	bool IsMenuOpen() const { return bMenuOpen; }
	int32 GetMenuIndex() const { return MenuIndex; }
	void ToggleMenu();

protected:
	virtual void HandleDeath(AActor* Killer) override;
	virtual bool ShouldRagdollOnDeath() const override { return false; }
	void Respawn();

	FVector RespawnLocation = FVector::ZeroVector;
	FRotator RespawnRotation = FRotator::ZeroRotator;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sora")
	TObjectPtr<USoraSkillComponent> Skills;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sora")
	TObjectPtr<USoraInventoryComponent> Inventory;

	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sora|Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sora|Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sora|Camera")
	TObjectPtr<class UPointLightComponent> CharacterLight;

private:
	void BuildInput();

	void Move(const FInputActionValue& Value);
	void MoveCompleted(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void StartSprint();
	void StopSprint();

	/** Turns the hero toward the lock-on target or the current input direction before swinging. */
	void FaceAttackDirection();
	FVector GetDesiredMoveDirection() const;
	AActor* FindBestLockOnTarget() const;
	void SetLockOnTarget(AActor* NewTarget);

	UPROPERTY() TObjectPtr<UInputMappingContext> MappingContext;
	UPROPERTY() TObjectPtr<UInputAction> MoveAction;
	UPROPERTY() TObjectPtr<UInputAction> LookAction;
	UPROPERTY() TObjectPtr<UInputAction> JumpAction;
	UPROPERTY() TObjectPtr<UInputAction> SprintAction;
	UPROPERTY() TObjectPtr<UInputAction> DodgeAction;
	UPROPERTY() TObjectPtr<UInputAction> LightAttackAction;
	UPROPERTY() TObjectPtr<UInputAction> HeavyAttackAction;
	UPROPERTY() TObjectPtr<UInputAction> LockOnAction;
	UPROPERTY() TArray<TObjectPtr<UInputAction>> SkillActions;

	UPROPERTY() TObjectPtr<UInputAction> InteractAction;
	TArray<FSoraDialogueLine> Dialogue;
	int32 DialogueIndex = INDEX_NONE;

	UPROPERTY() TObjectPtr<UInputAction> QuickHealAction;
	UPROPERTY() TObjectPtr<UInputAction> MenuAction;
	UPROPERTY() TObjectPtr<UInputAction> MenuUpAction;
	UPROPERTY() TObjectPtr<UInputAction> MenuDownAction;
	UPROPERTY() TObjectPtr<UInputAction> MenuConfirmAction;

	void MenuUp();
	void MenuDown();
	void MenuConfirm();

	bool bMenuOpen = false;
	int32 MenuIndex = 0;
	bool bTitleOpen = false;
	bool bPauseOpen = false;
	int32 PauseIndex = 0;
	bool bShowFPS = false;
	float PlayTime = 0.f;
	float StepDistance = 0.f;
	float DialogueReveal = 0.f;
	bool bEndingOpen = false;
	bool bEndingSeen = false;
	float EndingTimer = 0.f;
	float EndingTime = 0.f;
	TWeakObjectPtr<AActor> DialoguePartner;
	float DefaultArmLength = 420.f;
	void UpdateDialogueCamera(float DeltaSeconds);
	bool bLeftStep = false;
	void ConfirmPause();
	void ChangePauseValue(int32 Direction);
	void SetGraphicsQuality(int32 Level);
	void PauseLeft();
	void PauseRight();
	UPROPERTY() TObjectPtr<UInputAction> PauseAction;
	UPROPERTY() TObjectPtr<UInputAction> MenuLeftAction;
	UPROPERTY() TObjectPtr<UInputAction> MenuRightAction;
	bool bTitleShown = false;
	int32 TitleIndex = 0;

	void ConfirmTitle();
	void SaveProgress();

	UFUNCTION()
	void HandleLevelUpSave(int32 NewLevel) { SaveProgress(); }

	// Input handlers: each just runs a command object.
	UPROPERTY() TObjectPtr<class USoraCommandInvoker> Commands;
	UPROPERTY() TObjectPtr<class USoraCommand> CmdLight;
	UPROPERTY() TObjectPtr<class USoraCommand> CmdHeavy;
	UPROPERTY() TObjectPtr<class USoraCommand> CmdDodge;
	UPROPERTY() TObjectPtr<class USoraCommand> CmdInteract;
	UPROPERTY() TObjectPtr<class USoraCommand> CmdHeal;
	UPROPERTY() TArray<TObjectPtr<class USoraCommand>> CmdSkills;
	void CreateCommands();

	void OnLightPressed()    { RunCommand(CmdLight); }
	void OnHeavyPressed()    { RunCommand(CmdHeavy); }
	void OnDodgePressed()    { RunCommand(CmdDodge); }
	void OnInteractPressed() { RunCommand(CmdInteract); }
	void OnHealPressed()     { RunCommand(CmdHeal); }
	void OnSkillPressed(int32 Slot);
	void Skill1() { OnSkillPressed(0); }
	void Skill2() { OnSkillPressed(1); }
	void Skill3() { OnSkillPressed(2); }
	void Skill4() { OnSkillPressed(3); }

	TWeakObjectPtr<AActor> LockOnTarget;
	float CameraTrauma = 0.f;
	FVector2D LastMoveInput = FVector2D::ZeroVector;
	bool bWantsSprint = false;
};
