#include "Items/SoraItem.h"

FString FSoraItem::StatsText() const
{
	TArray<FString> Parts;
	if (Attack > 0.f)    Parts.Add(FString::Printf(TEXT("Атака +%.0f"), Attack));
	if (Defense > 0.f)   Parts.Add(FString::Printf(TEXT("Защита +%.0f"), Defense));
	if (MaxHealth > 0.f) Parts.Add(FString::Printf(TEXT("Здоровье +%.0f"), MaxHealth));
	if (Heal > 0.f)      Parts.Add(FString::Printf(TEXT("Лечит %.0f"), Heal));
	return FString::Join(Parts, TEXT("   "));
}

const FSoraItemDatabase& FSoraItemDatabase::Get()
{
	static FSoraItemDatabase Instance;
	return Instance;
}

void FSoraItemDatabase::Add(const FSoraItem& Item)
{
	Prototypes.Add(Item.Id, Item);
	if (Item.Slot != ESoraItemSlot::Consumable)
	{
		EquipmentIds.Add(Item.Id);
	}
}

FSoraItemDatabase::FSoraItemDatabase()
{
	auto Make = [](const TCHAR* Id, const TCHAR* Name, ESoraItemSlot Slot, float Atk, float Def, float Hp, float Heal)
	{
		FSoraItem I;
		I.Id = Id; I.Name = Name; I.Slot = Slot;
		I.Attack = Atk; I.Defense = Def; I.MaxHealth = Hp; I.Heal = Heal;
		return I;
	};

	// Weapons — blades of the sky guardians
	Add(Make(TEXT("katana_kaze"),    TEXT("Катана Кадзэ"),       ESoraItemSlot::Weapon, 10, 0, 0, 0));
	Add(Make(TEXT("odachi_raimei"),  TEXT("Одати Раймэй"),       ESoraItemSlot::Weapon, 16, 0, 0, 0));
	Add(Make(TEXT("tanto_yoru"),     TEXT("Танто Ёру"),          ESoraItemSlot::Weapon, 8, 0, 15, 0));
	// Armour
	Add(Make(TEXT("haori_sora"),     TEXT("Хаори Сора"),         ESoraItemSlot::Armor, 0, 3, 20, 0));
	Add(Make(TEXT("do_tetsu"),       TEXT("Кираса Тэцу"),        ESoraItemSlot::Armor, 0, 6, 10, 0));
	// Charms
	Add(Make(TEXT("omamori_kaze"),   TEXT("Омамори ветра"),      ESoraItemSlot::Charm, 4, 0, 25, 0));
	Add(Make(TEXT("magatama_kage"),  TEXT("Магатама тени"),      ESoraItemSlot::Charm, 8, 1, 0, 0));
	// Consumables
	Add(Make(TEXT("onigiri"),        TEXT("Онигири"),            ESoraItemSlot::Consumable, 0, 0, 0, 35));
	Add(Make(TEXT("elixir_tenku"),   TEXT("Эликсир Тэнку"),      ESoraItemSlot::Consumable, 0, 0, 0, 90));
}

FSoraItem FSoraItemDatabase::Clone(FName Id) const
{
	const FSoraItem* Proto = Prototypes.Find(Id);
	return Proto ? *Proto : FSoraItem();
}

FSoraItem FSoraItemDatabase::RollDrop(int32 EnemyLevel, bool bBoss) const
{
	// 45% healing food, otherwise a piece of equipment (bosses always drop gear).
	if (!bBoss && FMath::FRand() < 0.45f)
	{
		return Clone(FMath::FRand() < 0.8f ? FName(TEXT("onigiri")) : FName(TEXT("elixir_tenku")));
	}

	FSoraItem Item = Clone(EquipmentIds[FMath::RandRange(0, EquipmentIds.Num() - 1)]);

	const float Roll = FMath::FRand() + (bBoss ? 0.55f : 0.f);
	Item.Rarity = Roll > 0.97f ? ESoraRarity::Legendary
		: Roll > 0.85f ? ESoraRarity::Epic
		: Roll > 0.55f ? ESoraRarity::Rare
		: ESoraRarity::Common;

	const float RarityMul = 1.f + 0.35f * static_cast<int32>(Item.Rarity);
	const float LevelMul = 1.f + 0.12f * (EnemyLevel - 1);
	Item.Attack = FMath::RoundToFloat(Item.Attack * RarityMul * LevelMul);
	Item.Defense = FMath::RoundToFloat(Item.Defense * RarityMul * LevelMul);
	Item.MaxHealth = FMath::RoundToFloat(Item.MaxHealth * RarityMul * LevelMul);
	return Item;
}

FLinearColor FSoraItemDatabase::RarityColor(ESoraRarity Rarity)
{
	switch (Rarity)
	{
	case ESoraRarity::Rare:      return FLinearColor(0.35f, 0.7f, 1.f, 1.f);
	case ESoraRarity::Epic:      return FLinearColor(0.78f, 0.4f, 1.f, 1.f);
	case ESoraRarity::Legendary: return FLinearColor(1.f, 0.72f, 0.25f, 1.f);
	default:                     return FLinearColor(0.9f, 0.92f, 0.95f, 1.f);
	}
}

FString FSoraItemDatabase::RarityName(ESoraRarity Rarity)
{
	switch (Rarity)
	{
	case ESoraRarity::Rare:      return TEXT("Редкий");
	case ESoraRarity::Epic:      return TEXT("Эпический");
	case ESoraRarity::Legendary: return TEXT("Легендарный");
	default:                     return TEXT("Обычный");
	}
}

FString FSoraItemDatabase::SlotName(ESoraItemSlot Slot)
{
	switch (Slot)
	{
	case ESoraItemSlot::Weapon: return TEXT("Оружие");
	case ESoraItemSlot::Armor:  return TEXT("Броня");
	case ESoraItemSlot::Charm:  return TEXT("Амулет");
	default:                    return TEXT("Расходник");
	}
}
