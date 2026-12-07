#include "UI/SoraHUD.h"
#include "Characters/SoraPlayerCharacter.h"
#include "Characters/SoraEnemyCharacter.h"
#include "Components/SoraAttributeComponent.h"
#include "Components/SoraSkillComponent.h"
#include "Skills/SoraSkill.h"
#include "Components/SoraInventoryComponent.h"
#include "Characters/SoraNPC.h"
#include "Characters/SoraBossCharacter.h"
#include "Quests/SoraQuestSubsystem.h"
#include "Components/SoraCombatComponent.h"
#include "Combat/SoraWeapon.h"
#include "Core/SoraGameFacade.h"
#include "Core/SoraAudio.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "CanvasItem.h"
#include "EngineUtils.h"

namespace SoraColors
{
	const FLinearColor Panel(0.02f, 0.03f, 0.07f, 0.72f);
	const FLinearColor Health(1.f, 0.28f, 0.42f, 1.f);
	const FLinearColor HealthTrail(1.f, 0.92f, 0.85f, 0.9f);
	const FLinearColor Stamina(1.f, 0.78f, 0.28f, 1.f);
	const FLinearColor Experience(0.35f, 0.85f, 1.f, 1.f);
	const FLinearColor EnemyHealth(0.85f, 0.2f, 0.95f, 1.f); // Kage are violet
	const FLinearColor Text(0.95f, 0.97f, 1.f, 1.f);
	const FLinearColor Accent(0.55f, 0.9f, 1.f, 1.f);
}

void ASoraHUD::BeginPlay()
{
	Super::BeginPlay();

	// Runtime Roboto has Cyrillic; render it at 32 px so scale 1.0 = 32 px at 1080p.
	if (UFont* Roboto = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/Roboto.Roboto")))
	{
		HudFont = DuplicateObject<UFont>(Roboto, this);
		HudFont->LegacyFontSize = 32;
	}
}

float ASoraHUD::UIScale() const
{
	return Canvas ? Canvas->ClipY / 1080.f : 1.f;
}

// ---------------------------------------------------------------------------
// Drawing primitives
// ---------------------------------------------------------------------------

void ASoraHUD::DrawQuad(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FVector2D& D, const FLinearColor& Color)
{
	FCanvasTriangleItem Tri1(A, B, C, GWhiteTexture);
	Tri1.SetColor(Color);
	Tri1.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Tri1);

	FCanvasTriangleItem Tri2(A, C, D, GWhiteTexture);
	Tri2.SetColor(Color);
	Tri2.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Tri2);
}

void ASoraHUD::DrawSlantedBar(float X, float Y, float W, float H, float Fill, const FLinearColor& FillColor,
	const FLinearColor& BackColor, float Slant)
{
	Fill = FMath::Clamp(Fill, 0.f, 1.f);

	// Background (slightly bigger = border)
	const float B = 2.f * UIScale();
	DrawQuad(FVector2D(X + Slant - B, Y - B), FVector2D(X + W + Slant + B, Y - B),
		FVector2D(X + W + B, Y + H + B), FVector2D(X - B, Y + H + B), BackColor);

	if (Fill <= 0.f)
	{
		return;
	}

	const float FW = W * Fill;
	DrawQuad(FVector2D(X + Slant, Y), FVector2D(X + FW + Slant, Y),
		FVector2D(X + FW, Y + H), FVector2D(X, Y + H), FillColor);

	// Glossy highlight on the upper third
	FLinearColor Gloss = FLinearColor(1.f, 1.f, 1.f, 0.18f);
	const float GH = H * 0.35f;
	const float GS = Slant * (GH / FMath::Max(H, 1.f));
	DrawQuad(FVector2D(X + Slant, Y), FVector2D(X + FW + Slant, Y),
		FVector2D(X + FW + Slant - GS, Y + GH), FVector2D(X + Slant - GS, Y + GH), Gloss);
}

void ASoraHUD::DrawLabel(const FString& Text, float X, float Y, const FLinearColor& Color, float Scale, bool bCentre, bool bShadow)
{
	UFont* Font = HudFont ? HudFont.Get() : GEngine->GetLargeFont();
	FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(Text), Font, Color);
	Item.Scale = FVector2D(Scale, Scale) * UIScale();
	Item.bCentreX = bCentre;
	Item.BlendMode = SE_BLEND_Translucent;
	if (bShadow)
	{
		Item.EnableShadow(FLinearColor(0.f, 0.f, 0.f, Color.A * 0.8f), FVector2D(2.f, 2.f));
	}
	Canvas->DrawItem(Item);
}

// ---------------------------------------------------------------------------
// Frame
// ---------------------------------------------------------------------------

void ASoraHUD::DrawHUD()
{
	Super::DrawHUD();

	const float Now = GetWorld()->GetTimeSeconds();
	const float Delta = FMath::Clamp(Now - LastDrawTime, 0.f, 0.1f);
	LastDrawTime = Now;

	const ASoraPlayerCharacter* Player = Cast<ASoraPlayerCharacter>(GetOwningPawn());
	if (!Player)
	{
		DrawBanner(Delta);
		return;
	}

	if (!bBoundToPlayer)
	{
		Player->GetAttributes()->OnLevelUp.AddDynamic(this, &ASoraHUD::HandlePlayerLevelUp);
		if (USoraInventoryComponent* Inv = Player->GetInventory())
		{
			Inv->OnItemAdded.AddDynamic(this, &ASoraHUD::HandleItemAdded);
		}
		bBoundToPlayer = true;
	}

	if (Player->IsTitleOpen())
	{
		DrawTitle(Player);
		return;
	}

	if (Player->IsEndingOpen())
	{
		EndingClock += Delta > 0.f ? Delta : 0.016f;
		DrawEnding();
		return;
	}
	EndingClock = 0.f;

	if (Player->IsPauseOpen())
	{
		DrawPauseMenu(Player);
		return;
	}

	if (Player->IsMenuOpen())
	{
		DrawMenu(Player);
		return;
	}

	if (Player->IsFPSShown())
	{
		SmoothedFPS = FMath::Lerp(SmoothedFPS, 1.f / FMath::Max(GetWorld()->GetDeltaSeconds(), 0.001f), 0.05f);
		DrawLabel(FString::Printf(TEXT("FPS %.0f"), SmoothedFPS), 20.f * UIScale(), 14.f * UIScale(),
			SmoothedFPS >= 50.f ? FLinearColor(0.5f, 1.f, 0.6f, 1.f) : FLinearColor(1.f, 0.7f, 0.4f, 1.f), 0.55f);
	}

	DrawEnemyBars(Player);
	DrawLockOn(Player);
	UpdateDamageNumbers(Delta);

	if (Player->IsInDialogue())
	{
		DrawDialogue(Player);
		DrawBanner(Delta);
		return;
	}

	DrawObjectiveMarker(Player);
	DrawTalkPrompt(Player);
	DrawPlayerFrame(Player);
	DrawSkillBar(Player);
	DrawQuestTracker();
	DrawBossBar();
	DrawHints(Player);
	DrawToasts(Delta);
	DrawBanner(Delta);
}

