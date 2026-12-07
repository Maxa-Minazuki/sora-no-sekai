#include "Components/SoraInventoryComponent.h"
#include "Components/SoraAttributeComponent.h"
#include "Components/SoraCombatComponent.h"
#include "Combat/SoraWeapon.h"

bool USoraInventoryComponent::AddItem(const FSoraItem& Item)
{
	if (!Item.IsValid())
	{
		return false;
	}

	if (Item.IsStackable())
	{
		for (FSoraItem& Existing : Items)
		{
			if (Existing.Id == Item.Id)
			{
				Existing.Count += Item.Count;
				OnItemAdded.Broadcast(Item);
				OnInventoryChanged.Broadcast();
				return true;
			}
		}
	}

	if (Items.Num() >= MaxItems)
	{
		return false;
	}
	Items.Add(Item);
	OnItemAdded.Broadcast(Item);
	OnInventoryChanged.Broadcast();
	return true;
}

const FSoraItem& USoraInventoryComponent::GetEquipped(ESoraItemSlot Slot) const
{
	static const FSoraItem Empty;
	const int32 Index = static_cast<int32>(Slot);
	return Index < 3 ? Equipped[Index] : Empty;
}

bool USoraInventoryComponent::UseOrEquip(int32 Index)
{
	if (!Items.IsValidIndex(Index))
	{
		return false;
	}

	FSoraItem Item = Items[Index];
	if (Item.Slot == ESoraItemSlot::Consumable)
	{
		USoraAttributeComponent* A = GetOwner()->FindComponentByClass<USoraAttributeComponent>();
		if (!A || A->GetHealth() >= A->GetMaxHealth())
		{
			return false;
		}
		A->Heal(Item.Heal);
		if (--Items[Index].Count <= 0)
		{
			Items.RemoveAt(Index);
		}
	}
	else
	{
		// Swap with whatever was equipped in that slot.
		const int32 SlotIndex = static_cast<int32>(Item.Slot);
		Items.RemoveAt(Index);
		if (Equipped[SlotIndex].IsValid())
		{
			Items.Insert(Equipped[SlotIndex], FMath::Min(Index, Items.Num()));
		}
		Equipped[SlotIndex] = Item;
		ApplyEquipmentStats();
	}

	OnInventoryChanged.Broadcast();
	return true;
}

bool USoraInventoryComponent::QuickHeal()
{
	for (int32 i = 0; i < Items.Num(); ++i)
	{
		if (Items[i].Slot == ESoraItemSlot::Consumable && Items[i].Heal > 0.f)
		{
			return UseOrEquip(i);
		}
	}
	return false;
}

void USoraInventoryComponent::ApplyEquipmentStats()
{
	USoraAttributeComponent* A = GetOwner()->FindComponentByClass<USoraAttributeComponent>();
	if (!A)
	{
		return;
	}
	A->BonusAttack = 0.f;
	A->BonusDefense = 0.f;
	A->BonusMaxHealth = 0.f;
	for (const FSoraItem& Item : Equipped)
	{
		A->BonusAttack += Item.Attack;
		A->BonusDefense += Item.Defense;
		A->BonusMaxHealth += Item.MaxHealth;
	}
	A->RefreshStats();

	if (USoraCombatComponent* Combat = GetOwner()->FindComponentByClass<USoraCombatComponent>())
	{
		const FSoraItem& Blade = Equipped[static_cast<int32>(ESoraItemSlot::Weapon)];
		Combat->SetWeapon(Blade.IsValid() ? USoraWeapon::CreateForItem(Combat, Blade.Id) : nullptr);
	}
}

void USoraInventoryComponent::Restore(const TArray<FSoraItem>& InItems, const TArray<FSoraItem>& InEquipped)
{
	Items = InItems;
	for (int32 i = 0; i < 3; ++i)
	{
		Equipped[i] = InEquipped.IsValidIndex(i) ? InEquipped[i] : FSoraItem();
	}
	ApplyEquipmentStats();
	OnInventoryChanged.Broadcast();
}
