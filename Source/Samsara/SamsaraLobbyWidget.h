// Samsara - 로비 UI
// 기획서: 버튼은 상점, 덱 편성, PvP, 게임종료. (버튼 위치는 기획서 예시대로 우측에 세로 배치)
// 덱 편성 버튼을 누르면 덱 편성 UI가 로비 위에 열린다.

#pragma once

#include "CoreMinimal.h"
#include "SamsaraUserWidget.h"
#include "SamsaraLobbyWidget.generated.h"

class UButton;
class UTextBlock;
class USamsaraDeckEditWidget;
class USamsaraShopWidget;

UCLASS()
class SAMSARA_API USamsaraLobbyWidget : public USamsaraUserWidget
{
	GENERATED_BODY()

protected:
	virtual void BuildLayout() override;
	virtual void BindLayout() override;

private:
	void ShowNotice(const FText& Message);
	void HideNotice();

	UFUNCTION()
	void HandleShopClicked();

	UFUNCTION()
	void HandleDeckClicked();

	UFUNCTION()
	void HandlePvPClicked();

	UFUNCTION()
	void HandleQuitClicked();

	void HandleDeckEditClosed();
	void HandleShopClosed();
	/** 로비 위에 연 화면을 닫고 로비로 돌아온다 */
	void ReturnToLobby();

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NoticeText;

	UPROPERTY(Transient)
	TObjectPtr<USamsaraDeckEditWidget> DeckEditWidget;

	UPROPERTY(Transient)
	TObjectPtr<USamsaraShopWidget> ShopWidget;

	FTimerHandle NoticeTimer;
};