void ASoraHUD::DrawEnding()
{
	const float S = UIScale();
	const float W = Canvas->ClipX, H = Canvas->ClipY;
	const float T = EndingClock;
	auto Fade = [T](float Start) { return FMath::Clamp((T - Start) / 0.8f, 0.f, 1.f); };

	// Dark sky-blue veil that slowly covers the island
	const int32 Bands = 20;
	for (int32 i = 0; i < Bands; ++i)
	{
		const float Y0 = H * i / Bands, Y1 = H * (i + 1) / Bands;
		const float A = (0.55f + 0.35f * i / Bands) * Fade(0.f);
		DrawQuad(FVector2D(0, Y0), FVector2D(W, Y0), FVector2D(W, Y1), FVector2D(0, Y1), FLinearColor(0.01f, 0.03f, 0.08f, A));
	}

	const float CX = W * 0.5f;
	float Y = H * 0.16f;
	DrawLabel(TEXT("空の世界"), CX, Y, FLinearColor(0.55f, 0.9f, 1.f, 0.7f * Fade(0.3f)), 0.9f, true, false);
	Y += 50.f * S;
	DrawLabel(TEXT("ОСТРОВ КАДЗЭМУРА СПАСЁН"), CX, Y, FLinearColor(1.f, 1.f, 1.f, Fade(0.6f)), 1.7f, true);
	Y += 90.f * S;
	const float LineW = 380.f * S * Fade(0.9f);
	DrawQuad(FVector2D(CX - LineW, Y), FVector2D(CX + LineW, Y), FVector2D(CX + LineW, Y + 2.f * S), FVector2D(CX - LineW, Y + 2.f * S),
		FLinearColor(0.55f, 0.9f, 1.f, 0.8f));
	Y += 26.f * S;

	const TCHAR* Epilogue[] = {
		TEXT("Трещина в небе закрылась, и ветер над Кадзэмурой снова стал чистым."),
		TEXT("Старейшина Сайго зажёг фонари у врат храма в честь изгнанного стража."),
		TEXT("Но далеко на востоке, над грозовым островом Раймэй, небо уже трескается снова..."),
	};
	for (int32 i = 0; i < UE_ARRAY_COUNT(Epilogue); ++i)
	{
		DrawLabel(Epilogue[i], CX, Y, FLinearColor(0.85f, 0.92f, 1.f, Fade(1.4f + i * 0.9f)), 0.62f, true);
		Y += 40.f * S;
	}

	Y += 30.f * S;
	DrawLabel(TEXT("ПРОДОЛЖЕНИЕ СЛЕДУЕТ:  ОСТРОВ РАЙМЭЙ"), CX, Y, FLinearColor(1.f, 0.82f, 0.4f, Fade(4.2f)), 0.85f, true);
	Y += 80.f * S;

	const TCHAR* Credits[] = {
		TEXT("Сора но Сэкай: Расколотое небо  —  Unreal Engine 5.8, C++"),
		TEXT("Персонаж и анимации: Mixamo     Природа и реквизит: Quaternius (CC0)"),
		TEXT("Музыка и звуки синтезированы кодом     9 паттернов проектирования"),
	};
	for (int32 i = 0; i < UE_ARRAY_COUNT(Credits); ++i)
	{
		DrawLabel(Credits[i], CX, Y, FLinearColor(0.7f, 0.78f, 0.9f, 0.85f * Fade(5.f + i * 0.4f)), 0.5f, true, false);
		Y += 30.f * S;
	}

	const float Blink = 0.6f + 0.4f * FMath::Sin(T * 4.f);
	DrawLabel(TEXT("[E]  продолжить исследовать остров      Esc / P  —  меню"), CX, H - 80.f * S,
		FLinearColor(0.8f, 0.9f, 1.f, Blink * Fade(6.5f)), 0.55f, true);
}

void ASoraHUD::DrawHints(const ASoraPlayerCharacter* Player)
{
	static const TCHAR* Hints[] = {
		TEXT("WASD — движение     Мышь — камера     Shift — бег"),
		TEXT("Подойди к старейшине (золотой ромб) и нажми  E"),
		TEXT("ЛКМ — удар (комбо)     ПКМ — тяжёлый удар     Alt — уворот"),
		TEXT("Tab — захват цели     1-4 — навыки     Q — лечение"),
		TEXT("I — меню персонажа     Esc / P — пауза"),
	};
	const float Slot = 7.f;
	const float T = Player->GetPlayTime() - 4.5f; // after the island banner
	if (T < 0.f || T >= Slot * UE_ARRAY_COUNT(Hints))
	{
		return;
	}
	const int32 Index = FMath::FloorToInt(T / Slot);
	// Context: the elder hint only while that is the task; no hints at all while fighting.
	const USoraQuestSubsystem* Quests = USoraQuestSubsystem::Get(this);
	if (Index == 1 && Quests && Quests->GetCurrentStep().Objective != ESoraObjective::Talk)
	{
		return;
	}
	for (TActorIterator<ASoraEnemyCharacter> It(GetWorld()); It; ++It)
	{
		if (!It->IsDead() && It->IsEngaged())
		{
			return;
		}
	}
	const float Local = T - Index * Slot;
	const float Alpha = FMath::Clamp(FMath::Min(Local / 0.5f, (Slot - Local) / 0.6f), 0.f, 1.f);

	const float S = UIScale();
	const float CX = Canvas->ClipX * 0.5f;
	const float Y = Canvas->ClipY - 250.f * S;
	const float HalfW = 430.f * S;
	DrawQuad(FVector2D(CX - HalfW + 14.f * S, Y), FVector2D(CX + HalfW + 14.f * S, Y), FVector2D(CX + HalfW, Y + 44.f * S),
		FVector2D(CX - HalfW, Y + 44.f * S), FLinearColor(0.02f, 0.03f, 0.07f, 0.65f * Alpha));
	DrawLabel(Hints[Index], CX, Y + 8.f * S, FLinearColor(0.92f, 0.96f, 1.f, Alpha), 0.6f, true);
}

void ASoraHUD::DrawPauseMenu(const ASoraPlayerCharacter* Player)
{
	const float S = UIScale();
	const float W = Canvas->ClipX, H = Canvas->ClipY;
	DrawQuad(FVector2D(0, 0), FVector2D(W, 0), FVector2D(W, H), FVector2D(0, H), FLinearColor(0.01f, 0.02f, 0.05f, 0.72f));

	const float X = W * 0.5f - 260.f * S;
	float Y = H * 0.26f;
	DrawLabel(TEXT("ПАУЗА"), W * 0.5f, Y, SoraColors::Text, 1.6f, true);
	Y += 110.f * S;

	static const TCHAR* QualityNames[] = { TEXT("Низкая"), TEXT("Средняя"), TEXT("Высокая"), TEXT("Ультра") };
	const FString Options[] = {
		TEXT("Продолжить"),
		FString::Printf(TEXT("Графика:   <  %s  >"), QualityNames[Player->GetGraphicsQuality()]),
		FString::Printf(TEXT("Громкость:   <  %d%%  >"), FMath::RoundToInt(USoraAudioSubsystem::GetMasterVolume() * 100.f)),
		FString::Printf(TEXT("Показывать FPS:   %s"), Player->IsFPSShown() ? TEXT("да") : TEXT("нет")),
		TEXT("Главное меню"),
		TEXT("Выход из игры"),
	};
	for (int32 i = 0; i < UE_ARRAY_COUNT(Options); ++i)
	{
		const bool bSel = Player->GetPauseIndex() == i;
		if (bSel)
		{
			DrawQuad(FVector2D(X - 20.f * S, Y - 4.f * S), FVector2D(X + 540.f * S, Y - 4.f * S),
				FVector2D(X + 525.f * S, Y + 46.f * S), FVector2D(X - 35.f * S, Y + 46.f * S), FLinearColor(0.35f, 0.75f, 1.f, 0.25f));
		}
		DrawLabel(Options[i], X, Y, bSel ? SoraColors::Text : FLinearColor(0.7f, 0.8f, 0.92f, 0.85f), 0.85f);
		Y += 62.f * S;
	}
	DrawLabel(TEXT("W/S — выбор     A/D — изменить     E / Enter — подтвердить     Esc / P — назад"),
		W * 0.5f, H - 80.f * S, FLinearColor(0.75f, 0.85f, 1.f, 0.8f), 0.5f, true);
}

