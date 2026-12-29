#include "SamsaraShopWidget.h"
#include "SamsaraButton.h"
#include "SamsaraGameInstance.h"
#include "SamsaraPurchaseWidget.h"
#include "SamsaraUIStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"

#define LOCTEXT_NAMESPACE "SamsaraShop"

namespace
{
	const FLinearColor ShopPanelColor(0.06f, 0.06f, 0.08f, 0.92f);
	const FLinearColor ShopMuted(0.65f, 0.65f, 0.7f);
	const FLinearColor ShopGold(1.f, 0.82f, 0.35f);
	const FLinearColor ShopGreen(0.4f, 0.9f, 0.45f);
	const FLinearColor ShopRed(1.f, 0.45f, 0.4f);
	constexpr int32 ItemColumns = 6;
	constexpr float ItemImageSize = 170.f;

	FText ShopCategoryName(ESamsaraShopCategory Category)
	{
		return StaticEnum<ESamsaraShopCategory>()->GetDisplayNameTextByValue(static_cast<int64>(Category));
	}

	/** 남은 기간: "6일 23시간", "5시간 10분" */
	FText RemainingText(const FTimespan& Left)
	{
		if (Left.GetDays() > 0)
		{
			return FText::Format(LOCTEXT("LeftDays", "{0}일 {1}시간"), Left.GetDays(), Left.GetHours());
		}
		return FText::Format(LOCTEXT("LeftHours", "{0}시간 {1}분"), Left.GetHours(), FMath::Max(Left.GetMinutes(), 1));
	}
}

USamsaraGameInstance* USamsaraShopWidget::GetGI() const
{
	return GetGameInstance<USamsaraGameInstance>();
}

void USamsaraShopWidget::BindLayout()
{
	SetIsFocusable(true);
	GoldText = Find<UTextBlock>(TEXT("GoldText"));
	ItemList = Find<UScrollBox>(TEXT("ItemList"));
	HintText = Find<UTextBlock>(TEXT("HintText"));
	if (USamsaraButton* Close = Find<USamsaraButton>(TEXT("CloseButton")))
	{
		Close->OnClickedWithPayload.BindUObject(this, &USamsaraShopWidget::HandleClose);
	}
	// 탭 버튼: Tab0, Tab1, ... (Payload = 종류 번호)
	TabButtons.Reset();
	for (int32 Index = 0; Index <= static_cast<int32>(ESamsaraShopCategory::Accessory); ++Index)
	{
		if (USamsaraButton* Tab = Find<USamsaraButton>(*FString::Printf(TEXT("Tab%d"), Index)))
		{
			Tab->OnClickedWithPayload.BindUObject(this, &USamsaraShopWidget::HandleTabClicked);
			TabButtons.Add(Tab);
		}
	}
	PurchasePopup = Find<USamsaraPurchaseWidget>(TEXT("PurchasePopup"));
	if (PurchasePopup)
	{
		PurchasePopup->OnFinished.BindUObject(this, &USamsaraShopWidget::HandlePurchaseFinished);
		PurchasePopup->Close();
	}
	if (GoldText && ItemList && HintText)
	{
		Refresh();
	}
}

