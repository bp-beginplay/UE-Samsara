// Samsara - 구매창 (상점과 덱 편성이 같이 쓴다)
// 위에 가로로 긴 캐릭터 일러스트(무기는 무기 이미지), 그 아래에 스탯·속성·시너지·스킬, 맨 아래에 기간별 구매 버튼.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SamsaraDeckTypes.h"
#include "SamsaraPurchaseWidget.generated.h"

class UBorder;

/** 구매를 시도한 뒤: 성공 여부와 안내 문구 */
DECLARE_DELEGATE_TwoParams(FSamsaraPurchaseFinished, bool /*bBought*/, const FText& /*Message*/);

UCLASS()
class SAMSARA_API USamsaraPurchaseWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	FSamsaraPurchaseFinished OnFinished;

	void Open(ESamsaraShopCategory InCategory, FName InId);
	void Close();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void EnsureRoot();
	/** 캐릭터 정보 한 줄: 스탯 | 속성·시너지·무기 | 스킬 */
	class UWidget* MakeCharacterInfo(const struct FSamsaraCharacterDef& Def, const class USamsaraDeckConfig& Config);
	void HandleBuy(int32 PeriodIndex);
	void HandleCancel(int32 Unused);

	/** 화면 전체를 어둡게 덮는 배경. 내용은 열 때마다 새로 만든다 */
	UPROPERTY(Transient) TObjectPtr<UBorder> Backdrop;

	ESamsaraShopCategory Category = ESamsaraShopCategory::Character;
	FName ItemId;
};