void ASoraHUD::DrawQuestTracker()
{
	const USoraGameFacade* Game = USoraGameFacade::Get(this);
	if (!Game)
	{
		return;
	}
	const float S = UIScale();
	const float X = Canvas->ClipX - 520.f * S;
	const float Y = 46.f * S;
	DrawQuad(FVector2D(X, Y), FVector2D(X + 4.f * S, Y), FVector2D(X + 4.f * S, Y + 62.f * S), FVector2D(X, Y + 62.f * S),
		FLinearColor(1.f, 0.82f, 0.4f, 0.95f));
	DrawLabel(TEXT("ЗАДАНИЕ"), X + 16.f * S, Y, FLinearColor(1.f, 0.82f, 0.4f, 0.95f), 0.45f);
	DrawLabel(Game->GetObjectiveText(), X + 16.f * S, Y + 24.f * S, SoraColors::Text, 0.58f);
}

void ASoraHUD::DrawObjectiveMarker(const ASoraPlayerCharacter* Player)
{
	const USoraQuestSubsystem* Quests = USoraQuestSubsystem::Get(this);
	FVector Target;
	if (!Quests || !Quests->GetObjectiveLocation(Target))
	{
		return;
	}

	const float Dist = FVector::Dist(Target, Player->GetActorLocation()) / 100.f;
	if (Dist < 4.f)
	{
		return; // already there
	}

	const float S = UIScale();
	const float W = Canvas->ClipX, H = Canvas->ClipY;
	const float Margin = 60.f * S;
	FVector Screen = Project(Target);
	FVector2D P(Screen.X, Screen.Y);

	// Behind the camera or off-screen: pin the marker to the screen edge in the right direction.
	const bool bBehind = Screen.Z <= 0.f;
	if (bBehind)
	{
		P = FVector2D(W - P.X, H - P.Y);
	}
	const FVector2D C(W * 0.5f, H * 0.5f);
	FVector2D D = P - C;
	if (bBehind || P.X < Margin || P.X > W - Margin || P.Y < Margin || P.Y > H - Margin)
	{
		if (D.IsNearlyZero()) D = FVector2D(0.f, 1.f);
		const float Scale = FMath::Min((W * 0.5f - Margin) / FMath::Max(FMath::Abs(D.X), 1.f),
			(H * 0.5f - Margin) / FMath::Max(FMath::Abs(D.Y), 1.f));
		P = C + D * Scale;
	}

	const float Pulse = 1.f + 0.08f * FMath::Sin(GetWorld()->GetTimeSeconds() * 4.f);
	const float R = 13.f * S * Pulse;
	const FLinearColor Gold(1.f, 0.82f, 0.35f, 0.95f);
	DrawQuad(FVector2D(P.X, P.Y - R), FVector2D(P.X + R, P.Y), FVector2D(P.X, P.Y + R), FVector2D(P.X - R, P.Y), Gold);
	DrawQuad(FVector2D(P.X, P.Y - R * 0.45f), FVector2D(P.X + R * 0.45f, P.Y), FVector2D(P.X, P.Y + R * 0.45f),
		FVector2D(P.X - R * 0.45f, P.Y), FLinearColor(0.05f, 0.05f, 0.1f, 0.9f));
	DrawLabel(FString::Printf(TEXT("%.0f м"), Dist), P.X, P.Y + 16.f * S, Gold, 0.45f, true);
}

void ASoraHUD::DrawTalkPrompt(const ASoraPlayerCharacter* Player)
{
	const float S = UIScale();
	const USoraQuestSubsystem* Quests = USoraQuestSubsystem::Get(this);
	const bool bHasQuest = Quests && Quests->GetCurrentStep().Objective == ESoraObjective::Talk;

	for (TActorIterator<ASoraNPC> It(GetWorld()); It; ++It)
	{
		const FVector Screen = Project(It->GetActorLocation() + FVector(0.f, 0.f, 140.f));
		if (Screen.Z <= 0.f) continue;

		if (bHasQuest)
		{
			// Bouncing quest marker
			const float Bob = FMath::Sin(GetWorld()->GetTimeSeconds() * 4.f) * 6.f * S;
			DrawLabel(TEXT("!"), Screen.X, Screen.Y - 70.f * S + Bob, FLinearColor(1.f, 0.82f, 0.3f, 1.f), 1.6f, true);
		}
		DrawLabel(It->DisplayName, Screen.X, Screen.Y - 18.f * S, FLinearColor(0.9f, 0.95f, 1.f, 0.9f), 0.45f, true);
	}

	bool bFighting = false;
	for (TActorIterator<ASoraEnemyCharacter> It(GetWorld()); It; ++It) { if (!It->IsDead() && It->IsEngaged()) { bFighting = true; break; } }
	if (!bFighting && Player->FindTalkableNPC())
	{
		DrawLabel(TEXT("[E]  Говорить"), Canvas->ClipX * 0.5f, Canvas->ClipY * 0.62f, SoraColors::Text, 0.65f, true);
	}
}

void ASoraHUD::DrawDialogue(const ASoraPlayerCharacter* Player)
{
	const FSoraDialogueLine* Line = Player->GetDialogueLine();
	if (!Line)
	{
		return;
	}
	const float S = UIScale();
	const float W = Canvas->ClipX, H = Canvas->ClipY;
	const float BoxH = 190.f * S;
	const float Y = H - BoxH - 40.f * S;

	// Cinematic letterbox bars
	DrawQuad(FVector2D(0, 0), FVector2D(W, 0), FVector2D(W, 70.f * S), FVector2D(0, 70.f * S), FLinearColor(0, 0, 0, 0.85f));

	// Manhwa-style slanted text panel
	DrawQuad(FVector2D(140.f * S, Y), FVector2D(W - 110.f * S, Y), FVector2D(W - 140.f * S, Y + BoxH),
		FVector2D(110.f * S, Y + BoxH), FLinearColor(0.02f, 0.03f, 0.07f, 0.88f));
	DrawQuad(FVector2D(140.f * S, Y), FVector2D(W - 110.f * S, Y), FVector2D(W - 110.5f * S, Y + 3.f * S),
		FVector2D(139.5f * S, Y + 3.f * S), SoraColors::Accent);

	// Speaker tag
	const bool bHero = Line->Speaker.StartsWith(TEXT("Кайто"));
	const FLinearColor TagCol = bHero ? FLinearColor(0.35f, 0.6f, 1.f, 1.f) : FLinearColor(1.f, 0.75f, 0.35f, 1.f);
	// Name tag sits next to the portrait (hero portrait is on the left, others on the right)
	const float TagX = bHero ? 480.f * S : 170.f * S;
	DrawQuad(FVector2D(TagX, Y - 26.f * S), FVector2D(TagX + 390.f * S, Y - 26.f * S), FVector2D(TagX + 378.f * S, Y + 14.f * S),
		FVector2D(TagX - 12.f * S, Y + 14.f * S), TagCol);
	DrawLabel(Line->Speaker, TagX + 20.f * S, Y - 22.f * S, FLinearColor(0.02f, 0.03f, 0.07f, 1.f), 0.65f, false, false);

	DrawPortrait(Line->Speaker, bHero, Y);

	// Wrap the FULL text first (so lines don't jump), then reveal it letter by letter.
	TArray<FString> Words;
	Line->Text.ParseIntoArray(Words, TEXT(" "));
	TArray<FString> Lines;
	FString Current;
	for (const FString& Word : Words)
	{
		if (Current.Len() + Word.Len() > 74)
		{
			Lines.Add(Current);
			Current.Reset();
		}
		Current += (Current.IsEmpty() ? TEXT("") : TEXT(" ")) + Word;
	}
	if (!Current.IsEmpty())
	{
		Lines.Add(Current);
	}

	int32 Budget = Player->GetDialogueRevealed();
	const bool bFullyShown = Budget >= Line->Text.Len();
	float TY = Y + 40.f * S;
	for (const FString& L : Lines)
	{
		if (Budget <= 0) break;
		DrawLabel(L.Left(Budget), 190.f * S, TY, SoraColors::Text, 0.72f);
		Budget -= L.Len() + 1;
		TY += 40.f * S;
	}

	if (bFullyShown)
	{
		const float Blink = 0.5f + 0.5f * FMath::Sin(GetWorld()->GetTimeSeconds() * 5.f);
		DrawLabel(TEXT("[E] далее  >>"), W - 330.f * S, Y + BoxH - 44.f * S, FLinearColor(0.75f, 0.9f, 1.f, 0.5f + 0.5f * Blink), 0.5f);
	}
}

