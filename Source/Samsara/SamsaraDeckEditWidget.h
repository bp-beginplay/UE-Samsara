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
		const TArray<TSoftObjectPtr<UTexture2D>>& Icons, const TArray<int32>& Counts, void (USamsaraDeckEditWidget::*Handler)(int32), TArray<TObjectPtr<USamsaraButton>>& OutButtons);

	/** 현재 덱 상태에 맞춰 덱 목록, 칸, 시너지, 리스트 강조를 다시 그린다 */
	void Refresh();
	void RefreshDeckList();
	void RefreshSlots();
	void RefreshSynergy();
	void RefreshLists();
	void ShowHint(const FText& Message);

	void HandleDeckClicked(int32 DeckIndex);
	void HandleAddDeck(int32 Unused);
	void HandleSlotClicked(int32 SlotIndex);
	void HandleSlotClear(int32 SlotIndex);
	void HandleWeaponClear(int32 SlotIndex);
	/** 우측 상단에 겹쳐 놓는 작은 빼기 버튼 */
	class USamsaraButton* MakeRemoveButton(int32 SlotIndex, void (USamsaraDeckEditWidget::*Handler)(int32));
	void HandleCharacterClicked(int32 CharacterIndex);
	void HandleWeaponClicked(int32 WeaponIndex);
	void HandleClose(int32 Unused);

	USamsaraGameInstance* GetGI() const;
	USamsaraDeckConfig* GetConfig() const;

	UPROPERTY(Transient) TObjectPtr<UScrollBox> DeckList;
	UPROPERTY(Transient) TObjectPtr<UWrapBox> SynergyBox;
	UPROPERTY(Transient) TObjectPtr<UUniformGridPanel> SlotGrid;
	UPROPERTY(Transient) TObjectPtr<UScrollBox> CharacterList;
	UPROPERTY(Transient) TObjectPtr<UScrollBox> WeaponList;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> HintText;

	UPROPERTY(Transient) TArray<TObjectPtr<USamsaraButton>> CharacterButtons;
	UPROPERTY(Transient) TArray<TObjectPtr<USamsaraButton>> WeaponButtons;

	int32 SelectedSlot = 0;
};
