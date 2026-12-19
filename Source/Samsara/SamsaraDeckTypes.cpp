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
	return Character.AllowedWeaponTypes.Contains(Weapon.Type);
}

FText USamsaraDeckConfig::GetWeaponTypeName(ESamsaraWeaponType Type)
{
	return StaticEnum<ESamsaraWeaponType>()->GetDisplayNameTextByValue(static_cast<int64>(Type));
}