void ASoraHUD::DrawPortrait(const FString& Speaker, bool bHero, float BoxTop)
{
	// Which portrait: SourceArt/Portraits/<key>.png imported as /Game/Sora/Portraits/T_<key> (Scripts/import_portraits.py).
	FString Key = TEXT("saigo");
	const TCHAR* Glyph = TEXT("西");
	FLinearColor Col(1.f, 0.75f, 0.35f, 1.f);
	if (bHero) { Key = TEXT("kaito"); Glyph = TEXT("海"); Col = FLinearColor(0.35f, 0.6f, 1.f, 1.f); }
	else if (Speaker.Contains(TEXT("Цукиёми"))) { Key = TEXT("tsukiyomi"); Glyph = TEXT("月"); Col = FLinearColor(0.7f, 0.3f, 1.f, 1.f); }

	TObjectPtr<UTexture2D>* Cached = Portraits.Find(Key);
	if (!Cached)
	{
		const FString Path = FString::Printf(TEXT("/Game/Sora/Portraits/T_%s.T_%s"), *Key, *Key);
		Cached = &Portraits.Add(Key, LoadObject<UTexture2D>(nullptr, *Path, nullptr, LOAD_Quiet | LOAD_NoWarn));
	}

	const float S = UIScale();
	const float Size = 300.f * S;
	const float X = bHero ? 150.f * S : Canvas->ClipX - 150.f * S - Size;
	const float Y = BoxTop - Size + 10.f * S;

	// Slanted frame
	DrawQuad(FVector2D(X + 20.f * S, Y), FVector2D(X + Size + 20.f * S, Y), FVector2D(X + Size, Y + Size), FVector2D(X, Y + Size),
		FLinearColor(0.02f, 0.03f, 0.07f, 0.85f));
	if (UTexture2D* Tex = Cached->Get())
	{
		FCanvasTileItem Tile(FVector2D(X + 12.f * S, Y + 6.f * S), Tex->GetResource(), FVector2D(Size - 6.f * S, Size - 12.f * S), FLinearColor::White);
		Tile.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Tile);
	}
	else
	{
		// Placeholder: the character's kanji on a soft gradient until the real portrait is imported.
		for (int32 i = 0; i < 12; ++i)
		{
			const float Y0 = Y + Size * i / 12.f, Y1 = Y + Size * (i + 1) / 12.f;
			FLinearColor C = Col * (0.15f + 0.25f * (1.f - i / 12.f));
			C.A = 0.9f;
			DrawQuad(FVector2D(X + 20.f * S * (1.f - i / 12.f) + 4.f * S, Y0), FVector2D(X + Size + 20.f * S * (1.f - i / 12.f) - 4.f * S, Y0),
				FVector2D(X + Size + 20.f * S * (1.f - (i + 1) / 12.f) - 4.f * S, Y1), FVector2D(X + 20.f * S * (1.f - (i + 1) / 12.f) + 4.f * S, Y1), C);
		}
		DrawLabel(Glyph, X + Size * 0.5f + 10.f * S, Y + Size * 0.18f, FLinearColor(1.f, 1.f, 1.f, 0.9f), 4.2f, true);
	}
	// Accent line in the speaker colour
	DrawQuad(FVector2D(X + 20.f * S, Y), FVector2D(X + Size + 20.f * S, Y), FVector2D(X + Size + 19.f * S, Y + 4.f * S),
		FVector2D(X + 19.f * S, Y + 4.f * S), Col);
}

void ASoraHUD::DrawBossBar()
{
	for (TActorIterator<ASoraBossCharacter> It(GetWorld()); It; ++It)
	{
		if (It->IsDead()) continue;
		const USoraAttributeComponent* A = It->GetAttributes();
		const float S = UIScale();
		const float W = 900.f * S;
		const float X = Canvas->ClipX * 0.5f - W * 0.5f;
		const float Y = 92.f * S;
		DrawLabel(It->DisplayName, Canvas->ClipX * 0.5f, Y - 40.f * S, FLinearColor(0.9f, 0.8f, 1.f, 1.f), 0.8f, true);
		DrawSlantedBar(X, Y, W, 16.f * S, A->GetHealth() / FMath::Max(1.f, A->GetMaxHealth()),
			It->IsPhaseTwo() ? FLinearColor(1.f, 0.3f, 0.6f, 1.f) : SoraColors::EnemyHealth, SoraColors::Panel, 12.f * S);
		// Phase threshold tick at 50%
		DrawQuad(FVector2D(X + W * 0.5f + 6.f * S, Y - 4.f * S), FVector2D(X + W * 0.5f + 9.f * S, Y - 4.f * S),
			FVector2D(X + W * 0.5f + 3.f * S, Y + 20.f * S), FVector2D(X + W * 0.5f, Y + 20.f * S), FLinearColor(1.f, 1.f, 1.f, 0.7f));
		break;
	}
}

