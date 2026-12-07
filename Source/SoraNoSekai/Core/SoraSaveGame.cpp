#include "Core/SoraSaveGame.h"
#include "Characters/SoraPlayerCharacter.h"
#include "Components/SoraAttributeComponent.h"
#include "Components/SoraInventoryComponent.h"
#include "Components/SoraSkillComponent.h"
#include "Quests/SoraQuestSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "SoraNoSekai.h"

const FString USoraSaveGame::SlotName = TEXT("SoraSlot0");

bool USoraSaveGame::Exists()
{
	return UGameplayStatics::DoesSaveGameExist(SlotName, 0);
}

void USoraSaveGame::Delete()
{
	UGameplayStatics::DeleteGameInSlot(SlotName, 0);
}

bool USoraSaveGame::SaveFrom(const ASoraPlayerCharacter* Player)
{
	if (!Player)
	{
		return false;
	}
	USoraSaveGame* Save = Cast<USoraSaveGame>(UGameplayStatics::CreateSaveGameObject(USoraSaveGame::StaticClass()));
	const USoraAttributeComponent* A = Player->GetAttributes();
	Save->Level = A->Level;
	Save->Experience = A->Experience;
	Save->Strength = A->Strength;
	Save->Agility = A->Agility;
	Save->Spirit = A->Spirit;
	Save->SkillPoints = A->SkillPoints;
	Save->SkillRanks = Player->GetSkills()->GetRanks();
	Save->Items = Player->GetInventory()->GetItems();
	Save->Equipped = Player->GetInventory()->GetAllEquipped();
	if (const USoraQuestSubsystem* Quests = USoraQuestSubsystem::Get(Player))
	{
		Save->QuestStep = Quests->GetStepIndex();
	}
	Save->SavedAt = FDateTime::Now();

	const bool bOk = UGameplayStatics::SaveGameToSlot(Save, SlotName, 0);
	UE_LOG(LogSora, Display, TEXT("SAVE %s (level %d, quest %d)"), bOk ? TEXT("ok") : TEXT("FAILED"), Save->Level, Save->QuestStep);
	return bOk;
}

bool USoraSaveGame::LoadInto(ASoraPlayerCharacter* Player)
{
	if (!Player || !Exists())
	{
		return false;
	}
	const USoraSaveGame* Save = Cast<USoraSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, 0));
	if (!Save)
	{
		return false;
	}

	USoraAttributeComponent* A = Player->GetAttributes();
	A->Level = Save->Level;
	A->Experience = Save->Experience;
	A->Strength = Save->Strength;
	A->Agility = Save->Agility;
	A->Spirit = Save->Spirit;
	A->SkillPoints = Save->SkillPoints;
	Player->GetSkills()->SetRanks(Save->SkillRanks);
	Player->GetInventory()->Restore(Save->Items, Save->Equipped); // also refreshes stats
	A->RestoreFull();

	if (USoraQuestSubsystem* Quests = USoraQuestSubsystem::Get(Player))
	{
		Quests->SetStep(Save->QuestStep);
	}
	return true;
}
