#include "SamsaraLobbyWidget.h"
#include "SamsaraUIStyle.h"
#include "SamsaraGameInstance.h"
#include "SamsaraDeckEditWidget.h"
#include "SamsaraShopWidget.h"
#include "GameFramework/PlayerController.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Kismet/KismetSystemLibrary.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "SamsaraLobby"

void USamsaraLobbyWidget::BindLayout()
{
	SetIsFocusable(true); // UIOnly 입력 모드에서 포커스를 받을 수 있게
	NoticeText = Find<UTextBlock>(TEXT("NoticeText"));
	// AddDynamic 은 함수 이름을 문자열로 기록하므로 멤버 함수를 직접 적어야 한다.
	if (UButton* Button = Find<UButton>(TEXT("ShopButton"))) { Button->OnClicked.AddUniqueDynamic(this, &USamsaraLobbyWidget::HandleShopClicked); }
	if (UButton* Button = Find<UButton>(TEXT("DeckButton"))) { Button->OnClicked.AddUniqueDynamic(this, &USamsaraLobbyWidget::HandleDeckClicked); }
	if (UButton* Button = Find<UButton>(TEXT("PvPButton"))) { Button->OnClicked.AddUniqueDynamic(this, &USamsaraLobbyWidget::HandlePvPClicked); }
	if (UButton* Button = Find<UButton>(TEXT("QuitButton"))) { Button->OnClicked.AddUniqueDynamic(this, &USamsaraLobbyWidget::HandleQuitClicked); }
}

void USamsaraLobbyWidget::BuildLayout()
{
	UCanvasPanel* Root = Make<UCanvasPanel>(TEXT("Root"));
	WidgetTree->RootWidget = Root;

	// 우측 세로 버튼 묶음
	UVerticalBox* Buttons = Make<UVerticalBox>(TEXT("Buttons"));
	if (UCanvasPanelSlot* ButtonsSlot = Root->AddChildToCanvas(Buttons))
	{
		ButtonsSlot->SetAnchors(FAnchors(0.85f, 0.6f));
		ButtonsSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		ButtonsSlot->SetAutoSize(true);
	}

	auto AddButton = [this, Buttons](const FText& Label, const TCHAR* Name)
	{
		UButton* Button = Named(SamsaraUI::MakeButton(WidgetTree, Label, 24), Name);
		if (UVerticalBoxSlot* ButtonSlot = Buttons->AddChildToVerticalBox(Button))
		{
			ButtonSlot->SetHorizontalAlignment(HAlign_Fill);
			ButtonSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 20.f));
		}
	};
	AddButton(LOCTEXT("Shop", "상점"), TEXT("ShopButton"));
	AddButton(LOCTEXT("Deck", "덱 편성"), TEXT("DeckButton"));
	AddButton(LOCTEXT("PvP", "PvP"), TEXT("PvPButton"));
	AddButton(LOCTEXT("Quit", "게임종료"), TEXT("QuitButton"));

	// 상단 가운데 안내 문구 (미구현 기능 안내용)
	UTextBlock* Notice = Named(SamsaraUI::MakeText(WidgetTree, FText::GetEmpty(), 22, true, FLinearColor(1.f, 0.85f, 0.4f)), TEXT("NoticeText"));
	Notice->SetVisibility(ESlateVisibility::Collapsed);
	if (UCanvasPanelSlot* NoticeSlot = Root->AddChildToCanvas(Notice))
	{
		NoticeSlot->SetAnchors(FAnchors(0.5f, 0.1f));
		NoticeSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		NoticeSlot->SetAutoSize(true);
	}
}

void USamsaraLobbyWidget::ShowNotice(const FText& Message)
{
	if (!NoticeText)
	{
		return;
	}
	NoticeText->SetText(Message);
	NoticeText->SetVisibility(ESlateVisibility::HitTestInvisible);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(NoticeTimer, FTimerDelegate::CreateUObject(this, &USamsaraLobbyWidget::HideNotice), 2.f, false);
	}
}

void USamsaraLobbyWidget::HideNotice()
{
	if (NoticeText)
	{
		NoticeText->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void USamsaraLobbyWidget::HandleDeckClicked()
{
	APlayerController* PC = GetOwningPlayer();
	if (!PC || DeckEditWidget || ShopWidget)
	{
		return;
	}

	DeckEditWidget = CreateWidget<USamsaraDeckEditWidget>(PC, LoadWidgetClass<USamsaraDeckEditWidget>(SamsaraWidgetPaths::DeckEdit));
	DeckEditWidget->OnClosed.AddUObject(this, &USamsaraLobbyWidget::HandleDeckEditClosed);
	DeckEditWidget->AddToViewport(10);
	SetVisibility(ESlateVisibility::Collapsed);

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(DeckEditWidget->TakeWidget());
	PC->SetInputMode(InputMode);
}

void USamsaraLobbyWidget::HandleShopClicked()
{
	APlayerController* PC = GetOwningPlayer();
	if (!PC || ShopWidget || DeckEditWidget)
	{
		return;
	}

	ShopWidget = CreateWidget<USamsaraShopWidget>(PC, LoadWidgetClass<USamsaraShopWidget>(SamsaraWidgetPaths::Shop));
	ShopWidget->OnClosed.AddUObject(this, &USamsaraLobbyWidget::HandleShopClosed);
	ShopWidget->AddToViewport(10);
	SetVisibility(ESlateVisibility::Collapsed);

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(ShopWidget->TakeWidget());
	PC->SetInputMode(InputMode);
}

void USamsaraLobbyWidget::HandleShopClosed()
{
	if (ShopWidget)
	{
		ShopWidget->RemoveFromParent();
		ShopWidget = nullptr;
	}
	ReturnToLobby();
}

void USamsaraLobbyWidget::HandleDeckEditClosed()
{
	if (DeckEditWidget)
	{
		DeckEditWidget->RemoveFromParent();
		DeckEditWidget = nullptr;
	}
	ReturnToLobby();
}

void USamsaraLobbyWidget::ReturnToLobby()
{
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	if (APlayerController* PC = GetOwningPlayer())
	{
		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(TakeWidget());
		PC->SetInputMode(InputMode);
	}
}

void USamsaraLobbyWidget::HandlePvPClicked()
{
	// TODO: 매칭 (랜덤 매칭, 방 만들기, 친구 초대, 방에 들어가기) - 미구현
	// 매칭이 생기기 전까지는 한 PC에서 양쪽을 조작하는 시험용 전투로 바로 들어간다 (임시)
	USamsaraGameInstance* GI = GetGameInstance<USamsaraGameInstance>();
	if (!GI || !GI->OpenBattle())
	{
		ShowNotice(LOCTEXT("DeckEmpty", "선택한 덱에 캐릭터가 없습니다."));
	}
}

void USamsaraLobbyWidget::HandleQuitClicked()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

#undef LOCTEXT_NAMESPACE