void ASoraHUD::DrawTitle(const ASoraPlayerCharacter* Player)
{
	const float S = UIScale();
	const float W = Canvas->ClipX, H = Canvas->ClipY;
	const float T = GetWorld()->GetRealTimeSeconds();

	// Left-side gradient so the island stays visible on the right
	const int32 Bands = 24;
	for (int32 i = 0; i < Bands; ++i)
	{
		const float X0 = W * 0.62f * i / Bands, X1 = W * 0.62f * (i + 1) / Bands;
		const float A = 0.88f * (1.f - float(i) / Bands);
		DrawQuad(FVector2D(X0, 0), FVector2D(X1, 0), FVector2D(X1, H), FVector2D(X0, H), FLinearColor(0.01f, 0.02f, 0.06f, A));
	}

	const float X = 130.f * S;
	float Y = H * 0.24f;
	DrawLabel(TEXT("空の世界"), X, Y - 70.f * S, FLinearColor(0.55f, 0.9f, 1.f, 0.6f), 0.9f, false, false);
	DrawLabel(TEXT("СОРА НО СЭКАЙ"), X, Y, SoraColors::Text, 2.6f);
	Y += 104.f * S;
	DrawQuad(FVector2D(X, Y), FVector2D(X + 520.f * S, Y), FVector2D(X + 516.f * S, Y + 3.f * S), FVector2D(X - 4.f * S, Y + 3.f * S),
		SoraColors::Accent);
	DrawLabel(TEXT("РАСКОЛОТОЕ НЕБО"), X, Y + 14.f * S, SoraColors::Accent, 0.9f);

	Y = H * 0.56f;
	const bool bHasSave = Player->HasSave();
	const TCHAR* Options[] = { TEXT("Новая игра"), TEXT("Продолжить"), TEXT("Выход") };
	for (int32 i = 0; i < 3; ++i)
	{
		const bool bSel = Player->GetTitleIndex() == i;
		const bool bEnabled = i != 1 || bHasSave;
		if (bSel)
		{
			const float Glow = 0.25f + 0.08f * FMath::Sin(T * 4.f);
			DrawQuad(FVector2D(X - 30.f * S, Y - 4.f * S), FVector2D(X + 420.f * S, Y - 4.f * S),
				FVector2D(X + 400.f * S, Y + 50.f * S), FVector2D(X - 50.f * S, Y + 50.f * S), FLinearColor(0.35f, 0.75f, 1.f, Glow));
			DrawQuad(FVector2D(X - 30.f * S, Y - 4.f * S), FVector2D(X - 24.f * S, Y - 4.f * S),
				FVector2D(X - 44.f * S, Y + 50.f * S), FVector2D(X - 50.f * S, Y + 50.f * S), SoraColors::Accent);
		}
		const FLinearColor Col = !bEnabled ? FLinearColor(0.4f, 0.45f, 0.55f, 0.6f)
			: bSel ? SoraColors::Text : FLinearColor(0.7f, 0.8f, 0.92f, 0.85f);
		DrawLabel(Options[i], X, Y, Col, 1.f);
		Y += 70.f * S;
	}

	DrawLabel(TEXT("W/S — выбор     E / Enter — подтвердить"), X, H - 90.f * S, FLinearColor(0.7f, 0.8f, 0.95f, 0.7f), 0.5f);
	DrawLabel(TEXT("Unreal Engine 5.8  •  C++"), W - 60.f * S, H - 60.f * S, FLinearColor(0.8f, 0.85f, 0.95f, 0.5f), 0.42f, false);
}

void ASoraHUD::HandleItemAdded(const FSoraItem& Item)
{
	USoraAudioSubsystem::Play(this, TEXT("pickup"), FVector::ZeroVector, 0.7f);
	FToast T;
	T.Text = Item.Count > 1 ? FString::Printf(TEXT("+ %s  x%d"), *Item.Name, Item.Count) : FString::Printf(TEXT("+ %s"), *Item.Name);
	if (Item.Slot != ESoraItemSlot::Consumable)
	{
		T.Text += FString::Printf(TEXT("   (%s)"), *FSoraItemDatabase::RarityName(Item.Rarity));
	}
	T.Color = FSoraItemDatabase::RarityColor(Item.Rarity);
	Toasts.Add(T);
	if (Toasts.Num() > 5)
	{
		Toasts.RemoveAt(0);
	}
}

void ASoraHUD::DrawToasts(float DeltaSeconds)
{
	const float S = UIScale();
	const float X = Canvas->ClipX - 420.f * S;
	float Y = Canvas->ClipY * 0.42f;
	for (int32 i = Toasts.Num() - 1; i >= 0; --i)
	{
		FToast& T = Toasts[i];
		T.Age += DeltaSeconds;
		if (T.Age > 4.f)
		{
			Toasts.RemoveAt(i);
			continue;
		}
		const float Alpha = FMath::Clamp(FMath::Min(T.Age / 0.2f, (4.f - T.Age) / 0.6f), 0.f, 1.f);
		const float Slide = (1.f - FMath::Min(1.f, T.Age / 0.2f)) * 60.f * S;
		DrawQuad(FVector2D(X + 10.f * S + Slide, Y), FVector2D(X + 400.f * S + Slide, Y), FVector2D(X + 390.f * S + Slide, Y + 34.f * S),
			FVector2D(X + Slide, Y + 34.f * S), FLinearColor(0.02f, 0.03f, 0.07f, 0.6f * Alpha));
		DrawQuad(FVector2D(X + 10.f * S + Slide, Y), FVector2D(X + 15.f * S + Slide, Y), FVector2D(X + 5.f * S + Slide, Y + 34.f * S),
			FVector2D(X + Slide, Y + 34.f * S), FLinearColor(T.Color.R, T.Color.G, T.Color.B, Alpha));
		FLinearColor C = T.Color;
		C.A = Alpha;
		DrawLabel(T.Text, X + 26.f * S + Slide, Y + 4.f * S, C, 0.55f);
		Y += 42.f * S;
	}
}

