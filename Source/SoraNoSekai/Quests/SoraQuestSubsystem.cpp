#include "Quests/SoraQuestSubsystem.h"
#include "Characters/SoraEnemyCharacter.h"
#include "Characters/SoraBossCharacter.h"
#include "World/SoraRift.h"
#include "UI/SoraHUD.h"
#include "FX/SoraFXActor.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "EngineUtils.h"
#include "SoraNoSekai.h"
#include "World/SoraEnemyFactory.h"
#include "Characters/SoraNPC.h"
#include "Core/SoraAudio.h"
#include "Misc/CommandLine.h"

namespace
{
	FSoraDialogueLine Line(const TCHAR* Speaker, const TCHAR* Text)
	{
		FSoraDialogueLine L;
		L.Speaker = Speaker;
		L.Text = Text;
		return L;
	}
	const TCHAR* Saigo = TEXT("Старейшина Сайго");
	const TCHAR* Kaito = TEXT("Кайто");
}

void USoraQuestSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	FParse::Value(FCommandLine::Get(), TEXT("SoraIsland="), IslandIndex);

	FSoraQuestStep S;

	S.Title = TEXT("Поговорить со старейшиной Сайго");
	S.Objective = ESoraObjective::Talk;
	S.Dialogue = {
		Line(Saigo, TEXT("Кайто Амэмия... Храм изгнал тебя, а небо всё равно привело тебя к нам.")),
		Line(Kaito, TEXT("Я видел свет трещины с соседнего острова. Кагэ уже здесь?")),
		Line(Saigo, TEXT("Они вылезли из Хибики прошлой ночью и заняли старые руины.")),
		Line(Saigo, TEXT("Твой клинок Кураимэ пьёт их тьму. Запретная сила... но сейчас она — наша надежда.")),
		Line(Kaito, TEXT("Тогда я очищу руины. Ждите здесь.")),
	};
	Steps.Add(S);

	S = FSoraQuestStep();
	S.Title = TEXT("Изгнать Кагэ из руин");
	S.Objective = ESoraObjective::Kill;
	S.Required = 5;
	Steps.Add(S);

	S = FSoraQuestStep();
	S.Title = TEXT("Вернуться к старейшине Сайго");
	S.Objective = ESoraObjective::Talk;
	S.Dialogue = {
		Line(Saigo, TEXT("Руины снова тихие... Но посмотри на небо над храмом.")),
		Line(Saigo, TEXT("Трещина растёт. Внутри неё ждёт та, что ведёт Кагэ — Цукиёми-но Кагэ.")),
		Line(Kaito, TEXT("Лунная тень. Если закрыть трещину, остров будет спасён?")),
		Line(Saigo, TEXT("Да. Иди к вратам храма. И... вернись живым, страж.")),
	};
	Steps.Add(S);

	S = FSoraQuestStep();
	S.Title = TEXT("Войти в Трещину неба у врат храма");
	S.Objective = ESoraObjective::Reach;
	Steps.Add(S);

	S = FSoraQuestStep();
	S.Title = TEXT("Победить Цукиёми-но Кагэ");
	S.Objective = ESoraObjective::Boss;
	Steps.Add(S);

	S = FSoraQuestStep();
	S.Title = TEXT("Остров Кадзэмура очищен");
	S.Objective = ESoraObjective::Done;
	Steps.Add(S);
}

USoraQuestSubsystem* USoraQuestSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<USoraQuestSubsystem>() : nullptr;
}

const FSoraQuestStep& USoraQuestSubsystem::GetCurrentStep() const
{
	return Steps[FMath::Clamp(StepIndex, 0, Steps.Num() - 1)];
}

FString USoraQuestSubsystem::GetObjectiveText() const
{
	const FSoraQuestStep& Step = GetCurrentStep();
	if (Step.Objective == ESoraObjective::Kill)
	{
		return FString::Printf(TEXT("%s  (%d/%d)"), *Step.Title, Progress, Step.Required);
	}
	if (Step.Objective == ESoraObjective::Boss && IslandIndex == 2)
	{
		return TEXT("Победить Хаягами");
	}
	return Step.Title;
}

