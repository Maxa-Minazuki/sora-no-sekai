#pragma once

#include "CoreMinimal.h"

class UWorld;
class ASoraEnemyCharacter;

/**
 * ABSTRACT FACTORY pattern.
 * Every sky island has its own family of enemies (grunt, elite, boss) that must match each other.
 * Gameplay code (quests, the boss summoning adds) asks the current island's factory for "a grunt"
 * and never names a concrete enemy type.
 */
class SORANOSEKAI_API ISoraEnemyFactory
{
public:
	virtual ~ISoraEnemyFactory() = default;

	virtual FString GetIslandName() const = 0;
	virtual ASoraEnemyCharacter* CreateGrunt(UWorld* World, const FVector& Location) const = 0;
	virtual ASoraEnemyCharacter* CreateElite(UWorld* World, const FVector& Location) const = 0;
	virtual ASoraEnemyCharacter* CreateBoss(UWorld* World, const FVector& Location) const = 0;

	/** 1 = Kazemura (wind / shadow Kage), 2 = Raimei (thunder). */
	static const ISoraEnemyFactory& ForIsland(int32 IslandIndex);
};

/** Island 1 — Kazemura: shadow Kage, the Kage samurai and Tsukiyomi no Kage. */
class SORANOSEKAI_API FKazemuraEnemyFactory : public ISoraEnemyFactory
{
public:
	virtual FString GetIslandName() const override { return TEXT("Кадзэмура"); }
	virtual ASoraEnemyCharacter* CreateGrunt(UWorld* World, const FVector& Location) const override;
	virtual ASoraEnemyCharacter* CreateElite(UWorld* World, const FVector& Location) const override;
	virtual ASoraEnemyCharacter* CreateBoss(UWorld* World, const FVector& Location) const override;
};

/** Island 2 — Raimei: fast thunder Kage, the thunder oni and Hayagami. */
class SORANOSEKAI_API FRaimeiEnemyFactory : public ISoraEnemyFactory
{
public:
	virtual FString GetIslandName() const override { return TEXT("Раймэй"); }
	virtual ASoraEnemyCharacter* CreateGrunt(UWorld* World, const FVector& Location) const override;
	virtual ASoraEnemyCharacter* CreateElite(UWorld* World, const FVector& Location) const override;
	virtual ASoraEnemyCharacter* CreateBoss(UWorld* World, const FVector& Location) const override;
};