void ASoraHUD::DrawMenu(const ASoraPlayerCharacter* Player)
{
	const float S = UIScale();
	const float W = Canvas->ClipX, H = Canvas->ClipY;
	const USoraAttributeComponent* A = Player->GetAttributes();
	const USoraInventoryComponent* Inv = Player->GetInventory();
	const USoraSkillComponent* Sk = Player->GetSkills();

	// Dim the world
	DrawQuad(FVector2D(0, 0), FVector2D(W, 0), FVector2D(W, H), FVector2D(0, H), FLinearColor(0.01f, 0.02f, 0.05f, 0.78f));

	DrawLabel(TEXT("ПЕРСОНАЖ"), 80.f * S, 50.f * S, SoraColors::Accent, 1.3f);
	DrawQuad(FVector2D(80.f * S, 105.f * S), FVector2D(W - 80.f * S, 105.f * S), FVector2D(W - 80.f * S, 107.f * S),
		FVector2D(80.f * S, 107.f * S), FLinearColor(0.55f, 0.9f, 1.f, 0.5f));

	// --- Column 1: stats ---
	float X = 80.f * S, Y = 140.f * S;
	DrawLabel(TEXT("КАЙТО АМЭМИЯ"), X, Y, SoraColors::Text, 0.8f); Y += 44.f * S;
	auto Stat = [&](const FString& Name, const FString& Value)
	{
		DrawLabel(Name, X, Y, FLinearColor(0.65f, 0.75f, 0.9f, 1.f), 0.55f, false, false);
		DrawLabel(Value, X + 300.f * S, Y, SoraColors::Text, 0.55f, false, false);
		Y += 32.f * S;
	};
	Stat(TEXT("Уровень"), FString::FromInt(A->Level));
	Stat(TEXT("Опыт"), FString::Printf(TEXT("%d / %d"), A->Experience, A->GetExperienceToNextLevel()));
	Stat(TEXT("Здоровье"), FString::Printf(TEXT("%.0f / %.0f"), A->GetHealth(), A->GetMaxHealth()));
	Stat(TEXT("Выносливость"), FString::Printf(TEXT("%.0f"), A->GetMaxStamina()));
	Stat(TEXT("Сила / Ловкость / Дух"), FString::Printf(TEXT("%d / %d / %d"), A->Strength, A->Agility, A->Spirit));
	Stat(TEXT("Множитель урона"), FString::Printf(TEXT("x%.2f"), A->GetAttackMultiplier()));
	Stat(TEXT("Защита"), FString::Printf(TEXT("%.0f"), A->BonusDefense));
	const USoraCombatComponent* PlayerCombat = Player->GetCombat();
	Stat(TEXT("Клинок"), PlayerCombat && PlayerCombat->Weapon ? PlayerCombat->Weapon->GetDisplayName() : TEXT("—"));

	// --- Column 2: equipment + bag ---
	X = W * 0.34f; Y = 140.f * S;
	DrawLabel(TEXT("СНАРЯЖЕНИЕ"), X, Y, SoraColors::Accent, 0.7f); Y += 44.f * S;
	for (int32 i = 0; i < 3; ++i)
	{
		const FSoraItem& E = Inv->GetEquipped(static_cast<ESoraItemSlot>(i));
		DrawLabel(FSoraItemDatabase::SlotName(static_cast<ESoraItemSlot>(i)), X, Y, FLinearColor(0.65f, 0.75f, 0.9f, 1.f), 0.5f, false, false);
		DrawLabel(E.IsValid() ? E.Name : TEXT("—"), X + 160.f * S, Y,
			E.IsValid() ? FSoraItemDatabase::RarityColor(E.Rarity) : FLinearColor(0.5f, 0.5f, 0.6f, 1.f), 0.5f, false, false);
		if (E.IsValid())
		{
			DrawLabel(E.StatsText(), X + 160.f * S, Y + 22.f * S, FLinearColor(0.7f, 0.8f, 0.9f, 0.8f), 0.38f, false, false);
		}
		Y += 52.f * S;
	}

	Y += 14.f * S;
	DrawLabel(FString::Printf(TEXT("СУМКА  %d/%d"), Inv->GetItems().Num(), USoraInventoryComponent::MaxItems), X, Y, SoraColors::Accent, 0.7f);
	Y += 44.f * S;
	const TArray<FSoraItem>& Items = Inv->GetItems();
	const int32 Sel = FMath::Clamp(Player->GetMenuIndex(), 0, FMath::Max(0, Items.Num() - 1));
	const int32 First = FMath::Clamp(Sel - 6, 0, FMath::Max(0, Items.Num() - 12));
	for (int32 i = First; i < Items.Num() && i < First + 12; ++i)
	{
		const FSoraItem& It = Items[i];
		const bool bSel = i == Sel;
		if (bSel)
		{
			DrawQuad(FVector2D(X - 12.f * S, Y - 2.f * S), FVector2D(X + 560.f * S, Y - 2.f * S),
				FVector2D(X + 552.f * S, Y + 30.f * S), FVector2D(X - 20.f * S, Y + 30.f * S), FLinearColor(0.35f, 0.7f, 1.f, 0.22f));
		}
		FString Line = It.Name;
		if (It.Count > 1) Line += FString::Printf(TEXT("  x%d"), It.Count);
		DrawLabel(Line, X, Y, FSoraItemDatabase::RarityColor(It.Rarity), 0.5f, false, false);
		DrawLabel(It.StatsText(), X + 290.f * S, Y + 3.f * S, FLinearColor(0.7f, 0.8f, 0.9f, bSel ? 1.f : 0.6f), 0.4f, false, false);
		Y += 34.f * S;
	}
	if (Items.Num() == 0)
	{
		DrawLabel(TEXT("Пусто"), X, Y, FLinearColor(0.5f, 0.5f, 0.6f, 1.f), 0.5f, false, false);
	}

	// --- Column 3: skills ---
	X = W * 0.70f; Y = 140.f * S;
	DrawLabel(TEXT("НАВЫКИ"), X, Y, SoraColors::Accent, 0.7f);
	DrawLabel(FString::Printf(TEXT("Очки: %d"), A->SkillPoints), X + 300.f * S, Y + 6.f * S,
		A->SkillPoints > 0 ? FLinearColor(1.f, 0.85f, 0.4f, 1.f) : FLinearColor(0.6f, 0.65f, 0.75f, 1.f), 0.5f, false, false);
	Y += 44.f * S;
	for (int32 i = 0; i < USoraSkillComponent::NumSlots; ++i)
	{
		const USoraSkill* Skill = Sk->GetSkill(i);
		if (!Skill) continue;
		const bool bUnlocked = Sk->IsUnlocked(i);
		FLinearColor NameCol = bUnlocked ? Skill->Color : FLinearColor(0.45f, 0.45f, 0.55f, 1.f);
		DrawLabel(FString::Printf(TEXT("[%d]  %s"), i + 1, *Skill->DisplayName), X, Y, NameCol, 0.55f, false, false);
		DrawLabel(bUnlocked ? FString::Printf(TEXT("Ранг %d/%d"), Skill->Rank, USoraSkill::MaxRank)
			: FString::Printf(TEXT("с %d ур."), Skill->RequiredLevel), X + 300.f * S, Y + 3.f * S,
			FLinearColor(0.8f, 0.85f, 0.95f, 1.f), 0.42f, false, false);
		DrawLabel(Skill->Description, X, Y + 26.f * S, FLinearColor(0.65f, 0.72f, 0.85f, 0.85f), 0.38f, false, false);
		Y += 70.f * S;
	}

	DrawLabel(TEXT("W/S — выбор     E — надеть / использовать     1-4 — улучшить навык     I — закрыть"),
		W * 0.5f, H - 70.f * S, FLinearColor(0.75f, 0.85f, 1.f, 0.85f), 0.5f, true);
}