void USamsaraShopWidget::BuildLayout()
{
	UCanvasPanel* Root = Make<UCanvasPanel>(TEXT("Root"));
	WidgetTree->RootWidget = Root;

	// 로비 위에 어둡게 깔리는 배경
	UBorder* Dim = Make<UBorder>(TEXT("Dim"));
	Dim->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.6f));
	if (UCanvasPanelSlot* DimSlot = Root->AddChildToCanvas(Dim))
	{
		DimSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		DimSlot->SetOffsets(FMargin(0.f));
	}

	// 제목
	UTextBlock* Title = Named(SamsaraUI::MakeText(WidgetTree, LOCTEXT("Title", "상점"), 28, true), TEXT("Title"));
	if (UCanvasPanelSlot* TitleSlot = Root->AddChildToCanvas(Title))
	{
		TitleSlot->SetAnchors(FAnchors(0.03f, 0.04f));
		TitleSlot->SetAutoSize(true);
	}

	// 우측 상단: 보유 골드 + 닫기
	UHorizontalBox* TopRight = Make<UHorizontalBox>(TEXT("TopRight"));
	if (UCanvasPanelSlot* TopSlot = Root->AddChildToCanvas(TopRight))
	{
		TopSlot->SetAnchors(FAnchors(0.97f, 0.04f));
		TopSlot->SetAlignment(FVector2D(1.f, 0.f));
		TopSlot->SetAutoSize(true);
	}
	UTextBlock* Gold = Named(SamsaraUI::MakeText(WidgetTree, LOCTEXT("GoldPreview", "골드 0 (임시)"), 22, true, ShopGold), TEXT("GoldText"));
	if (UHorizontalBoxSlot* GoldSlot = TopRight->AddChildToHorizontalBox(Gold))
	{
		GoldSlot->SetVerticalAlignment(VAlign_Center);
		GoldSlot->SetPadding(FMargin(0.f, 0.f, 24.f, 0.f));
	}
	UButton* Close = Named(SamsaraUI::MakeButton(WidgetTree, LOCTEXT("Close", "닫기"), 18, nullptr, USamsaraButton::StaticClass()), TEXT("CloseButton"));
	TopRight->AddChildToHorizontalBox(Close);

	// 좌측: 종류 탭
	UBorder* TabPanel = Make<UBorder>(TEXT("TabPanel"));
	TabPanel->SetBrushColor(ShopPanelColor);
	TabPanel->SetPadding(FMargin(12.f));
	if (UCanvasPanelSlot* TabSlot = Root->AddChildToCanvas(TabPanel))
	{
		TabSlot->SetAnchors(FAnchors(0.03f, 0.11f, 0.18f, 0.92f));
		TabSlot->SetOffsets(FMargin(0.f));
	}
	UVerticalBox* Tabs = Make<UVerticalBox>(TEXT("Tabs"));
	TabPanel->SetContent(Tabs);
	for (int32 Index = 0; Index <= static_cast<int32>(ESamsaraShopCategory::Accessory); ++Index)
	{
		USamsaraButton* Tab = Cast<USamsaraButton>(SamsaraUI::MakeButton(WidgetTree, ShopCategoryName(static_cast<ESamsaraShopCategory>(Index)), 20, nullptr, USamsaraButton::StaticClass()));
		Named(Tab, *FString::Printf(TEXT("Tab%d"), Index));
		Tab->Payload = Index;
		if (UVerticalBoxSlot* EntrySlot = Tabs->AddChildToVerticalBox(Tab))
		{
			EntrySlot->SetHorizontalAlignment(HAlign_Fill);
			EntrySlot->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
		}
	}

	// 가운데: 상품 목록
	UBorder* ListPanel = Make<UBorder>(TEXT("ListPanel"));
	ListPanel->SetBrushColor(ShopPanelColor);
	ListPanel->SetPadding(FMargin(12.f));
	if (UCanvasPanelSlot* ListSlot = Root->AddChildToCanvas(ListPanel))
	{
		ListSlot->SetAnchors(FAnchors(0.20f, 0.11f, 0.97f, 0.86f));
		ListSlot->SetOffsets(FMargin(0.f));
	}
	ListPanel->SetContent(Make<UScrollBox>(TEXT("ItemList")));

	// 아래: 안내 / 구매 결과
	UTextBlock* Hint = Named(SamsaraUI::MakeText(WidgetTree, LOCTEXT("Hint", "이미지를 누르면 구매창이 열립니다. 골드와 가격은 임시입니다."), 18, false, ShopMuted), TEXT("HintText"));
	if (UCanvasPanelSlot* HintSlot = Root->AddChildToCanvas(Hint))
	{
		HintSlot->SetAnchors(FAnchors(0.585f, 0.89f));
		HintSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		HintSlot->SetAutoSize(true);
	}

	// 구매창은 가장 나중에 넣어 위에 겹친다 (평소에는 숨김)
	USamsaraPurchaseWidget* Popup = Make<USamsaraPurchaseWidget>(TEXT("PurchasePopup"), LoadWidgetClass<USamsaraPurchaseWidget>(SamsaraWidgetPaths::Purchase));
	Popup->SetVisibility(ESlateVisibility::Collapsed);
	if (UCanvasPanelSlot* PopupSlot = Root->AddChildToCanvas(Popup))
	{
		PopupSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		PopupSlot->SetOffsets(FMargin(0.f));
	}
}

