#include "Core/SoraGameFacade.h"
#include "Core/SoraSaveGame.h"
#include "Core/SoraAutoTest.h"
#include "Characters/SoraPlayerCharacter.h"
#include "Quests/SoraQuestSubsystem.h"
#include "World/SoraEnemyFactory.h"
#include "UI/SoraHUD.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

USoraGameFacade* USoraGameFacade::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<USoraGameFacade>() : nullptr;
}

void USoraGameFacade::NewGame(ASoraPlayerCharacter* Hero)
{
	USoraSaveGame::Delete();
	if (USoraQuestSubsystem* Quests = USoraQuestSubsystem::Get(this))
	{
		Quests->SetStep(0);
	}
	ShowBanner(GetIslandName().ToUpper(), TEXT("Остров Ветров — Сора но Сэкай"), 4.f);
}

bool USoraGameFacade::ContinueGame(ASoraPlayerCharacter* Hero)
{
	const bool bLoaded = USoraSaveGame::LoadInto(Hero);
	ShowBanner(GetIslandName().ToUpper(), bLoaded ? TEXT("С возвращением, страж неба") : TEXT("Сохранение не найдено"), 4.f);
	return bLoaded;
}

void USoraGameFacade::SaveGame(const ASoraPlayerCharacter* Hero)
{
	if (!ASoraAutoTest::IsRequested())
	{
		USoraSaveGame::SaveFrom(Hero);
	}
}

bool USoraGameFacade::HasSave() const
{
	return USoraSaveGame::Exists();
}

FString USoraGameFacade::GetObjectiveText() const
{
	const USoraQuestSubsystem* Quests = USoraQuestSubsystem::Get(this);
	return Quests ? Quests->GetObjectiveText() : FString();
}

FString USoraGameFacade::GetIslandName() const
{
	const USoraQuestSubsystem* Quests = USoraQuestSubsystem::Get(this);
	return ISoraEnemyFactory::ForIsland(Quests ? Quests->IslandIndex : 1).GetIslandName();
}

void USoraGameFacade::ShowBanner(const FString& Title, const FString& Subtitle, float Duration) const
{
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (ASoraHUD* HUD = Cast<ASoraHUD>(PC->GetHUD()))
		{
			HUD->ShowBanner(Title, Subtitle, Duration);
		}
	}
}

void USoraGameFacade::QuitGame() const
{
	UKismetSystemLibrary::QuitGame(this, UGameplayStatics::GetPlayerController(this, 0), EQuitPreference::Quit, false);
}
