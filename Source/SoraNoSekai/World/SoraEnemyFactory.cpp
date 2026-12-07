#include "World/SoraEnemyFactory.h"
#include "Characters/SoraEnemyCharacter.h"
#include "Characters/SoraBossCharacter.h"
#include "Components/SoraAttributeComponent.h"
#include "Components/SoraCombatComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInterface.h"
#include "Engine/World.h"

namespace
{
	UMaterialInterface* Mat(const TCHAR* Name)
	{
		return LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Sora/Materials/%s.%s"), Name, Name));
	}

	/** Deferred spawn: lets the factory configure the enemy before its BeginPlay runs. */
	template <typename T, typename ConfigureFn>
	T* SpawnConfigured(UWorld* World, const FVector& Location, ConfigureFn&& Configure)
	{
		if (!World) return nullptr;
		const FTransform Xform(FRotator(0.f, -90.f, 0.f), Location);
		T* Enemy = World->SpawnActorDeferred<T>(T::StaticClass(), Xform, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
		if (Enemy)
		{
			Configure(Enemy);
			Enemy->FinishSpawning(Xform);
		}
		return Enemy;
	}

	void MakeElite(ASoraEnemyCharacter* E, const TCHAR* Name, const TCHAR* Material, float Health, float Damage)
	{
		E->DisplayName = Name;
		E->SetActorScale3D(FVector(1.25f));
		E->SetBodyMaterial(Mat(Material));
		E->GetAttributes()->BaseMaxHealth = Health;
		E->GetAttributes()->Level = 3;
		E->Poise = 110.f;
		E->ExperienceReward = 90;
		E->DropChance = 1.f;
		E->GetCombat()->LightCombo[0].Damage = Damage;
		E->GetCombat()->LightCombo[0].Radius = 120.f;
	}
}

const ISoraEnemyFactory& ISoraEnemyFactory::ForIsland(int32 IslandIndex)
{
	static const FKazemuraEnemyFactory Kazemura;
	static const FRaimeiEnemyFactory Raimei;
	return IslandIndex == 2 ? static_cast<const ISoraEnemyFactory&>(Raimei) : Kazemura;
}

// ---------------------------------------------------------------- Kazemura
ASoraEnemyCharacter* FKazemuraEnemyFactory::CreateGrunt(UWorld* World, const FVector& Location) const
{
	return SpawnConfigured<ASoraEnemyCharacter>(World, Location, [](ASoraEnemyCharacter* E)
	{
		E->DisplayName = TEXT("Кагэ");
	});
}

ASoraEnemyCharacter* FKazemuraEnemyFactory::CreateElite(UWorld* World, const FVector& Location) const
{
	return SpawnConfigured<ASoraEnemyCharacter>(World, Location, [](ASoraEnemyCharacter* E)
	{
		MakeElite(E, TEXT("Кагэ-самурай"), TEXT("MI_KageElite"), 200.f, 20.f);
	});
}

ASoraEnemyCharacter* FKazemuraEnemyFactory::CreateBoss(UWorld* World, const FVector& Location) const
{
	return SpawnConfigured<ASoraBossCharacter>(World, Location, [](ASoraBossCharacter* B)
	{
		B->DisplayName = TEXT("Цукиёми-но Кагэ");
	});
}

// ---------------------------------------------------------------- Raimei
ASoraEnemyCharacter* FRaimeiEnemyFactory::CreateGrunt(UWorld* World, const FVector& Location) const
{
	return SpawnConfigured<ASoraEnemyCharacter>(World, Location, [](ASoraEnemyCharacter* E)
	{
		E->DisplayName = TEXT("Райкагэ");
		E->SetBodyMaterial(Mat(TEXT("MI_RaiBody")));
		E->GetCharacterMovement()->MaxWalkSpeed = 470.f; // thunder spirits are fast...
		E->GetAttributes()->BaseMaxHealth = 55.f;        // ...but fragile
		E->AttackCooldown = 1.1f;
	});
}

ASoraEnemyCharacter* FRaimeiEnemyFactory::CreateElite(UWorld* World, const FVector& Location) const
{
	return SpawnConfigured<ASoraEnemyCharacter>(World, Location, [](ASoraEnemyCharacter* E)
	{
		MakeElite(E, TEXT("Громовой óни"), TEXT("MI_RaiElite"), 170.f, 24.f);
		E->GetCharacterMovement()->MaxWalkSpeed = 420.f;
	});
}

ASoraEnemyCharacter* FRaimeiEnemyFactory::CreateBoss(UWorld* World, const FVector& Location) const
{
	return SpawnConfigured<ASoraBossCharacter>(World, Location, [](ASoraBossCharacter* B)
	{
		B->DisplayName = TEXT("Хаягами");
		B->SetBodyMaterial(Mat(TEXT("MI_RaiElite")));
		B->GetCharacterMovement()->MaxWalkSpeed = 520.f;
	});
}
