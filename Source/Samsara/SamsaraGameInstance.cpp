#include "SamsaraGameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/StreamableManager.h"

#define LOCTEXT_NAMESPACE "SamsaraDeck"

namespace
{
	const TCHAR* DeckSaveSlot = TEXT("Decks");
	const TCHAR* ShopSaveSlot = TEXT("Shop");
}

void USamsaraGameInstance::Init()
{
	Super::Init();
	LoadDecks();
	LoadShop();
}

void USamsaraGameInstance::LoadShop()
{
	if (const USamsaraShopSaveGame* Save = Cast<USamsaraShopSaveGame>(UGameplayStatics::LoadGameFromSlot(ShopSaveSlot, 0)))
	{
		Gold = Save->Gold;
		OwnedUntil = Save->OwnedUntil;
	}
	else
	{
		// 처음 실행: 시작 골드 (임시)
		const USamsaraDeckConfig* Config = GetDeckConfig();
		Gold = Config ? Config->StartingGold : 0;
	}

	// (임시) 테스트용: 모든 캐릭터와 무기를 영구로 살 수 있도록 골드가 이보다 적으면 채워 준다
	constexpr int32 TestGold = 1000000;
	Gold = FMath::Max(Gold, TestGold);
}

void USamsaraGameInstance::SaveShop()
{
	USamsaraShopSaveGame* Save = Cast<USamsaraShopSaveGame>(UGameplayStatics::CreateSaveGameObject(USamsaraShopSaveGame::StaticClass()));
	Save->Gold = Gold;
	Save->OwnedUntil = OwnedUntil;
	UGameplayStatics::SaveGameToSlot(Save, ShopSaveSlot, 0);
}

FName USamsaraGameInstance::MakeShopKey(ESamsaraShopCategory Category, FName Id)
{
	const FString CategoryName = StaticEnum<ESamsaraShopCategory>()->GetNameStringByValue(static_cast<int64>(Category));
	return FName(*FString::Printf(TEXT("%s.%s"), *CategoryName, *Id.ToString()));
}

FTimespan USamsaraGameInstance::GetRentalDuration(ESamsaraRentalPeriod Period)
{
	switch (Period)
	{
	case ESamsaraRentalPeriod::Day:   return FTimespan::FromDays(1);
	case ESamsaraRentalPeriod::Week:  return FTimespan::FromDays(7);
	case ESamsaraRentalPeriod::Month: return FTimespan::FromDays(28); // 4주
	default:                          return FTimespan::Zero();
	}
}

bool USamsaraGameInstance::GetOwnedUntil(ESamsaraShopCategory Category, FName Id, FDateTime& OutUntil) const
{
	const FDateTime* Until = OwnedUntil.Find(MakeShopKey(Category, Id));
	if (Until && *Until > FDateTime::UtcNow())
	{
		OutUntil = *Until;
		return true;
	}
	return false;
}

bool USamsaraGameInstance::Buy(ESamsaraShopCategory Category, FName Id, ESamsaraRentalPeriod Period, FText& OutError)
{
	const USamsaraDeckConfig* Config = GetDeckConfig();
	const int32 Price = Config ? Config->GetPrice(Category, Period) : -1;
	if (Price < 0)
	{
		OutError = LOCTEXT("ShopNotSold", "이 기간으로는 팔지 않습니다.");
		return false;
	}

	FDateTime Until;
	const bool bOwned = GetOwnedUntil(Category, Id, Until);
	if (bOwned && Until == FDateTime::MaxValue())
	{
		OutError = LOCTEXT("ShopAlreadyPermanent", "이미 영구 보유 중입니다.");
		return false;
	}
	if (Gold < Price)
	{
		OutError = LOCTEXT("ShopNoGold", "골드가 부족합니다.");
		return false;
	}

	Gold -= Price;
	FDateTime& Stored = OwnedUntil.FindOrAdd(MakeShopKey(Category, Id));
	if (Period == ESamsaraRentalPeriod::Permanent)
	{
		Stored = FDateTime::MaxValue();
	}
	else
	{
		// 보유 중이면 남은 기간 뒤에 이어 붙인다
		Stored = (bOwned ? Until : FDateTime::UtcNow()) + GetRentalDuration(Period);
	}
	SaveShop();
	return true;
}

void USamsaraGameInstance::OpenLobby()
{
	// 로비 맵의 World Settings 에 SamsaraLobbyGameMode 가 지정되어 있다.
	UGameplayStatics::OpenLevel(this, FName(*LobbyMap));
}

