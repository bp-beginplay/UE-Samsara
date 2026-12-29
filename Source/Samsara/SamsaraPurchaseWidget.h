// Samsara - 구매창 (상점과 덱 편성이 같이 쓴다)
// 위에 가로로 긴 캐릭터 일러스트(무기는 무기 이미지), 그 아래에 스탯·속성·시너지·스킬, 맨 아래에 기간별 구매 버튼.

#pragma once

#include "CoreMinimal.h"
#include "SamsaraUserWidget.h"
#include "SamsaraDeckTypes.h"
#include "SamsaraPurchaseWidget.generated.h"

class UBorder;

/** 구매를 시도한 뒤: 성공 여부와 안내 문구 */
DECLARE_DELEGATE_TwoParams(FSamsaraPurchaseFinished, bool /*bBought*/, const FText& /*Message*/);

UCLASS()
class SAMSARA_API USamsaraPurchaseWidget : public USamsaraUserWidget
{
	GENERATED_BODY()

public:
	FSamsaraPurchaseFinished OnFinished;

	void Open(ESamsaraShopCategory InCategory, FName InId);
	void Close();

protected:
	virtual void BuildLayout() override;
	virtual void BindLayout() override;

private:
	/** 캐릭터 정보 한 줄: 스탯 | 속성·시너지·무기 | 스킬 */
	class UWidget* MakeCharacterInfo(const struct FSamsaraCharacterDef& Def, const class USamsaraDeckConfig& Config);
	void HandleBuy(int32 PeriodIndex);
	void HandleCancel(int32 Unused);

	// 틀은 위젯 블루프린트에 있고, 그림·글자·캐릭터 정보·기간 버튼은 열 때마다 채운다
	UPROPERTY(Transient) TObjectPtr<class USizeBox> ArtBox;
	UPROPERTY(Transient) TObjectPtr<class UImage> Art;
	UPROPERTY(Transient) TObjectPtr<class UTextBlock> NameText;
	UPROPERTY(Transient) TObjectPtr<class UTextBlock> StatusText;
	UPROPERTY(Transient) TObjectPtr<class UVerticalBox> CharacterInfo;
	UPROPERTY(Transient) TObjectPtr<class UHorizontalBox> BuyButtons;

	ESamsaraShopCategory Category = ESamsaraShopCategory::Character;
	FName ItemId;
};