TArray<FSoraDialogueLine> USoraQuestSubsystem::Talk()
{
	const FSoraQuestStep& Step = GetCurrentStep();
	if (Step.Objective == ESoraObjective::Talk)
	{
		// The quest moves on only when the conversation is over (FinishDialogue),
		// so nothing spawns while the hero is still listening.
		bAdvanceAfterDialogue = true;
		return Step.Dialogue;
	}

	// Idle chatter depending on progress
	switch (Step.Objective)
	{
	case ESoraObjective::Kill:  return { Line(Saigo, TEXT("Руины к северу, за каменной тропой. Будь осторожен.")) };
	case ESoraObjective::Reach: return { Line(Saigo, TEXT("Трещина над вратами храма. Небо ждёт тебя.")) };
	case ESoraObjective::Boss:  return { Line(Saigo, TEXT("Держись, Кайто!")) };
	default:                    return { Line(Saigo, TEXT("Ветер снова чистый. Спасибо тебе, страж неба.")) };
	}
}

void USoraQuestSubsystem::NotifyEnemyKilled(ASoraEnemyCharacter* Enemy)
{
	const FSoraQuestStep& Step = GetCurrentStep();
	if (Step.Objective == ESoraObjective::Kill && Enemy && !Enemy->bIsBoss)
	{
		++Progress;
		OnQuestChanged.Broadcast();
		if (Progress >= Step.Required)
		{
			Advance();
		}
	}
	else if (Step.Objective == ESoraObjective::Boss && Enemy && Enemy->bIsBoss)
	{
		Advance();
	}
}

void USoraQuestSubsystem::FinishDialogue()
{
	if (bAdvanceAfterDialogue)
	{
		bAdvanceAfterDialogue = false;
		Advance();
	}
}

bool USoraQuestSubsystem::GetObjectiveLocation(FVector& OutLocation) const
{
	switch (GetCurrentStep().Objective)
	{
	case ESoraObjective::Talk:
		for (TActorIterator<ASoraNPC> It(GetWorld()); It; ++It)
		{
			OutLocation = It->GetActorLocation() + FVector(0.f, 0.f, 120.f);
			return true;
		}
		return false;
	case ESoraObjective::Kill:
	{
		// Nearest living enemy, or the wave's gathering point.
		float Best = FLT_MAX;
		const APawn* Hero = UGameplayStatics::GetPlayerPawn(this, 0);
		for (TActorIterator<ASoraEnemyCharacter> It(GetWorld()); It; ++It)
		{
			if (It->IsDead() || !Hero) continue;
			const float D = FVector::Dist(It->GetActorLocation(), Hero->GetActorLocation());
			if (D < Best) { Best = D; OutLocation = It->GetActorLocation() + FVector(0.f, 0.f, 120.f); }
		}
		if (Best < FLT_MAX) return true;
		OutLocation = WaveCenter;
		return !WaveCenter.IsZero();
	}
	case ESoraObjective::Reach:
	case ESoraObjective::Boss:
		for (TActorIterator<ASoraBossCharacter> It(GetWorld()); It; ++It)
		{
			if (!It->IsDead()) { OutLocation = It->GetActorLocation() + FVector(0.f, 0.f, 200.f); return true; }
		}
		for (TActorIterator<ASoraRift> It(GetWorld()); It; ++It)
		{
			OutLocation = It->GetActorLocation();
			return true;
		}
		return false;
	default:
		return false;
	}
}

void USoraQuestSubsystem::NotifyRiftReached()
{
	if (GetCurrentStep().Objective == ESoraObjective::Reach)
	{
		Advance();
	}
}

void USoraQuestSubsystem::SetStep(int32 NewStep)
{
	StepIndex = FMath::Clamp(NewStep, 0, Steps.Num() - 1);
	Progress = 0;
	OnStepStarted();
	OnQuestChanged.Broadcast();
}

void USoraQuestSubsystem::Advance()
{
	SetStep(StepIndex + 1);
}

