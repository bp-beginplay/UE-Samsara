#include "SamsaraPurchaseWidget.h"
#include "SamsaraButton.h"
#include "SamsaraGameInstance.h"
#include "SamsaraUIStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"

#define LOCTEXT_NAMESPACE "SamsaraPurchase"

namespace
{
	constexpr float CharacterArtHeight = 660.f;
	constexpr float WeaponArtHeight = 260.f;

	FText PurchasePeriodName(int32 PeriodIndex)
	{
		return StaticEnum<ESamsaraRentalPeriod>()->GetDisplayNameTextByValue(PeriodIndex);
	}
}

TSharedRef<SWidget> USamsaraPurchaseWidget::RebuildWidget()
{
	EnsureRoot();
	return Super::RebuildWidget();
}

void USamsaraPurchaseWidget::EnsureRoot()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}
	if (!WidgetTree->RootWidget)
	{
		Backdrop = WidgetTree->ConstructWidget<UBorder>();
		Backdrop->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.75f));
		Backdrop->SetHorizontalAlignment(HAlign_Center);
		Backdrop->SetVerticalAlignment(VAlign_Center);
		WidgetTree->RootWidget = Backdrop;
	}
}

void USamsaraPurchaseWidget::Open(ESamsaraShopCategory InCategory, FName InId)
{
	const USamsaraGameInstance* GI = GetGameInstance<USamsaraGameInstance>();
	const USamsaraDeckConfig* Config = GI ? GI->GetDeckConfig() : nullptr;
	if (!Config)
	{
		return;
	}
	EnsureRoot();
	Category = InCategory;
	ItemId = InId;

	FText Name = FText::FromName(ItemId);
	UTexture2D* Art = nullptr;
	float ArtHeight = WeaponArtHeight;
	if (Category == ESamsaraShopCategory::Character)
	{
		if (const FSamsaraCharacterDef* Def = Config->FindCharacter(ItemId))
		{
			Name = Def->DisplayName;
			Art = Def->Illustration.LoadSynchronous();
			if (!Art)
			{
				Art = Def->Icon.LoadSynchronous(); // 일러스트가 아직 없으면 얼굴 이미지
			}
			ArtHeight = CharacterArtHeight;
		}
	}
	else if (const FSamsaraWeaponDef* Def = Config->FindWeapon(ItemId))
	{
		Name = Def->DisplayName;
		Art = Def->Icon.LoadSynchronous();
	}

	UBorder* Box = WidgetTree->ConstructWidget<UBorder>();
	Box->SetBrushColor(FLinearColor(0.1f, 0.1f, 0.13f, 1.f));
	Box->SetPadding(FMargin(24.f));
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	Box->SetContent(Column);
	auto AddLine = [Column](UWidget* Widget, float Top)
	{
		if (UVerticalBoxSlot* LineSlot = Column->AddChildToVerticalBox(Widget))
		{
			LineSlot->SetPadding(FMargin(0.f, Top, 0.f, 0.f));
			LineSlot->SetHorizontalAlignment(HAlign_Center);
		}
	};

	// 위: 전체 일러스트
	if (Art)
	{
		UImage* Picture = WidgetTree->ConstructWidget<UImage>();
		Picture->SetBrushFromTexture(Art);
		USizeBox* ArtBox = WidgetTree->ConstructWidget<USizeBox>();
		ArtBox->SetWidthOverride(ArtHeight * Art->GetSizeX() / FMath::Max(1, Art->GetSizeY())); // 원본 비율 그대로 (잘리지 않게)
		ArtBox->SetHeightOverride(ArtHeight);
		ArtBox->SetContent(Picture);
		AddLine(ArtBox, 0.f);
	}
	AddLine(SamsaraUI::MakeText(WidgetTree, Name, 26, true), 12.f);

	// 보유 상태와 골드
	FDateTime Until;
	const bool bOwned = GI->GetOwnedUntil(Category, ItemId, Until);
	const bool bPermanent = bOwned && Until == FDateTime::MaxValue();
	FText Status = LOCTEXT("NotOwned", "미보유");
	if (bPermanent)
	{
		Status = LOCTEXT("Permanent", "보유: 영구");
	}
	else if (bOwned)
	{
		const FTimespan Left = Until - FDateTime::UtcNow();
		Status = FText::Format(LOCTEXT("Left", "보유: {0}일 {1}시간 남음"), Left.GetDays(), Left.GetHours());
	}
	AddLine(SamsaraUI::MakeText(WidgetTree, FText::Format(LOCTEXT("StatusGold", "{0}  ·  보유 골드 {1} (임시)"), Status, FText::AsNumber(GI->GetGold())),
		18, true, FLinearColor(1.f, 0.82f, 0.35f)), 4.f);

	// 아래: 기간별 구매 버튼 (팔지 않는 기간은 없음)
	UHorizontalBox* Periods = WidgetTree->ConstructWidget<UHorizontalBox>();
	for (int32 PeriodIndex = 0; PeriodIndex <= static_cast<int32>(ESamsaraRentalPeriod::Permanent); ++PeriodIndex)
	{
		const int32 Price = Config->GetPrice(Category, static_cast<ESamsaraRentalPeriod>(PeriodIndex));
		if (Price < 0)
		{
			continue;
		}
		USamsaraButton* Buy = Cast<USamsaraButton>(SamsaraUI::MakeButton(WidgetTree,
			FText::Format(LOCTEXT("Period", "{0}\n{1} 골드"), PurchasePeriodName(PeriodIndex), FText::AsNumber(Price)), 16, nullptr, USamsaraButton::StaticClass()));
		Buy->Payload = PeriodIndex;
		Buy->OnClickedWithPayload.BindUObject(this, &USamsaraPurchaseWidget::HandleBuy);
		// 영구 보유 중이거나 골드가 모자라면 비활성
		const bool bCanBuy = !bPermanent && GI->GetGold() >= Price;
		Buy->SetIsEnabled(bCanBuy);
		Buy->SetRenderOpacity(bCanBuy ? 1.f : 0.8f); // 비활성 버튼도 가격은 읽히게
		if (UHorizontalBoxSlot* BuySlot = Periods->AddChildToHorizontalBox(Buy))
		{
			BuySlot->SetPadding(FMargin(4.f, 0.f));
		}
	}
	AddLine(Periods, 14.f);

	USamsaraButton* Cancel = Cast<USamsaraButton>(SamsaraUI::MakeButton(WidgetTree, LOCTEXT("Cancel", "취소"), 18, nullptr, USamsaraButton::StaticClass()));
	Cancel->SetBackgroundColor(FLinearColor(0.6f, 0.6f, 0.65f));
	Cancel->OnClickedWithPayload.BindUObject(this, &USamsaraPurchaseWidget::HandleCancel);
	AddLine(Cancel, 14.f);

	Backdrop->SetContent(Box);
	SetVisibility(ESlateVisibility::Visible);
}

void USamsaraPurchaseWidget::Close()
{
	SetVisibility(ESlateVisibility::Collapsed);
}

void USamsaraPurchaseWidget::HandleBuy(int32 PeriodIndex)
{
	USamsaraGameInstance* GI = GetGameInstance<USamsaraGameInstance>();
	if (!GI)
	{
		return;
	}
	FText Message;
	const bool bBought = GI->Buy(Category, ItemId, static_cast<ESamsaraRentalPeriod>(PeriodIndex), Message);
	if (bBought)
	{
		Message = FText::Format(LOCTEXT("Done", "구매 완료 ({0})"), PurchasePeriodName(PeriodIndex));
	}
	Close();
	OnFinished.ExecuteIfBound(bBought, Message);
}

void USamsaraPurchaseWidget::HandleCancel(int32 /*Unused*/)
{
	Close();
}

#undef LOCTEXT_NAMESPACE
