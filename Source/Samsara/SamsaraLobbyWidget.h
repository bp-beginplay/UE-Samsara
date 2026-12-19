// Samsara - 로비 UI
// 기획서: 버튼은 덱 편성, PvP, 게임종료. (버튼 위치는 기획서 예시대로 우측에 세로 배치)

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SamsaraLobbyWidget.generated.h"

class UButton;
class UTextBlock;

UCLASS()
class SAMSARA_API USamsaraLobbyWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void BuildLayout();
	void ShowNotice(const FText& Message);
	void HideNotice();

	UFUNCTION()
	void HandleDeckClicked();

	UFUNCTION()
	void HandlePvPClicked();

	UFUNCTION()
	void HandleQuitClicked();

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NoticeText;

	FTimerHandle NoticeTimer;
};
