// Samsara - 덱 편성 UI
// 기획서 배치: 좌측 덱 버튼·덱 추가 / 가운데 편성 캐릭터와 장착 무기 / 가운데 상단 시너지(금·은·동)
//              우측 상단 캐릭터 리스트 / 우측 하단 장비 리스트

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SamsaraDeckEditWidget.generated.h"

class UPanelWidget;
class UScrollBox;
class UTextBlock;
class UUniformGridPanel;
class UWrapBox;
class USamsaraButton;
class USamsaraGameInstance;
class USamsaraDeckConfig;
class UTexture2D;

DECLARE_MULTICAST_DELEGATE(FSamsaraDeckEditClosed);

UCLASS()
class SAMSARA_API USamsaraDeckEditWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	FSamsaraDeckEditClosed OnClosed;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void BuildLayout();
	UScrollBox* AddPanel(class UCanvasPanel* Root, const FText& Title, const FAnchors& Anchors);

	/** 제목 + 정사각형 버튼 6열 묶음을 목록에 추가 */
	void AddSquareGroup(UScrollBox* List, const FText& Title, const TArray<int32>& Payloads, const TArray<FText>& Labels,
		const TArray<TSoftObjectPtr<UTexture2D>>& Icons, const TArray<int32>& Counts, void (USamsaraDeckEditWidget::*Handler)(int32), TArray<TObjectPtr<USamsaraButton>>& OutButtons,
		class UTexture2D* TitleIcon = nullptr);

	/** 현재 덱 상태에 맞춰 덱 목록, 칸, 시너지, 리스트 강조를 다시 그린다 */
	void Refresh();
	void RefreshDeckList();
	void RefreshSlots();
	void RefreshSynergy();
	void RefreshLists();
	/** 왼쪽 패널: 선택한 칸 캐릭터의 설명과 스탯 */
	void RefreshCharacterInfo();
	static FText MakeWeaponTooltip(const struct FSamsaraWeaponDef& Weapon);
	void ShowHint(const FText& Message);

	void HandleDeckClicked(int32 DeckIndex);
	void HandleAddDeck(int32 Unused);
	void HandleSlotClicked(int32 SlotIndex);
	void HandleSlotClear(int32 SlotIndex);
	void HandleWeaponClear(int32 SlotIndex);
	/** 우측 상단에 겹쳐 놓는 작은 빼기 버튼 */
	class UWidget* MakeRemoveButton(int32 SlotIndex, void (USamsaraDeckEditWidget::*Handler)(int32));
	/** 이미지를 꽉 채운 버튼 (이미지가 없으면 어두운 빈 칸) */
	class USamsaraButton* MakeImageButton(class UTexture2D* Texture, int32 Payload, void (USamsaraDeckEditWidget::*Handler)(int32));
	/** 크기가 고정된 정사각형. CornerButton은 우측 상단에 겹친다 */
	class UWidget* MakeSquare(class UWidget* Content, float Size, class UWidget* CornerButton);

	static constexpr float SlotPortraitSize = 150.f;
	static constexpr float SlotGap = 6.f;
	static constexpr float SlotCardPadding = 8.f;
	static constexpr float RemoveButtonSize = 22.f;
	void HandleCharacterClicked(int32 CharacterIndex);
	void HandleWeaponClicked(int32 WeaponIndex);
	void HandleClose(int32 Unused);

	// 미보유 캐릭터·무기 구매 창 (상점과 같은 가격·기간)
	/** Category: ESamsaraShopCategory 값 */
	void OpenPurchase(uint8 Category, FName Id);
	void HandlePurchaseBuy(int32 PeriodIndex);
	void HandlePurchaseCancel(int32 Unused);
	/** 덱 칸의 캐릭터 / 무기 이미지를 눌렀을 때: 칸 선택 + 미보유면 구매 창 */
	void HandleBuySlotCharacter(int32 SlotIndex);
	void HandleBuySlotWeapon(int32 SlotIndex);
	UPROPERTY(Transient) TObjectPtr<class UBorder> PurchasePopup;
	uint8 PurchaseCategory = 0;
	FName PurchaseId;

	USamsaraGameInstance* GetGI() const;
	USamsaraDeckConfig* GetConfig() const;

	UPROPERTY(Transient) TObjectPtr<UScrollBox> DeckList;
	UPROPERTY(Transient) TObjectPtr<UWrapBox> SynergyBox;
	UPROPERTY(Transient) TObjectPtr<UUniformGridPanel> SlotGrid;
	UPROPERTY(Transient) TObjectPtr<UScrollBox> CharacterList;
	UPROPERTY(Transient) TObjectPtr<UScrollBox> WeaponList;
	UPROPERTY(Transient) TObjectPtr<UScrollBox> CharacterInfo;
	/** 무기 버튼 좌측 상단의 남은 개수 (무기 인덱스 → 글자) */
	UPROPERTY(Transient) TMap<int32, TObjectPtr<UTextBlock>> WeaponCountTexts;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> HintText;

	UPROPERTY(Transient) TArray<TObjectPtr<USamsaraButton>> CharacterButtons;
	UPROPERTY(Transient) TArray<TObjectPtr<USamsaraButton>> WeaponButtons;

	int32 SelectedSlot = 0;
};