void ASoraHUD::DrawSkillBar(const ASoraPlayerCharacter* Player)
{
	const USoraSkillComponent* SkillComp = Player->GetSkills();
	if (!SkillComp)
	{
		return;
	}

	const float S = UIScale();
	const float Tile = 84.f * S, Gap = 14.f * S, Sl = 16.f * S;
	const float TotalW = USoraSkillComponent::NumSlots * Tile + (USoraSkillComponent::NumSlots - 1) * Gap;
	const float X0 = Canvas->ClipX * 0.5f - TotalW * 0.5f;
	const float Y0 = Canvas->ClipY - Tile - 52.f * S;
	const float Now = GetWorld()->GetTimeSeconds();

	// Absorption meter above the tiles
	const float Absorb = SkillComp->GetAbsorbFraction();
	FLinearColor AbsorbCol(0.65f, 0.3f, 1.f, 1.f);
	if (Absorb >= 1.f)
	{
		const float Pulse = 0.5f + 0.5f * FMath::Sin(Now * 8.f);
		AbsorbCol = FMath::Lerp(AbsorbCol, FLinearColor(1.f, 0.85f, 1.f, 1.f), Pulse * 0.6f);
	}
	DrawSlantedBar(X0, Y0 - 22.f * S, TotalW, 8.f * S, Absorb, AbsorbCol, SoraColors::Panel, 6.f * S);
	DrawLabel(Absorb >= 1.f ? TEXT("ПОГЛОЩЕНИЕ ГОТОВО  [3]") : TEXT("ПОГЛОЩЕНИЕ"), X0, Y0 - 46.f * S,
		FLinearColor(0.85f, 0.75f, 1.f, 0.9f), 0.45f);

	const float Buff = Player->GetAttributes()->GetDamageBuffRemaining();
	if (Buff > 0.f)
	{
		DrawLabel(FString::Printf(TEXT("УСИЛЕНИЕ  %.0f с"), Buff), X0 + TotalW, Y0 - 46.f * S,
			FLinearColor(1.f, 0.8f, 1.f, 1.f), 0.45f, false);
	}

	for (int32 i = 0; i < USoraSkillComponent::NumSlots; ++i)
	{
		const USoraSkill* Skill = SkillComp->GetSkill(i);
		if (!Skill)
		{
			continue;
		}

		const float X = X0 + i * (Tile + Gap);
		const bool bUnlocked = SkillComp->IsUnlocked(i);
		const float Cd = SkillComp->GetCooldownRemaining(i);
		const bool bReady = bUnlocked && Cd <= 0.f && (!Skill->bConsumesAbsorb || Absorb >= 1.f);

		// Tile body
		FLinearColor Body = Skill->Color * (bReady ? 0.55f : 0.18f);
		Body.A = 0.85f;
		DrawQuad(FVector2D(X + Sl, Y0), FVector2D(X + Tile + Sl, Y0), FVector2D(X + Tile, Y0 + Tile),
			FVector2D(X, Y0 + Tile), SoraColors::Panel);
		DrawQuad(FVector2D(X + Sl + 3.f * S, Y0 + 3.f * S), FVector2D(X + Tile + Sl - 3.f * S, Y0 + 3.f * S),
			FVector2D(X + Tile - 3.f * S, Y0 + Tile - 3.f * S), FVector2D(X + 3.f * S, Y0 + Tile - 3.f * S), Body);

		// Cooldown curtain, shrinking from the top
		if (bUnlocked && Cd > 0.f)
		{
			const float Frac = FMath::Clamp(Cd / Skill->Cooldown, 0.f, 1.f);
			const float CurtainH = Tile * Frac;
			const float Top = Y0 + Tile - CurtainH;
			const float SlTop = Sl * (CurtainH / Tile);
			DrawQuad(FVector2D(X + SlTop, Top), FVector2D(X + Tile + SlTop, Top), FVector2D(X + Tile, Y0 + Tile),
				FVector2D(X, Y0 + Tile), FLinearColor(0.f, 0.f, 0.f, 0.55f));
			DrawLabel(FString::Printf(TEXT("%.0f"), FMath::CeilToFloat(Cd)), X + Tile * 0.5f + Sl * 0.5f,
				Y0 + Tile * 0.28f, SoraColors::Text, 0.9f, true);
		}

		if (!bUnlocked)
		{
			DrawLabel(FString::Printf(TEXT("УР. %d"), Skill->RequiredLevel), X + Tile * 0.5f + Sl * 0.5f,
				Y0 + Tile * 0.36f, FLinearColor(0.7f, 0.7f, 0.8f, 0.8f), 0.5f, true);
		}
		else if (Cd <= 0.f)
		{
			// Rank pips
			for (int32 r = 0; r < Skill->Rank; ++r)
			{
				const float PX = X + 14.f * S + r * 10.f * S;
				const float PY = Y0 + Tile - 14.f * S;
				DrawQuad(FVector2D(PX + 2.f * S, PY), FVector2D(PX + 8.f * S, PY), FVector2D(PX + 6.f * S, PY + 6.f * S),
					FVector2D(PX, PY + 6.f * S), FLinearColor(1.f, 0.9f, 0.5f, 0.95f));
			}
		}

		DrawLabel(FString::FromInt(i + 1), X + Sl + 8.f * S, Y0 + 4.f * S, SoraColors::Text, 0.5f);
		DrawLabel(Skill->DisplayName, X + Tile * 0.5f + Sl * 0.25f, Y0 + Tile + 6.f * S,
			FLinearColor(0.85f, 0.92f, 1.f, bUnlocked ? 0.95f : 0.5f), 0.42f, true);
	}

	// Unspent skill points reminder
	if (Player->GetAttributes()->SkillPoints > 0)
	{
		DrawLabel(FString::Printf(TEXT("Очки навыков: %d  [K]"), Player->GetAttributes()->SkillPoints),
			X0 + TotalW + 30.f * S, Y0 + Tile * 0.35f, FLinearColor(1.f, 0.85f, 0.4f, 1.f), 0.5f);
	}
}

void ASoraHUD::DrawPlayerFrame(const ASoraCharacterBase* Player)
{
	const USoraAttributeComponent* A = Player->GetAttributes();
	const float S = UIScale();
	const float X = 48.f * S;
	const float Y = Canvas->ClipY - 170.f * S;

	// Level badge: slanted block with the number
	DrawQuad(FVector2D(X + 14.f * S, Y), FVector2D(X + 78.f * S, Y), FVector2D(X + 64.f * S, Y + 62.f * S),
		FVector2D(X, Y + 62.f * S), SoraColors::Panel);
	DrawQuad(FVector2D(X + 14.f * S, Y), FVector2D(X + 78.f * S, Y), FVector2D(X + 77.f * S, Y + 4.f * S),
		FVector2D(X + 13.f * S, Y + 4.f * S), SoraColors::Accent);
	DrawLabel(TEXT("УР."), X + 39.f * S, Y + 6.f * S, SoraColors::Accent, 0.45f, true);
	DrawLabel(FString::FromInt(A->Level), X + 37.f * S, Y + 22.f * S, SoraColors::Text, 1.1f, true);

	const float BX = X + 96.f * S;
	DrawLabel(TEXT("КАЙТО АМЭМИЯ"), BX, Y - 14.f * S, SoraColors::Text, 0.75f);

	// Health with a trailing "recent damage" segment
	const float HealthPct = A->GetMaxHealth() > 0.f ? A->GetHealth() / A->GetMaxHealth() : 0.f;
	if (DisplayedHealthTrail < 0.f || DisplayedHealthTrail < HealthPct)
	{
		DisplayedHealthTrail = HealthPct;
	}
	DisplayedHealthTrail = FMath::FInterpTo(DisplayedHealthTrail, HealthPct, GetWorld()->GetDeltaSeconds(), 2.5f);

	const float HW = 440.f * S, HH = 20.f * S, Sl = 12.f * S;
	const float HY = Y + 26.f * S;
	DrawSlantedBar(BX, HY, HW, HH, DisplayedHealthTrail, SoraColors::HealthTrail, SoraColors::Panel, Sl);
	DrawSlantedBar(BX, HY, HW, HH, HealthPct, SoraColors::Health, FLinearColor::Transparent, Sl);
	DrawLabel(FString::Printf(TEXT("%.0f / %.0f"), A->GetHealth(), A->GetMaxHealth()),
		BX + HW - 70.f * S, HY - 1.f * S, SoraColors::Text, 0.55f, true);

	// Stamina
	const float SY = HY + HH + 9.f * S;
	DrawSlantedBar(BX, SY, 340.f * S, 9.f * S,
		A->GetMaxStamina() > 0.f ? A->GetStamina() / A->GetMaxStamina() : 0.f,
		SoraColors::Stamina, SoraColors::Panel, 6.f * S);

	// Experience
	const float XY = SY + 18.f * S;
	const int32 Need = A->GetExperienceToNextLevel();
	DrawSlantedBar(BX, XY, HW, 5.f * S, Need > 0 ? float(A->Experience) / Need : 0.f,
		SoraColors::Experience, SoraColors::Panel, 3.f * S);
	DrawLabel(FString::Printf(TEXT("ОПЫТ %d / %d"), A->Experience, Need), BX, XY + 8.f * S,
		FLinearColor(0.7f, 0.85f, 1.f, 0.85f), 0.45f);
}

