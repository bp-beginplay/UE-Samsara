// Samsara - 게임 전체에서 유지되는 상태 (덱 목록, 선택한 덱)

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "SamsaraDeckTypes.h"
#include "SamsaraGameInstance.generated.h"

DECLARE_MULTICAST_DELEGATE(FSamsaraDecksChanged);

UCLASS()
class SAMSARA_API USamsaraGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	/** 기획서: 플레이어당 최대 6명 */
	static constexpr int32 MaxDeckSize = 6;

	virtual void Init() override;

	/** 덱 편성 기준 데이터 (캐릭터, 무기, 시너지 기준) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck")
	TSoftObjectPtr<USamsaraDeckConfig> DeckConfigAsset = TSoftObjectPtr<USamsaraDeckConfig>(FSoftObjectPath(TEXT("/Game/Data/DA_DeckConfig.DA_DeckConfig")));

	/** 로비 맵 경로 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flow")
	FString LobbyMap = TEXT("/Game/Maps/L_Lobby");

	/** 전투 맵 경로 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flow")
	FString BattleMap = TEXT("/Game/Maps/L_Battle");

	/** 로비에서 전투로 이동. 선택한 덱이 비어 있으면 false */
	UFUNCTION(BlueprintCallable, Category = "Flow")
	bool OpenBattle();

	/** 로딩화면에서 로비로 이동 */
	UFUNCTION(BlueprintCallable, Category = "Flow")
	void OpenLobby();

	// --- 덱 ---
	USamsaraDeckConfig* GetDeckConfig() const;

	const TArray<FSamsaraDeck>& GetDecks() const { return Decks; }
	int32 GetSelectedDeckIndex() const { return SelectedDeckIndex; }
	const FSamsaraDeck* GetSelectedDeck() const;

	void SelectDeck(int32 Index);
	int32 AddDeck();

	/** 칸에 캐릭터를 넣는다. 중복 불가 설정이면 같은 덱의 다른 칸에 있던 같은 캐릭터는 빠진다. */
	void SetSlotCharacter(int32 DeckIndex, int32 SlotIndex, FName CharacterId);
	void SetSlotWeapon(int32 DeckIndex, int32 SlotIndex, FName WeaponId);
	void ClearSlot(int32 DeckIndex, int32 SlotIndex);
	/** 칸의 캐릭터는 두고 장착 무기만 뺀다 */
	void ClearSlotWeapon(int32 DeckIndex, int32 SlotIndex);

	// --- 상점 ---
	int32 GetGold() const { return Gold; }
	static FName MakeShopKey(ESamsaraShopCategory Category, FName Id);
	/** 보유 중이면 만료 시각(UTC, 영구는 FDateTime::MaxValue), 아니면 false. 기간이 지난 것은 보유 아님 */
	bool GetOwnedUntil(ESamsaraShopCategory Category, FName Id, FDateTime& OutUntil) const;
	/** 지금 보유 중인지 (덱 편성에는 보유한 캐릭터·무기만 넣을 수 있다) */
	bool IsOwned(ESamsaraShopCategory Category, FName Id) const { FDateTime Until; return GetOwnedUntil(Category, Id, Until); }
	/** 산다. 기간제는 이미 보유 중이면 남은 기간에 더해진다. 실패하면 false와 이유 */
	bool Buy(ESamsaraShopCategory Category, FName Id, ESamsaraRentalPeriod Period, FText& OutError);
	static FTimespan GetRentalDuration(ESamsaraRentalPeriod Period);

	/** 로딩화면에서 미리 불러온 에셋을 계속 메모리에 붙잡아 둔다 */
	TSharedPtr<struct FStreamableHandle> PreloadedAssets;

	/** 덱 목록/선택이 바뀔 때 (로비 캐릭터 갱신용) */
	FSamsaraDecksChanged OnDecksChanged;

private:
	void LoadDecks();
	void SaveDecks();
	void NotifyChanged();
	FSamsaraDeck MakeEmptyDeck(int32 Number) const;
	FSamsaraDeckSlot* GetSlot(int32 DeckIndex, int32 SlotIndex);

	UPROPERTY(Transient)
	TArray<FSamsaraDeck> Decks;

	int32 SelectedDeckIndex = 0;

	void LoadShop();
	void SaveShop();
	int32 Gold = 0;
	TMap<FName, FDateTime> OwnedUntil;

	UPROPERTY(Transient)
	mutable TObjectPtr<USamsaraDeckConfig> CachedConfig;
};
