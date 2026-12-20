#include "SamsaraShopWidget.h"
#include "SamsaraButton.h"
#include "SamsaraGameInstance.h"
#include "SamsaraUIStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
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
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "SamsaraShop"

namespace
{
	const FLinearColor ShopPanelColor(0.06f, 0.06f, 0.08f, 0.92f);
	const FLinearColor ShopMuted(0.65f, 0.65f, 0.7f);
	const FLinearColor ShopGold(1.f, 0.82f, 0.35f);
	const FLinearColor ShopGreen(0.4f, 0.9f, 0.45f);
	const FLinearColor ShopRed(1.f, 0.45f, 0.4f);
	constexpr int32 PeriodCount = 4;

	FText PeriodName(ESamsaraRentalPeriod Period)
	{
		switch (Period)
		{
		case ESamsaraRentalPeriod::Day:   return LOCTEXT("Day", "하루");
		case ESamsaraRentalPeriod::Week:  return LOCTEXT("Week", "주간");
		case ESamsaraRentalPeriod::Month: return LOCTEXT("Month", "월간");
		default:                          return LOCTEXT("Permanent", "영구");
		}
	}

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

TSharedRef<SWidget> USamsaraShopWidget::RebuildWidget()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}
	if (!WidgetTree->RootWidget)
	{
		SetIsFocusable(true);
		BuildLayout();
		Refresh();
	}
	return Super::RebuildWidget();
}

void USamsaraShopWidget::BuildLayout()
{
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Root;

	// 로비 위에 어둡게 깔리는 배경
	UBorder* Dim = WidgetTree->ConstructWidget<UBorder>();
	Dim->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.6f));
	if (UCanvasPanelSlot* DimSlot = Root->AddChildToCanvas(Dim))
	{
		DimSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		DimSlot->SetOffsets(FMargin(0.f));
	}

	// 제목
	UTextBlock* Title = SamsaraUI::MakeText(WidgetTree, LOCTEXT("Title", "상점"), 28, true);
	if (UCanvasPanelSlot* TitleSlot = Root->AddChildToCanvas(Title))
	{
		TitleSlot->SetAnchors(FAnchors(0.03f, 0.04f));
		TitleSlot->SetAutoSize(true);
	}

	// 우측 상단: 보유 골드 + 닫기
	UHorizontalBox* TopRight = WidgetTree->ConstructWidget<UHorizontalBox>();
	if (UCanvasPanelSlot* TopSlot = Root->AddChildToCanvas(TopRight))
	{
		TopSlot->SetAnchors(FAnchors(0.97f, 0.04f));
		TopSlot->SetAlignment(FVector2D(1.f, 0.f));
		TopSlot->SetAutoSize(true);
	}
	GoldText = SamsaraUI::MakeText(WidgetTree, FText::GetEmpty(), 22, true, ShopGold);
	if (UHorizontalBoxSlot* GoldSlot = TopRight->AddChildToHorizontalBox(GoldText))
	{
		GoldSlot->SetVerticalAlignment(VAlign_Center);
		GoldSlot->SetPadding(FMargin(0.f, 0.f, 24.f, 0.f));
	}
	USamsaraButton* Close = Cast<USamsaraButton>(SamsaraUI::MakeButton(WidgetTree, LOCTEXT("Close", "닫기"), 18, nullptr, USamsaraButton::StaticClass()));
	Close->OnClickedWithPayload.BindUObject(this, &USamsaraShopWidget::HandleClose);
	TopRight->AddChildToHorizontalBox(Close);

	// 좌측: 종류 탭
	UBorder* TabPanel = WidgetTree->ConstructWidget<UBorder>();
	TabPanel->SetBrushColor(ShopPanelColor);
	TabPanel->SetPadding(FMargin(12.f));
	if (UCanvasPanelSlot* TabSlot = Root->AddChildToCanvas(TabPanel))
	{
		TabSlot->SetAnchors(FAnchors(0.03f, 0.11f, 0.18f, 0.92f));
		TabSlot->SetOffsets(FMargin(0.f));
	}
	UVerticalBox* Tabs = WidgetTree->ConstructWidget<UVerticalBox>();
	TabPanel->SetContent(Tabs);
	for (int32 Index = 0; Index <= static_cast<int32>(ESamsaraShopCategory::Accessory); ++Index)
	{
		USamsaraButton* Tab = Cast<USamsaraButton>(SamsaraUI::MakeButton(WidgetTree, ShopCategoryName(static_cast<ESamsaraShopCategory>(Index)), 20, nullptr, USamsaraButton::StaticClass()));
		Tab->Payload = Index;
		Tab->OnClickedWithPayload.BindUObject(this, &USamsaraShopWidget::HandleTabClicked);
		if (UVerticalBoxSlot* EntrySlot = Tabs->AddChildToVerticalBox(Tab))
		{
			EntrySlot->SetHorizontalAlignment(HAlign_Fill);
			EntrySlot->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
		}
		TabButtons.Add(Tab);
	}

	// 가운데: 상품 목록
	UBorder* ListPanel = WidgetTree->ConstructWidget<UBorder>();
	ListPanel->SetBrushColor(ShopPanelColor);
	ListPanel->SetPadding(FMargin(12.f));
	if (UCanvasPanelSlot* ListSlot = Root->AddChildToCanvas(ListPanel))
	{
		ListSlot->SetAnchors(FAnchors(0.20f, 0.11f, 0.97f, 0.86f));
		ListSlot->SetOffsets(FMargin(0.f));
	}
	ItemList = WidgetTree->ConstructWidget<UScrollBox>();
	ListPanel->SetContent(ItemList);

	// 아래: 안내 / 구매 결과
	HintText = SamsaraUI::MakeText(WidgetTree, FText::GetEmpty(), 18, false, ShopMuted);
	if (UCanvasPanelSlot* HintSlot = Root->AddChildToCanvas(HintText))
	{
		HintSlot->SetAnchors(FAnchors(0.585f, 0.89f));
		HintSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		HintSlot->SetAutoSize(true);
	}
	ShowHint(LOCTEXT("Hint", "캐릭터·무기는 하루(1일) / 주간(7일) / 월간(4주) / 영구, 스킨·액세서리는 영구로만 삽니다. 골드와 가격은 임시입니다."), false);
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

	for (int32 Index = 0; Index < Ids.Num(); ++Index)
	{
		UTexture2D* Icon = nullptr;
		FText SubText;
		if (Category == ESamsaraShopCategory::Character)
		{
			const FSamsaraCharacterDef& Def = Config->Characters[Index];
			Icon = Def.Icon.LoadSynchronous();
			SubText = FText::Format(LOCTEXT("CharSub", "{0} · 무기: {1}"), Def.Trait, USamsaraDeckConfig::GetWeaponTypeName(Def.WeaponType));
		}
		else
		{
			const FSamsaraWeaponDef& Def = Config->Weapons[Index];
			Icon = Def.Icon.LoadSynchronous();
			SubText = FText::Format(LOCTEXT("WeaponSub", "종류: {0}"), USamsaraDeckConfig::GetWeaponTypeName(Def.Type));
		}
		AddItemRow(Index, GetItemName(Ids[Index]), Icon, SubText, Ids[Index]);
	}
}