bool USamsaraGameInstance::OpenBattle()
{
	const FSamsaraDeck* Deck = GetSelectedDeck();
	if (!Deck || !Deck->Slots.ContainsByPredicate([](const FSamsaraDeckSlot& DeckSlot) { return !DeckSlot.IsEmpty(); }))
	{
		return false;
	}
	// 전투 맵의 World Settings 에 SamsaraBattleGameMode 가 지정되어 있다.
	UGameplayStatics::OpenLevel(this, FName(*BattleMap));
	return true;
}

USamsaraDeckConfig* USamsaraGameInstance::GetDeckConfig() const
{
	if (!CachedConfig)
	{
		CachedConfig = DeckConfigAsset.LoadSynchronous();
		// 캐릭터 스탯과 속성은 스탯 표(DT_Characters)에서 채운다
		if (CachedConfig && CachedConfig->CharacterStats)
		{
			for (FSamsaraCharacterDef& Character : CachedConfig->Characters)
			{
				if (const FSamsaraCharacterStatRow* Row = CachedConfig->CharacterStats->FindRow<FSamsaraCharacterStatRow>(Character.Id, TEXT("CharacterStats"), false))
				{
					Character.Health = Row->Health;
					Character.Attack = Row->Attack;
					Character.Defense = Row->Defense;
					Character.Speed = Row->Speed;
					Character.Element = Row->Element;
					Character.EvadeChance = Row->EvadeChance;
					Character.GuardChance = Row->GuardChance;
					Character.CounterChance = Row->CounterChance;
					Character.CriticalChance = Row->CriticalChance;
					Character.WeaknessChance = Row->WeaknessChance;
					Character.SupportChance = Row->SupportChance;
				}
			}
		}
	}
	return CachedConfig;
}

FSamsaraDeck USamsaraGameInstance::MakeEmptyDeck(int32 Number) const
{
	FSamsaraDeck Deck;
	Deck.Name = FText::Format(LOCTEXT("DeckName", "덱 {0}"), Number);
	Deck.Slots.SetNum(MaxDeckSize);
	return Deck;
}

void USamsaraGameInstance::LoadDecks()
{
	if (const USamsaraDeckSaveGame* Save = Cast<USamsaraDeckSaveGame>(UGameplayStatics::LoadGameFromSlot(DeckSaveSlot, 0)))
	{
		Decks = Save->Decks;
		SelectedDeckIndex = Save->SelectedDeckIndex;
	}

	const USamsaraDeckConfig* Config = GetDeckConfig();
	for (FSamsaraDeck& Deck : Decks)
	{
		Deck.Slots.SetNum(MaxDeckSize);

		// 저장 뒤 설정이 바뀌어 없어졌거나 장착할 수 없게 된 무기, 가진 개수를 넘는 무기는 벗긴다
		TMap<FName, int32> Used;
		for (FSamsaraDeckSlot& Slot : Deck.Slots)
		{
			const FSamsaraCharacterDef* Character = Config ? Config->FindCharacter(Slot.CharacterId) : nullptr;
			const FSamsaraWeaponDef* Weapon = Config ? Config->FindWeapon(Slot.WeaponId) : nullptr;
			if (Config && !Slot.WeaponId.IsNone() && (!Character || !Weapon || !USamsaraDeckConfig::CanEquip(*Character, *Weapon)
				|| Used.FindRef(Slot.WeaponId) >= Weapon->Count))
			{
				Slot.WeaponId = NAME_None;
			}
			if (!Slot.WeaponId.IsNone())
			{
				++Used.FindOrAdd(Slot.WeaponId);
			}
		}
	}

	if (Decks.IsEmpty())
	{
		// 처음 실행: 빈 덱 1개
		Decks.Add(MakeEmptyDeck(1));
	}
	SelectedDeckIndex = FMath::Clamp(SelectedDeckIndex, 0, Decks.Num() - 1);
}

void USamsaraGameInstance::SaveDecks()
{
	USamsaraDeckSaveGame* Save = Cast<USamsaraDeckSaveGame>(UGameplayStatics::CreateSaveGameObject(USamsaraDeckSaveGame::StaticClass()));
	Save->Decks = Decks;
	Save->SelectedDeckIndex = SelectedDeckIndex;
	UGameplayStatics::SaveGameToSlot(Save, DeckSaveSlot, 0);
}

void USamsaraGameInstance::NotifyChanged()
{
	SaveDecks();
	OnDecksChanged.Broadcast();
}