TArray<FName> USamsaraShopWidget::GetItemIds() const
{
	TArray<FName> Ids;
	const USamsaraGameInstance* GI = GetGI();
	const USamsaraDeckConfig* Config = GI ? GI->GetDeckConfig() : nullptr;
	if (!Config)
	{
		return Ids;
	}
	if (Category == ESamsaraShopCategory::Character)
	{
		for (const FSamsaraCharacterDef& Def : Config->Characters) { Ids.Add(Def.Id); }
	}
	else if (Category == ESamsaraShopCategory::Weapon)
	{
		for (const FSamsaraWeaponDef& Def : Config->Weapons) { Ids.Add(Def.Id); }
	}
	// 스킨·액세서리는 아직 상품이 없다
	return Ids;
}

FText USamsaraShopWidget::GetItemName(FName Id) const
{
	const USamsaraGameInstance* GI = GetGI();
	const USamsaraDeckConfig* Config = GI ? GI->GetDeckConfig() : nullptr;
	if (Config && Category == ESamsaraShopCategory::Character)
	{
		if (const FSamsaraCharacterDef* Def = Config->FindCharacter(Id)) { return Def->DisplayName; }
	}
	if (Config && Category == ESamsaraShopCategory::Weapon)
	{
		if (const FSamsaraWeaponDef* Def = Config->FindWeapon(Id)) { return Def->DisplayName; }
	}
	return FText::FromName(Id);
}

void USamsaraShopWidget::Refresh()
{
	USamsaraGameInstance* GI = GetGI();
	const USamsaraDeckConfig* Config = GI ? GI->GetDeckConfig() : nullptr;
	if (!GI || !Config)
	{
		return;
	}

	if (!GoldText || !ItemList)
	{
		return;
	}
	GoldText->SetText(FText::Format(LOCTEXT("Gold", "골드 {0} (임시)"), FText::AsNumber(GI->GetGold())));
	for (USamsaraButton* Tab : TabButtons)
	{
		Tab->SetHighlighted(Tab->Payload == static_cast<int32>(Category));
	}

	ItemList->ClearChildren();
	const TArray<FName> Ids = GetItemIds();
	if (Ids.IsEmpty())
	{
		UTextBlock* Empty = SamsaraUI::MakeText(WidgetTree,
			FText::Format(LOCTEXT("Empty", "아직 판매 중인 {0}이(가) 없습니다. ({0}은(는) 영구제로만 판매)"), ShopCategoryName(Category)), 20, false, ShopMuted);
		if (UScrollBoxSlot* EmptySlot = Cast<UScrollBoxSlot>(ItemList->AddChild(Empty)))
		{
			EmptySlot->SetPadding(FMargin(8.f, 20.f));
			EmptySlot->SetHorizontalAlignment(HAlign_Center);
		}
		return;
	}

	UUniformGridPanel* Grid = WidgetTree->ConstructWidget<UUniformGridPanel>();
	Grid->SetSlotPadding(FMargin(8.f));
	for (int32 Index = 0; Index < Ids.Num(); ++Index)
	{
		UTexture2D* Icon = Category == ESamsaraShopCategory::Character
			? Config->Characters[Index].Icon.LoadSynchronous()
			: Config->Weapons[Index].Icon.LoadSynchronous();
		Grid->AddChildToUniformGrid(MakeItemButton(Index, Icon, Ids[Index]), Index / ItemColumns, Index % ItemColumns);
	}
	if (UScrollBoxSlot* GridSlot = Cast<UScrollBoxSlot>(ItemList->AddChild(Grid)))
	{
		GridSlot->SetHorizontalAlignment(HAlign_Left);
	}
}