void USamsaraShopWidget::AddItemRow(int32 ItemIndex, const FText& Name, UTexture2D* Icon, const FText& SubText, FName Id)
{
	USamsaraGameInstance* GI = GetGI();
	const USamsaraDeckConfig* Config = GI->GetDeckConfig();

	UBorder* Row = WidgetTree->ConstructWidget<UBorder>();
	Row->SetBrushColor(FLinearColor(1.f, 1.f, 1.f, 0.05f));
	Row->SetPadding(FMargin(10.f));
	UHorizontalBox* Line = WidgetTree->ConstructWidget<UHorizontalBox>();
	Row->SetContent(Line);

	// 이미지 (정사각형)
	USizeBox* IconBox = WidgetTree->ConstructWidget<USizeBox>();
	IconBox->SetWidthOverride(72.f);
	IconBox->SetHeightOverride(72.f);
	if (Icon)
	{
		UImage* Picture = WidgetTree->ConstructWidget<UImage>();
		Picture->SetBrushFromTexture(Icon);
		IconBox->SetContent(Picture);
	}
	if (UHorizontalBoxSlot* IconSlot = Line->AddChildToHorizontalBox(IconBox))
	{
		IconSlot->SetVerticalAlignment(VAlign_Center);
		IconSlot->SetPadding(FMargin(0.f, 0.f, 14.f, 0.f));
	}

	// 이름, 설명, 보유 상태
	UVerticalBox* Info = WidgetTree->ConstructWidget<UVerticalBox>();
	if (UHorizontalBoxSlot* InfoSlot = Line->AddChildToHorizontalBox(Info))
	{
		InfoSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		InfoSlot->SetVerticalAlignment(VAlign_Center);
	}
	auto AddInfo = [this, Info](const FText& Text, int32 Size, bool bBold, const FLinearColor& Color)
	{
		UTextBlock* Block = SamsaraUI::MakeText(WidgetTree, Text, Size, bBold, Color);
		Block->SetJustification(ETextJustify::Left);
		Info->AddChildToVerticalBox(Block);
	};
	AddInfo(Name, 22, true, FLinearColor::White);
	AddInfo(SubText, 15, false, ShopMuted);

	FDateTime Until;
	const bool bOwned = GI->GetOwnedUntil(Category, Id, Until);
	const bool bPermanent = bOwned && Until == FDateTime::MaxValue();
	if (bPermanent)
	{
		AddInfo(LOCTEXT("OwnedPermanent", "보유: 영구"), 16, true, ShopGreen);
	}
	else if (bOwned)
	{
		AddInfo(FText::Format(LOCTEXT("OwnedLeft", "보유: {0} 남음"), RemainingText(Until - FDateTime::UtcNow())), 16, true, ShopGreen);
	}
	else
	{
		AddInfo(LOCTEXT("NotOwned", "미보유"), 16, false, ShopMuted);
	}

	// 구매 버튼: 기간마다 하나 (이 종류에서 팔지 않는 기간은 없음)
	for (int32 PeriodIndex = 0; PeriodIndex < PeriodCount; ++PeriodIndex)
	{
		const ESamsaraRentalPeriod Period = static_cast<ESamsaraRentalPeriod>(PeriodIndex);
		const int32 Price = Config->GetPrice(Category, Period);
		if (Price < 0)
		{
			continue;
		}
		const FText Label = FText::Format(LOCTEXT("BuyLabel", "{0}\n{1} 골드"), PeriodName(Period), FText::AsNumber(Price));
		USamsaraButton* Buy = Cast<USamsaraButton>(SamsaraUI::MakeButton(WidgetTree, Label, 16, nullptr, USamsaraButton::StaticClass()));
		Buy->Payload = ItemIndex * PeriodCount + PeriodIndex;
		Buy->OnClickedWithPayload.BindUObject(this, &USamsaraShopWidget::HandleBuyClicked);
		// 영구 보유 중이면 더 살 게 없다. 골드가 모자라도 비활성
		const bool bCanBuy = !bPermanent && GI->GetGold() >= Price;
		Buy->SetIsEnabled(bCanBuy);
		Buy->SetRenderOpacity(bCanBuy ? 1.f : 0.4f);
		USizeBox* BuyBox = WidgetTree->ConstructWidget<USizeBox>();
		BuyBox->SetWidthOverride(130.f);
		BuyBox->SetContent(Buy);
		if (UHorizontalBoxSlot* BuySlot = Line->AddChildToHorizontalBox(BuyBox))
		{
			BuySlot->SetVerticalAlignment(VAlign_Center);
			BuySlot->SetPadding(FMargin(8.f, 0.f, 0.f, 0.f));
		}
	}

	if (UScrollBoxSlot* RowSlot = Cast<UScrollBoxSlot>(ItemList->AddChild(Row)))
	{
		RowSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 8.f));
		RowSlot->SetHorizontalAlignment(HAlign_Fill);
	}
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

void USamsaraShopWidget::HandleBuyClicked(int32 Payload)
{
	USamsaraGameInstance* GI = GetGI();
	const TArray<FName> Ids = GetItemIds();
	const int32 ItemIndex = Payload / PeriodCount;
	if (!GI || !Ids.IsValidIndex(ItemIndex))
	{
		return;
	}
	const ESamsaraRentalPeriod Period = static_cast<ESamsaraRentalPeriod>(Payload % PeriodCount);
	const FText Name = GetItemName(Ids[ItemIndex]);

	FText Error;
	if (GI->Buy(Category, Ids[ItemIndex], Period, Error))
	{
		ShowHint(FText::Format(LOCTEXT("Bought", "{0} ({1}) 구매 완료"), Name, PeriodName(Period)), false);
	}
	else
	{
		ShowHint(FText::Format(LOCTEXT("BuyFailed", "{0}: {1}"), Name, Error), true);
	}
	Refresh();
}

void USamsaraShopWidget::HandleClose(int32 /*Unused*/)
{
	OnClosed.Broadcast();
}

#undef LOCTEXT_NAMESPACE