const FSamsaraDeck* USamsaraGameInstance::GetSelectedDeck() const
{
	return Decks.IsValidIndex(SelectedDeckIndex) ? &Decks[SelectedDeckIndex] : nullptr;
}

FSamsaraDeckSlot* USamsaraGameInstance::GetSlot(int32 DeckIndex, int32 SlotIndex)
{
	if (Decks.IsValidIndex(DeckIndex) && Decks[DeckIndex].Slots.IsValidIndex(SlotIndex))
	{
		return &Decks[DeckIndex].Slots[SlotIndex];
	}
	return nullptr;
}

void USamsaraGameInstance::SelectDeck(int32 Index)
{
	if (Decks.IsValidIndex(Index) && Index != SelectedDeckIndex)
	{
		SelectedDeckIndex = Index;
		NotifyChanged();
	}
}

int32 USamsaraGameInstance::AddDeck()
{
	const int32 Index = Decks.Add(MakeEmptyDeck(Decks.Num() + 1));
	SelectedDeckIndex = Index;
	NotifyChanged();
	return Index;
}

void USamsaraGameInstance::SetSlotCharacter(int32 DeckIndex, int32 SlotIndex, FName CharacterId)
{
	FSamsaraDeckSlot* Slot = GetSlot(DeckIndex, SlotIndex);
	// 보유한 캐릭터만 넣을 수 있다
	if (!Slot || !IsOwned(ESamsaraShopCategory::Character, CharacterId))
	{
		return;
	}

	const USamsaraDeckConfig* Config = GetDeckConfig();
	if (Config && !Config->bAllowDuplicateCharacters)
	{
		for (int32 Other = 0; Other < Decks[DeckIndex].Slots.Num(); ++Other)
		{
			FSamsaraDeckSlot& OtherSlot = Decks[DeckIndex].Slots[Other];
			if (Other != SlotIndex && OtherSlot.CharacterId == CharacterId)
			{
				OtherSlot = FSamsaraDeckSlot();
			}
		}
	}

	Slot->CharacterId = CharacterId;

	// 새 캐릭터가 장착할 수 없는 무기는 벗긴다
	if (Config)
	{
		const FSamsaraCharacterDef* Character = Config->FindCharacter(CharacterId);
		const FSamsaraWeaponDef* Weapon = Config->FindWeapon(Slot->WeaponId);
		if (Weapon && (!Character || !USamsaraDeckConfig::CanEquip(*Character, *Weapon)))
		{
			Slot->WeaponId = NAME_None;
		}
	}
	NotifyChanged();
}

void USamsaraGameInstance::SetSlotWeapon(int32 DeckIndex, int32 SlotIndex, FName WeaponId)
{
	FSamsaraDeckSlot* Slot = GetSlot(DeckIndex, SlotIndex);
	const USamsaraDeckConfig* Config = GetDeckConfig();
	const FSamsaraCharacterDef* Character = (Config && Slot) ? Config->FindCharacter(Slot->CharacterId) : nullptr;
	const FSamsaraWeaponDef* Weapon = Config ? Config->FindWeapon(WeaponId) : nullptr;
	// 무기 개수 제한: 한 덱 안에서 장착 개수가 가진 개수를 넘을 수 없다 (덱마다 따로 센다)
	const FSamsaraDeck* Deck = Decks.IsValidIndex(DeckIndex) ? &Decks[DeckIndex] : nullptr;
	const bool bHasSpare = Deck && Weapon && USamsaraDeckConfig::CountEquipped(*Deck, WeaponId, SlotIndex) < Weapon->Count;
	if (Slot && Character && Weapon && bHasSpare && USamsaraDeckConfig::CanEquip(*Character, *Weapon) && IsOwned(ESamsaraShopCategory::Weapon, WeaponId))
	{
		Slot->WeaponId = WeaponId;
		NotifyChanged();
	}
}

void USamsaraGameInstance::ClearSlot(int32 DeckIndex, int32 SlotIndex)
{
	if (FSamsaraDeckSlot* Slot = GetSlot(DeckIndex, SlotIndex))
	{
		*Slot = FSamsaraDeckSlot();
		NotifyChanged();
	}
}

void USamsaraGameInstance::ClearSlotWeapon(int32 DeckIndex, int32 SlotIndex)
{
	FSamsaraDeckSlot* Slot = GetSlot(DeckIndex, SlotIndex);
	if (Slot && !Slot->WeaponId.IsNone())
	{
		Slot->WeaponId = NAME_None;
		NotifyChanged();
	}
}

#undef LOCTEXT_NAMESPACE
