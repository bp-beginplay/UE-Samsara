#include "SamsaraLoadingWidget.h"
#include "SamsaraUIStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

#define LOCTEXT_NAMESPACE "SamsaraLoading"

TSharedRef<SWidget> USamsaraLoadingWidget::RebuildWidget()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}
	if (!WidgetTree->RootWidget)
	{
		SetIsFocusable(true); // UIOnly 입력 모드에서 포커스를 받을 수 있게
		BuildLayout();
	}
	return Super::RebuildWidget();
}

void USamsaraLoadingWidget::BuildLayout()
{
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Root;

	// 전체 화면 배경
	UBorder* Background = WidgetTree->ConstructWidget<UBorder>();
	Background->SetBrushColor(FLinearColor(0.02f, 0.02f, 0.03f, 1.f));
	if (UCanvasPanelSlot* BgSlot = Root->AddChildToCanvas(Background))
	{
		BgSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		BgSlot->SetOffsets(FMargin(0.f));
	}

	// 가운데 타이틀
	UTextBlock* Title = SamsaraUI::MakeText(WidgetTree, FText::FromString(TEXT("Samsara")), 72, true);
	if (UCanvasPanelSlot* TitleSlot = Root->AddChildToCanvas(Title))
	{
		TitleSlot->SetAnchors(FAnchors(0.5f, 0.35f));
		TitleSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		TitleSlot->SetAutoSize(true);
	}

	// 하단 가운데: 상태 문구 + 게임시작 버튼
	UVerticalBox* Bottom = WidgetTree->ConstructWidget<UVerticalBox>();
	if (UCanvasPanelSlot* BottomSlot = Root->AddChildToCanvas(Bottom))
	{
		BottomSlot->SetAnchors(FAnchors(0.5f, 0.8f));
		BottomSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		BottomSlot->SetAutoSize(true);
	}

	StatusText = SamsaraUI::MakeText(WidgetTree, LOCTEXT("Preparing", "준비 중..."), 18, false, FLinearColor(0.7f, 0.7f, 0.75f));
	if (UVerticalBoxSlot* StatusSlot = Bottom->AddChildToVerticalBox(StatusText))
	{
		StatusSlot->SetHorizontalAlignment(HAlign_Center);
		StatusSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 16.f));
	}

	StartButton = SamsaraUI::MakeButton(WidgetTree, LOCTEXT("StartGame", "게임시작"), 24);
	StartButton->SetIsEnabled(bReady);
	StartButton->OnClicked.AddDynamic(this, &USamsaraLoadingWidget::HandleStartClicked);
	if (UVerticalBoxSlot* ButtonSlot = Bottom->AddChildToVerticalBox(StartButton))
	{
		ButtonSlot->SetHorizontalAlignment(HAlign_Center);
	}
}

void USamsaraLoadingWidget::SetReady(bool bInReady)
{
	bReady = bInReady;
	if (StartButton)
	{
		StartButton->SetIsEnabled(bReady);
	}
	if (StatusText && bReady)
	{
		StatusText->SetText(LOCTEXT("Ready", "준비 완료"));
	}
}

void USamsaraLoadingWidget::SetProgress(float Progress)
{
	if (StatusText && !bReady)
	{
		const int32 Percent = FMath::RoundToInt(FMath::Clamp(Progress, 0.f, 1.f) * 100.f);
		StatusText->SetText(FText::Format(LOCTEXT("PreparingPercent", "준비 중... {0}%"), Percent));
	}
}

void USamsaraLoadingWidget::HandleStartClicked()
{
	if (bReady)
	{
		OnStartGameClicked.Broadcast();
	}
}

#undef LOCTEXT_NAMESPACE
