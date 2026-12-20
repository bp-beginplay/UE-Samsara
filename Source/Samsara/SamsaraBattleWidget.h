// Samsara - 전투 UI: 현재 턴과 남은 시간, 유닛별 번호/이름/체력, 조작 안내, 결과

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SamsaraBattleWidget.generated.h"

class ASamsaraBattleGameMode;
class ASamsaraBattleUnit;
class UButton;
class UCanvasPanel;
class UProgressBar;
class UTextBlock;
class UVerticalBox;

/** 유닛 머리 위 표시 */
USTRUCT()
struct FSamsaraUnitLabel
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<ASamsaraBattleUnit> Unit;

	UPROPERTY()
	TObjectPtr<UVerticalBox> Box;

	UPROPERTY()
	TObjectPtr<UTextBlock> Popup;

	UPROPERTY()
	TObjectPtr<UProgressBar> HealthBar;

	UPROPERTY()
	TObjectPtr<UTextBlock> HealthText;
};

UCLASS()
class SAMSARA_API USamsaraBattleWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void BuildLayout();
	void BuildUnitLabels(const ASamsaraBattleGameMode& Battle);
	UTextBlock* AddText(const FVector2D& Anchor, int32 Size, const FLinearColor& Color);

	UFUNCTION()
	void HandleLobbyClicked();

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> Root;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TurnText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> UnitText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> GuideText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NoticeText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ResultText;

	UPROPERTY(Transient)
	TObjectPtr<UButton> LobbyButton;

	UPROPERTY(Transient)
	TArray<FSamsaraUnitLabel> Labels;
};