UWidget* USamsaraShopWidget::MakeItemButton(int32 ItemIndex, UTexture2D* Icon, FName Id)
{
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();

	// 이미지를 꽉 채운 정사각형 버튼
	USamsaraButton* Button = WidgetTree->ConstructWidget<USamsaraButton>();
	Button->Payload = ItemIndex;
	Button->SetHighlighted(false);
	Button->OnClickedWithPayload.BindUObject(this, &USamsaraShopWidget::HandleItemClicked);
	FButtonStyle Style = Button->GetStyle();
	Style.SetNormalPadding(FMargin(0.f));
	Style.SetPressedPadding(FMargin(0.f));
	Button->SetStyle(Style);
	if (Icon)
	{
		UImage* Picture = WidgetTree->ConstructWidget<UImage>();
		Picture->SetBrushFromTexture(Icon);
		Button->SetContent(Picture);
		if (UButtonSlot* PictureSlot = Cast<UButtonSlot>(Picture->Slot))
		{
			PictureSlot->SetPadding(FMargin(3.f));
			PictureSlot->SetHorizontalAlignment(HAlign_Fill);
			PictureSlot->SetVerticalAlignment(VAlign_Fill);
		}
	}
	USizeBox* Square = WidgetTree->ConstructWidget<USizeBox>();
	Square->SetWidthOverride(ItemImageSize);
	Square->SetHeightOverride(ItemImageSize);
	Square->SetContent(Button);
	Column->AddChildToVerticalBox(Square);

	// 이름과 보유 상태
	Column->AddChildToVerticalBox(SamsaraUI::MakeText(WidgetTree, GetItemName(Id), 18, true));
	FDateTime Until;
	FText Status = LOCTEXT("NotOwned", "미보유");
	const bool bOwned = GetGI()->GetOwnedUntil(Category, Id, Until);
	if (bOwned)
	{
		Status = Until == FDateTime::MaxValue() ? LOCTEXT("OwnedPermanent", "영구 보유")
			: FText::Format(LOCTEXT("OwnedLeft", "{0} 남음"), RemainingText(Until - FDateTime::UtcNow()));
	}
	Column->AddChildToVerticalBox(SamsaraUI::MakeText(WidgetTree, Status, 14, false, bOwned ? ShopGreen : ShopMuted));
	return Column;
}

void USamsaraShopWidget::ShowHint(const FText& Message, bool bError)
{
	if (HintText)
	{
		HintText->SetText(Message);
		HintText->SetColorAndOpacity(bError ? ShopRed : ShopMuted);
	}
}

void USamsaraShopWidget::HandleTabClicked(int32 CategoryIndex)
{
	Category = static_cast<ESamsaraShopCategory>(CategoryIndex);
	Refresh();
}

void USamsaraShopWidget::HandleItemClicked(int32 ItemIndex)
{
	const TArray<FName> Ids = GetItemIds();
	if (PurchasePopup && Ids.IsValidIndex(ItemIndex))
	{
		PurchasePopup->Open(Category, Ids[ItemIndex]);
	}
}

void USamsaraShopWidget::HandlePurchaseFinished(bool bBought, const FText& Message)
{
	ShowHint(Message, !bBought);
	Refresh();
}

void USamsaraShopWidget::HandleClose(int32 /*Unused*/)
{
	OnClosed.Broadcast();
}

#undef LOCTEXT_NAMESPACE