void USoraQuestSubsystem::OnStepStarted()
{
	const FSoraQuestStep& Step = GetCurrentStep();
	UE_LOG(LogSora, Display, TEXT("QUEST step %d: %s"), StepIndex, *Step.Title);

	switch (Step.Objective)
	{
	case ESoraObjective::Kill:
		SpawnKageWave();
		ShowBanner(TEXT("НОВОЕ ЗАДАНИЕ"), Step.Title);
		break;
	case ESoraObjective::Reach:
		for (TActorIterator<ASoraRift> It(GetWorld()); It; ++It)
		{
			It->Activate();
		}
		ShowBanner(TEXT("НОВОЕ ЗАДАНИЕ"), Step.Title);
		break;
	case ESoraObjective::Boss:
		SpawnBoss();
		break;
	case ESoraObjective::Done:
		for (TActorIterator<ASoraRift> It(GetWorld()); It; ++It)
		{
			It->Close();
		}
		ShowBanner(TEXT("ОСТРОВ ОЧИЩЕН"), TEXT("Трещина закрыта. Ветер Кадзэмуры снова чист."));
		break;
	default:
		break;
	}
}

void USoraQuestSubsystem::SpawnKageWave()
{
	// The ruins are north of the elder; spawn around the shrine courtyard.
	FVector Center(0.f, 500.f, 250000.f);
	if (TActorIterator<ASoraRift> It(GetWorld()); It)
	{
		// Behind the shrine gate, well away from the elder: the hero walks to the fight.
		Center = It->GetActorLocation();
		Center.Z -= It->HeightAboveGround;
		Center.Y += 750.f;
	}
	WaveCenter = Center + FVector(0.f, 0.f, 150.f);

	// The island's factory decides what a "grunt" and an "elite" look like.
	const ISoraEnemyFactory& Factory = GetEnemyFactory();
	const int32 Count = GetCurrentStep().Required;
	for (int32 i = 0; i < Count; ++i)
	{
		const float Angle = i * 2.f * PI / Count;
		const FVector Loc = Center + FVector(FMath::Cos(Angle) * 550.f, FMath::Sin(Angle) * 550.f, 120.f);
		const bool bElite = i == Count - 1; // the last one leads the wave
		ASoraEnemyCharacter* Enemy = bElite ? Factory.CreateElite(GetWorld(), Loc) : Factory.CreateGrunt(GetWorld(), Loc);
		if (Enemy)
		{
			ASoraFXActor::SpawnBurst(GetWorld(), Loc, 120.f, FLinearColor(0.6f, 0.2f, 1.f, 1.f), 0.6f);
			Enemy->AggroRadius = 1000.f;
		}
	}
}

const ISoraEnemyFactory& USoraQuestSubsystem::GetEnemyFactory() const
{
	return ISoraEnemyFactory::ForIsland(IslandIndex);
}

void USoraQuestSubsystem::SpawnBoss()
{
	FVector Loc(0.f, 500.f, 250120.f);
	if (TActorIterator<ASoraRift> It(GetWorld()); It)
	{
		Loc = It->GetActorLocation();
		Loc.Z -= It->HeightAboveGround - 200.f;
	}
	ASoraEnemyCharacter* Boss = GetEnemyFactory().CreateBoss(GetWorld(), Loc);
	USoraAudioSubsystem::Play(this, TEXT("boss"));
	if (Boss)
	{
		ShowBanner(Boss->DisplayName.ToUpper(), IslandIndex == 2 ? TEXT("Владыка грозового неба") : TEXT("Владычица лунной тени"));
	}
	ASoraFXActor::SpawnRing(GetWorld(), Loc, 900.f, FLinearColor(0.6f, 0.2f, 1.f, 1.f), 1.0f, 0.1f);
}

void USoraQuestSubsystem::ShowBanner(const FString& Title, const FString& Subtitle)
{
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (ASoraHUD* HUD = Cast<ASoraHUD>(PC->GetHUD()))
		{
			HUD->ShowBanner(Title, Subtitle, 3.5f);
		}
	}
}
