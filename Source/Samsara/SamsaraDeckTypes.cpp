#include "SamsaraDeckTypes.h"

const FSamsaraCharacterDef* USamsaraDeckConfig::FindCharacter(FName Id) const
{
	return Characters.FindByPredicate([Id](const FSamsaraCharacterDef& Def) { return Def.Id == Id; });
}

const FSamsaraWeaponDef* USamsaraDeckConfig::FindWeapon(FName Id) const
{
	return Weapons.FindByPredicate([Id](const FSamsaraWeaponDef& Def) { return Def.Id == Id; });
}

ESamsaraSynergyTier USamsaraDeckConfig::GetTier(int32 Count) const
{
	if (Count >= GoldCount)   return ESamsaraSynergyTier::Gold;
	if (Count >= SilverCount) return ESamsaraSynergyTier::Silver;
	if (Count >= BronzeCount) return ESamsaraSynergyTier::Bronze;
	return ESamsaraSynergyTier::None;
}

bool USamsaraDeckConfig::CanEquip(const FSamsaraCharacterDef& Character, const FSamsaraWeaponDef& Weapon)
{
	return Character.WeaponType == Weapon.Type;
}

FText USamsaraDeckConfig::GetWeaponTypeName(ESamsaraWeaponType Type)
{
	return StaticEnum<ESamsaraWeaponType>()->GetDisplayNameTextByValue(static_cast<int64>(Type));
}

int32 USamsaraDeckConfig::GetPrice(ESamsaraShopCategory Category, ESamsaraRentalPeriod Period) const
{
	const int32 PeriodIndex = static_cast<int32>(Period);
	switch (Category)
	{
	case ESamsaraShopCategory::Character:
		return CharacterPrices.IsValidIndex(PeriodIndex) ? CharacterPrices[PeriodIndex] : -1;
	case ESamsaraShopCategory::Weapon:
		return WeaponPrices.IsValidIndex(PeriodIndex) ? WeaponPrices[PeriodIndex] : -1;
	case ESamsaraShopCategory::Skin:
		return Period == ESamsaraRentalPeriod::Permanent ? SkinPrice : -1;
	case ESamsaraShopCategory::Accessory:
		return Period == ESamsaraRentalPeriod::Permanent ? AccessoryPrice : -1;
	default:
		return -1;
	}
}

int32 USamsaraDeckConfig::CountEquipped(const FSamsaraDeck& Deck, FName WeaponId, int32 ExceptSlot)
{
	int32 Used = 0;
	for (int32 Index = 0; Index < Deck.Slots.Num(); ++Index)
	{
		if (Index != ExceptSlot && !WeaponId.IsNone() && Deck.Slots[Index].WeaponId == WeaponId)
		{
			++Used;
		}
	}
	return Used;
}
