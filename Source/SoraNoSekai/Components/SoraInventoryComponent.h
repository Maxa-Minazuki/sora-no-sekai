#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Items/SoraItem.h"
#include "SoraInventoryComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSoraOnItemAdded, const FSoraItem&, Item);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSoraOnInventoryChanged);

/** Bag + three equipment slots. Equipped stats are pushed into the attribute component. */
UCLASS(ClassGroup = (Sora), meta = (BlueprintSpawnableComponent))
class SORANOSEKAI_API USoraInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	static constexpr int32 MaxItems = 24;

	UFUNCTION(BlueprintCallable, Category = "Sora|Inventory")
	bool AddItem(const FSoraItem& Item);

	/** Equips gear or uses a consumable at the given bag index. */
	UFUNCTION(BlueprintCallable, Category = "Sora|Inventory")
	bool UseOrEquip(int32 Index);

	/** Eats the first healing item in the bag (quick-use key). */
	UFUNCTION(BlueprintCallable, Category = "Sora|Inventory")
	bool QuickHeal();

	UFUNCTION(BlueprintPure, Category = "Sora|Inventory")
	const TArray<FSoraItem>& GetItems() const { return Items; }

	const FSoraItem& GetEquipped(ESoraItemSlot Slot) const;

	UPROPERTY(BlueprintAssignable, Category = "Sora|Events")
	FSoraOnItemAdded OnItemAdded;

	UPROPERTY(BlueprintAssignable, Category = "Sora|Events")
	FSoraOnInventoryChanged OnInventoryChanged;

	// Save/load
	TArray<FSoraItem> GetAllEquipped() const { return { Equipped[0], Equipped[1], Equipped[2] }; }
	void Restore(const TArray<FSoraItem>& InItems, const TArray<FSoraItem>& InEquipped);

private:
	void ApplyEquipmentStats();

	UPROPERTY()
	TArray<FSoraItem> Items;

	FSoraItem Equipped[3]; // Weapon, Armor, Charm
};
