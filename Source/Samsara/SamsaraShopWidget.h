// Samsara - 상점 UI (기획서 BM)
// 캐릭터·무기: 기간제(하루 1일 / 주간 7일 / 월간 4주)와 영구제, 스킨·액세서리: 영구제만.
// 재화(골드)와 가격은 임시 값 (DA_DeckConfig 의 Shop 항목).

#pragma once

#include "CoreMinimal.h"
#include "SamsaraUserWidget.h"
#include "SamsaraDeckTypes.h"
#include "SamsaraShopWidget.generated.h"

class UScrollBox;
class UTextBlock;
class USamsaraButton;
class USamsaraGameInstance;

DECLARE_MULTICAST_DELEGATE(FSamsaraShopClosed);

UCLASS()
class SAMSARA_API USamsaraShopWidget : public USamsaraUserWidget
{
	GENERATED_BODY()

public:
	FSamsaraShopClosed OnClosed;

protected:
	virtual void BuildLayout() override;
	virtual void BindLayout() override;

private:
	void Refresh();
	/** 상품 하나: 정사각형 이미지 버튼 + 이름, 보유 상태. 누르면 구매창 */
	class UWidget* MakeItemButton(int32 ItemIndex, class UTexture2D* Icon, FName Id);
	void ShowHint(const FText& Message, bool bError);

	void HandleTabClicked(int32 CategoryIndex);
	void HandleItemClicked(int32 ItemIndex);
	void HandlePurchaseFinished(bool bBought, const FText& Message);
	void HandleClose(int32 Unused);

	USamsaraGameInstance* GetGI() const;
	/** 지금 탭의 상품 Id (인덱스 순) */
	TArray<FName> GetItemIds() const;
	FText GetItemName(FName Id) const;

	ESamsaraShopCategory Category = ESamsaraShopCategory::Character;

	UPROPERTY(Transient) TObjectPtr<UScrollBox> ItemList;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> GoldText;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> HintText;
	UPROPERTY(Transient) TArray<TObjectPtr<USamsaraButton>> TabButtons;

	UPROPERTY(Transient) TObjectPtr<class USamsaraPurchaseWidget> PurchasePopup;
};
