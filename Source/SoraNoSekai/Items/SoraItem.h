#pragma once

#include "CoreMinimal.h"
#include "SoraItem.generated.h"

UENUM(BlueprintType)
enum class ESoraItemSlot : uint8
{
	Weapon,
	Armor,
	Charm,
	Consumable
};

UENUM(BlueprintType)
enum class ESoraRarity : uint8
{
	Common,
	Rare,
	Epic,
	Legendary
};

USTRUCT(BlueprintType)
struct FSoraItem
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Id;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) ESoraItemSlot Slot = ESoraItemSlot::Consumable;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) ESoraRarity Rarity = ESoraRarity::Common;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Attack = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Defense = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MaxHealth = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Heal = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Count = 1;

	bool IsValid() const { return !Id.IsNone(); }
	bool IsStackable() const { return Slot == ESoraItemSlot::Consumable; }

	/** Short stat line for the UI, e.g. "Атака +12  Защита +3". */
	FString StatsText() const;
};

/**
 * Prototype pattern: the database holds one template per item type.
 * Drops are made by cloning a template and then rolling rarity / scaling stats on the copy.
 */
class SORANOSEKAI_API FSoraItemDatabase
{
public:
	static const FSoraItemDatabase& Get();

	/** Exact copy of a template (e.g. starting gear, quest rewards). */
	FSoraItem Clone(FName Id) const;

	/** Random loot for an enemy of the given level. */
	FSoraItem RollDrop(int32 EnemyLevel, bool bBoss = false) const;

	static FLinearColor RarityColor(ESoraRarity Rarity);
	static FString RarityName(ESoraRarity Rarity);
	static FString SlotName(ESoraItemSlot Slot);

private:
	FSoraItemDatabase();
	void Add(const FSoraItem& Item);

	TMap<FName, FSoraItem> Prototypes;
	TArray<FName> EquipmentIds;
};