void ASoraHUD::DrawEnemyBars(const ASoraCharacterBase* Player)
{
	const float Now = GetWorld()->GetTimeSeconds();
	const float S = UIScale();
	const ASoraPlayerCharacter* Hero = Cast<ASoraPlayerCharacter>(Player);
	const AActor* Locked = Hero ? Hero->GetLockOnTarget() : nullptr;

	for (TActorIterator<ASoraCharacterBase> It(GetWorld()); It; ++It)
	{
		ASoraCharacterBase* Character = *It;
		const USoraAttributeComponent* A = Character->GetAttributes();
		const float Health = A->GetHealth();

		// Damage numbers come from watching health change.
		float& Last = LastHealth.FindOrAdd(Character, Health);
		if (Health < Last - 0.5f)
		{
			FSoraFloatingText Num;
			Num.WorldLocation = Character->GetActorLocation()
				+ FVector(FMath::FRandRange(-30.f, 30.f), FMath::FRandRange(-30.f, 30.f), 90.f);
			Num.Text = FString::Printf(TEXT("%.0f"), Last - Health);
			const bool bHero = Character == Player;
			Num.Color = bHero ? FLinearColor(1.f, 0.25f, 0.3f) : FLinearColor(1.f, 0.95f, 0.75f);
			Num.Scale = FMath::Clamp((Last - Health) / 25.f, 0.8f, 1.6f);
			FloatingTexts.Add(Num);
			LastDamagedTime.Add(Character, Now);
		}
		Last = Health;

		if (Character == Player || Character->IsDead() || !Character->IsA<ASoraEnemyCharacter>()
			|| Character->IsA<ASoraBossCharacter>())
		{
			continue; // NPCs have no bar; the boss has its own big bar
		}

		const float Distance = FVector::Dist(Character->GetActorLocation(), Player->GetActorLocation());
		const float* Damaged = LastDamagedTime.Find(Character);
		const bool bRecentlyHit = Damaged && Now - *Damaged < 5.f;
		if (Distance > 2200.f || (!bRecentlyHit && Character != Locked && Distance > 900.f))
		{
			continue;
		}

		const FVector Screen = Project(Character->GetActorLocation() + FVector(0.f, 0.f, 125.f));
		if (Screen.Z <= 0.f)
		{
			continue; // behind camera
		}

		const float W = 96.f * S, H = 7.f * S;
		DrawSlantedBar(Screen.X - W * 0.5f, Screen.Y, W, H,
			A->GetMaxHealth() > 0.f ? Health / A->GetMaxHealth() : 0.f,
			SoraColors::EnemyHealth, SoraColors::Panel, 5.f * S);
		const ASoraEnemyCharacter* Enemy = Cast<ASoraEnemyCharacter>(Character);
		DrawLabel(FString::Printf(TEXT("%s  ур.%d"), Enemy ? *Enemy->DisplayName : TEXT("?"), A->Level), Screen.X, Screen.Y - 20.f * S,
			FLinearColor(0.9f, 0.8f, 1.f, 0.9f), 0.45f, true);
	}
}

void ASoraHUD::DrawLockOn(const ASoraCharacterBase* Player)
{
	const ASoraPlayerCharacter* Hero = Cast<ASoraPlayerCharacter>(Player);
	const AActor* Target = Hero ? Hero->GetLockOnTarget() : nullptr;
	if (!Target)
	{
		return;
	}

	const FVector Screen = Project(Target->GetActorLocation() + FVector(0.f, 0.f, 20.f));
	if (Screen.Z <= 0.f)
	{
		return;
	}

	// Four arrow-heads pointing at the target, gently pulsing.
	const float S = UIScale();
	const float Pulse = 1.f + 0.12f * FMath::Sin(GetWorld()->GetTimeSeconds() * 6.f);
	const float R = 26.f * S * Pulse;
	const float T = 9.f * S;
	const FVector2D C(Screen.X, Screen.Y);
	const FLinearColor Col(1.f, 0.9f, 0.4f, 0.95f);

	for (int32 i = 0; i < 4; ++i)
	{
		const float Ang = FMath::DegreesToRadians(45.f + 90.f * i);
		const FVector2D Dir(FMath::Cos(Ang), FMath::Sin(Ang));
		const FVector2D Perp(-Dir.Y, Dir.X);
		const FVector2D Tip = C + Dir * R;
		const FVector2D Base = C + Dir * (R + T * 1.6f);
		FCanvasTriangleItem Tri(Tip, Base + Perp * T, Base - Perp * T, GWhiteTexture);
		Tri.SetColor(Col);
		Tri.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Tri);
	}
}

void ASoraHUD::UpdateDamageNumbers(float DeltaSeconds)
{
	const float Lifetime = 1.1f;
	for (int32 i = FloatingTexts.Num() - 1; i >= 0; --i)
	{
		FSoraFloatingText& Num = FloatingTexts[i];
		Num.Age += DeltaSeconds;
		if (Num.Age >= Lifetime)
		{
			FloatingTexts.RemoveAtSwap(i);
			continue;
		}

		const FVector Screen = Project(Num.WorldLocation);
		if (Screen.Z <= 0.f)
		{
			continue;
		}

		const float T = Num.Age / Lifetime;
		const float Pop = T < 0.12f ? FMath::Lerp(1.6f, 1.f, T / 0.12f) : 1.f; // punchy pop-in
		FLinearColor Col = Num.Color;
		Col.A = 1.f - FMath::Square(T);
		DrawLabel(Num.Text, Screen.X, Screen.Y - T * 70.f * UIScale(), Col, 0.9f * Num.Scale * Pop, true);
	}
}

// ---------------------------------------------------------------------------
// Banner
// ---------------------------------------------------------------------------

void ASoraHUD::ShowBanner(const FString& Title, const FString& Subtitle, float Duration)
{
	BannerTitle = Title;
	BannerSubtitle = Subtitle;
	BannerTime = 0.f;
	BannerDuration = Duration;
}

void ASoraHUD::HandlePlayerLevelUp(int32 NewLevel)
{
	USoraAudioSubsystem::Play(this, TEXT("levelup"));
	ShowBanner(FString::Printf(TEXT("УРОВЕНЬ %d"), NewLevel), TEXT("Сила Кураимэ растёт  •  +1 очко навыков"), 2.8f);
}

void ASoraHUD::DrawBanner(float DeltaSeconds)
{
	if (BannerTime >= BannerDuration || BannerTitle.IsEmpty())
	{
		return;
	}
	BannerTime += DeltaSeconds;

	const float FadeIn = 0.35f, FadeOut = 0.6f;
	float Alpha = 1.f;
	if (BannerTime < FadeIn) Alpha = BannerTime / FadeIn;
	else if (BannerTime > BannerDuration - FadeOut) Alpha = (BannerDuration - BannerTime) / FadeOut;
	Alpha = FMath::Clamp(Alpha, 0.f, 1.f);

	const float S = UIScale();
	const float CX = Canvas->ClipX * 0.5f;
	const float CY = Canvas->ClipY * 0.22f;

	// Thin lines that slide out from the centre
	const float LineW = 320.f * S * FMath::Min(1.f, BannerTime / FadeIn);
	const FLinearColor LineCol(0.55f, 0.9f, 1.f, 0.8f * Alpha);
	DrawQuad(FVector2D(CX - LineW, CY + 62.f * S), FVector2D(CX + LineW, CY + 62.f * S),
		FVector2D(CX + LineW, CY + 64.f * S), FVector2D(CX - LineW, CY + 64.f * S), LineCol);

	FLinearColor TitleCol = SoraColors::Text;
	TitleCol.A = Alpha;
	DrawLabel(BannerTitle, CX, CY, TitleCol, 1.9f, true);

	FLinearColor SubCol(0.75f, 0.9f, 1.f, Alpha);
	DrawLabel(BannerSubtitle, CX, CY + 72.f * S, SubCol, 0.65f, true);
}
