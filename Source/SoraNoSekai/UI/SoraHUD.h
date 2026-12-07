#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Items/SoraItem.h"
#include "Engine/Texture2D.h"
#include "SoraHUD.generated.h"

class ASoraCharacterBase;
class USoraAttributeComponent;

/** Floating damage number. */
struct FSoraFloatingText
{
	FVector WorldLocation;
	FString Text;
	FLinearColor Color;
	float Age = 0.f;
	float Scale = 1.f;
};

/**
 * Whole in-game HUD drawn in code (no widget assets):
 * hero frame with slanted HP / stamina / XP bars, enemy health bars,
 * lock-on marker, damage numbers and the level-up banner.
 */
UCLASS()
class SORANOSEKAI_API ASoraHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

	/** Large centred banner (level up, quest complete, area name...). */
	void ShowBanner(const FString& Title, const FString& Subtitle, float Duration = 3.f);

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandlePlayerLevelUp(int32 NewLevel);

	void DrawPlayerFrame(const ASoraCharacterBase* Player);
	void DrawSkillBar(const class ASoraPlayerCharacter* Player);
	void DrawToasts(float DeltaSeconds);
	void DrawQuestTracker();
	void DrawEnding();
	float EndingClock = 0.f;
	void DrawPortrait(const FString& Speaker, bool bHero, float BoxTop);
	UPROPERTY() TMap<FString, TObjectPtr<UTexture2D>> Portraits;
	void DrawHints(const class ASoraPlayerCharacter* Player);
	void DrawPauseMenu(const class ASoraPlayerCharacter* Player);
	float SmoothedFPS = 60.f;
	void DrawObjectiveMarker(const class ASoraPlayerCharacter* Player);
	void DrawDialogue(const class ASoraPlayerCharacter* Player);
	void DrawTalkPrompt(const class ASoraPlayerCharacter* Player);
	void DrawBossBar();
	void DrawMenu(const class ASoraPlayerCharacter* Player);
	void DrawTitle(const class ASoraPlayerCharacter* Player);

	UFUNCTION()
	void HandleItemAdded(const FSoraItem& Item);

	struct FToast { FString Text; FLinearColor Color; float Age = 0.f; };
	TArray<FToast> Toasts;
	void DrawEnemyBars(const ASoraCharacterBase* Player);
	void DrawLockOn(const ASoraCharacterBase* Player);
	void UpdateDamageNumbers(float DeltaSeconds);
	void DrawBanner(float DeltaSeconds);

	/** Parallelogram bar: the anime-RPG look. Fill is 0..1. */
	void DrawSlantedBar(float X, float Y, float W, float H, float Fill, const FLinearColor& FillColor,
		const FLinearColor& BackColor, float Slant);
	void DrawQuad(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FVector2D& D, const FLinearColor& Color);
	void DrawLabel(const FString& Text, float X, float Y, const FLinearColor& Color, float Scale, bool bCentre = false, bool bShadow = true);

	float UIScale() const;

	UPROPERTY()
	TObjectPtr<UFont> HudFont;

	TMap<TWeakObjectPtr<AActor>, float> LastHealth;
	TMap<TWeakObjectPtr<AActor>, float> LastDamagedTime;
	TArray<FSoraFloatingText> FloatingTexts;

	/** Smoothly trailing "damage taken" part of the hero health bar. */
	float DisplayedHealthTrail = -1.f;

	FString BannerTitle;
	FString BannerSubtitle;
	float BannerTime = 0.f;
	float BannerDuration = 0.f;
	float LastDrawTime = 0.f;
	bool bBoundToPlayer = false;
};
