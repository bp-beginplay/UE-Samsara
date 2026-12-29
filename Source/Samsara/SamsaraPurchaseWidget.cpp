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
	constexpr float CharacterArtHeight = 540.f; // 16:9 그림이면 폭 960
	constexpr float InfoHeight = 226.f;
	const FLinearColor InfoCardColor(0.045f, 0.045f, 0.065f, 1.f);
	const FLinearColor InfoMuted(0.62f, 0.64f, 0.72f);
	constexpr float WeaponArtHeight = 260.f;

	FText PurchasePeriodName(int32 PeriodIndex)
	{
		return StaticEnum<ESamsaraRentalPeriod>()->GetDisplayNameTextByValue(PeriodIndex);
	}
}

void USamsaraPurchaseWidget::BuildLayout()
{
	// 화면 전체를 어둡게 덮는 배경
	UBorder* Backdrop = Make<UBorder>(TEXT("Backdrop"));
	Backdrop->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.75f));
	Backdrop->SetHorizontalAlignment(HAlign_Center);
	Backdrop->SetVerticalAlignment(VAlign_Center);
	WidgetTree->RootWidget = Backdrop;

	UBorder* Box = Make<UBorder>(TEXT("Box"));
	Box->SetBrushColor(FLinearColor(0.1f, 0.1f, 0.13f, 1.f));
	Box->SetPadding(FMargin(24.f));
	Backdrop->SetContent(Box);
	UVerticalBox* Column = Make<UVerticalBox>(TEXT("Column"));
	Box->SetContent(Column);
	auto AddLine = [Column](UWidget* Widget, float Top)
	{
		if (UVerticalBoxSlot* LineSlot = Column->AddChildToVerticalBox(Widget))
		{
			LineSlot->SetPadding(FMargin(0.f, Top, 0.f, 0.f));
			LineSlot->SetHorizontalAlignment(HAlign_Center);
		}
	};

	// 위: 전체 일러스트 (크기는 그림 비율에 맞춰 열 때 정한다)
	USizeBox* ArtSize = Make<USizeBox>(TEXT("ArtBox"));
	ArtSize->SetWidthOverride(CharacterArtHeight * 16.f / 9.f);
	ArtSize->SetHeightOverride(CharacterArtHeight);
	ArtSize->SetContent(Make<UImage>(TEXT("Art")));
	AddLine(ArtSize, 0.f);
	AddLine(Named(SamsaraUI::MakeText(WidgetTree, LOCTEXT("NamePreview", "이름"), 26, true), TEXT("NameText")), 12.f);
	// 보유 상태와 골드
	AddLine(Named(SamsaraUI::MakeText(WidgetTree, LOCTEXT("StatusPreview", "미보유  ·  보유 골드 0 (임시)"), 18, true, FLinearColor(1.f, 0.82f, 0.35f)), TEXT("StatusText")), 4.f);
	// 가운데: 캐릭터 정보 (무기는 비어 있음)
	AddLine(Make<UVerticalBox>(TEXT("CharacterInfo")), 10.f);

	// 아래: 기간별 구매 버튼 (BuyButtons 안에 열 때 만든다) + 취소
	UHorizontalBox* Periods = Make<UHorizontalBox>(TEXT("Periods"));
	Periods->AddChildToHorizontalBox(Make<UHorizontalBox>(TEXT("BuyButtons")));
	UButton* Cancel = Named(SamsaraUI::MakeButton(WidgetTree, LOCTEXT("Cancel", "취소"), 18, nullptr, USamsaraButton::StaticClass()), TEXT("CancelButton"));
	Cancel->SetBackgroundColor(FLinearColor(0.6f, 0.6f, 0.65f));
	if (UHorizontalBoxSlot* CancelSlot = Periods->AddChildToHorizontalBox(Cancel))
	{
		CancelSlot->SetPadding(FMargin(24.f, 0.f, 4.f, 0.f));
	}
	AddLine(Periods, 14.f);
}

void USamsaraPurchaseWidget::BindLayout()
{
	ArtBox = Find<USizeBox>(TEXT("ArtBox"));
	Art = Find<UImage>(TEXT("Art"));
	NameText = Find<UTextBlock>(TEXT("NameText"));
	StatusText = Find<UTextBlock>(TEXT("StatusText"));
	CharacterInfo = Find<UVerticalBox>(TEXT("CharacterInfo"));
	BuyButtons = Find<UHorizontalBox>(TEXT("BuyButtons"));
	if (USamsaraButton* Cancel = Find<USamsaraButton>(TEXT("CancelButton")))
	{
		Cancel->OnClickedWithPayload.BindUObject(this, &USamsaraPurchaseWidget::HandleCancel);
	}
}

UWidget* USamsaraPurchaseWidget::MakeCharacterInfo(const FSamsaraCharacterDef& Def, const USamsaraDeckConfig& Config)
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();

	// 제목이 달린 카드 하나를 가로로 추가한다
	auto AddCard = [this, Row](const FText& Title, float Width, bool bLast) -> UVerticalBox*
	{
		UBorder* Card = WidgetTree->ConstructWidget<UBorder>();
		Card->SetBrushColor(InfoCardColor);
		Card->SetPadding(FMargin(16.f, 12.f));
		UVerticalBox* Body = WidgetTree->ConstructWidget<UVerticalBox>();
		Card->SetContent(Body);
		Body->AddChildToVerticalBox(SamsaraUI::MakeText(WidgetTree, Title, 14, true, InfoMuted));
		USizeBox* CardSize = WidgetTree->ConstructWidget<USizeBox>();
		CardSize->SetWidthOverride(Width);
		CardSize->SetHeightOverride(InfoHeight);
		CardSize->SetContent(Card);
		if (UHorizontalBoxSlot* CardSlot = Row->AddChildToHorizontalBox(CardSize))
		{
			CardSlot->SetPadding(FMargin(0.f, 0.f, bLast ? 0.f : 12.f, 0.f));
		}
		return Body;
	};
	// 왼쪽 이름, 오른쪽 값
	auto AddPair = [this](UVerticalBox* Body, const FText& Label, const FText& Value, float Top, UTexture2D* Icon = nullptr)
	{
		UHorizontalBox* Line = WidgetTree->ConstructWidget<UHorizontalBox>();
		if (UHorizontalBoxSlot* LabelSlot = Line->AddChildToHorizontalBox(SamsaraUI::MakeText(WidgetTree, Label, 18, false, InfoMuted)))
		{
			LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			LabelSlot->SetVerticalAlignment(VAlign_Center);
			LabelSlot->SetHorizontalAlignment(HAlign_Left);
		}
		if (Icon)
		{
			UImage* Picture = WidgetTree->ConstructWidget<UImage>();
			Picture->SetBrushFromTexture(Icon);
			Picture->SetDesiredSizeOverride(FVector2D(24.f, 24.f));
			if (UHorizontalBoxSlot* IconSlot = Line->AddChildToHorizontalBox(Picture))
			{
				IconSlot->SetPadding(FMargin(0.f, 0.f, 8.f, 0.f));
				IconSlot->SetVerticalAlignment(VAlign_Center);
			}
		}
		if (UHorizontalBoxSlot* ValueSlot = Line->AddChildToHorizontalBox(SamsaraUI::MakeText(WidgetTree, Value, 20, true)))
		{
			ValueSlot->SetVerticalAlignment(VAlign_Center);
		}
		if (UVerticalBoxSlot* LineSlot = Body->AddChildToVerticalBox(Line))
		{
			LineSlot->SetPadding(FMargin(0.f, Top, 0.f, 0.f));
		}
	};

	// 스탯
	UVerticalBox* Stats = AddCard(LOCTEXT("InfoStats", "스탯 (임시)"), 230.f, false);
	AddPair(Stats, LOCTEXT("InfoHealth", "체력"), FText::AsNumber(Def.Health), 10.f);
	AddPair(Stats, LOCTEXT("InfoAttack", "공격력"), FText::AsNumber(Def.Attack), 12.f);
	AddPair(Stats, LOCTEXT("InfoDefense", "방어력"), FText::AsNumber(Def.Defense), 12.f);
	AddPair(Stats, LOCTEXT("InfoSpeed", "속도"), FText::AsNumber(Def.Speed), 12.f);

	// 속성, 시너지(특성), 무기 종류
	UVerticalBox* Traits = AddCard(LOCTEXT("InfoTraits", "속성 · 시너지"), 300.f, false);
	AddPair(Traits, LOCTEXT("InfoElement", "속성"), StaticEnum<ESamsaraElement>()->GetDisplayNameTextByValue(static_cast<int64>(Def.Element)), 10.f);
	AddPair(Traits, LOCTEXT("InfoWeapon", "무기"), USamsaraDeckConfig::GetWeaponTypeName(Def.WeaponType), 12.f);
	AddPair(Traits, LOCTEXT("InfoSynergy", "시너지"), Def.Trait, 12.f, Def.TraitIcon.LoadSynchronous());
	if (UVerticalBoxSlot* TierSlot = Traits->AddChildToVerticalBox(SamsaraUI::MakeText(WidgetTree,
		FText::Format(LOCTEXT("InfoTiers", "동 {0}명 · 은 {1}명 · 금 {2}명"), Config.BronzeCount, Config.SilverCount, Config.GoldCount), 16, false, InfoMuted)))
	{
		TierSlot->SetPadding(FMargin(0.f, 10.f, 0.f, 0.f));
		TierSlot->SetHorizontalAlignment(HAlign_Right);
	}

	// 스킬. 기획이 정해지기 전에는 임시 칸 3개
	TArray<FSamsaraSkillDef> Skills = Def.Skills;
	const bool bPlaceholder = Skills.IsEmpty();
	for (int32 Index = 0; bPlaceholder && Index < 3; ++Index)
	{
		FSamsaraSkillDef& Skill = Skills.AddDefaulted_GetRef();
		Skill.DisplayName = FText::Format(LOCTEXT("InfoSkillName", "스킬 {0}"), Index + 1);
		Skill.Description = LOCTEXT("InfoSkillDescription", "내용 미정");
	}
	UVerticalBox* SkillBody = AddCard(bPlaceholder ? LOCTEXT("InfoSkillsTemp", "스킬 (임시)") : LOCTEXT("InfoSkills", "스킬"), 406.f, true);
	for (int32 Index = 0; Index < Skills.Num(); ++Index)
	{
		if (UVerticalBoxSlot* NameSlot = SkillBody->AddChildToVerticalBox(SamsaraUI::MakeText(WidgetTree, Skills[Index].DisplayName, 18, true)))
		{
			NameSlot->SetPadding(FMargin(0.f, Index == 0 ? 8.f : 7.f, 0.f, 0.f));
			NameSlot->SetHorizontalAlignment(HAlign_Left);
		}
		UTextBlock* Description = SamsaraUI::MakeText(WidgetTree, Skills[Index].Description, 15, false, InfoMuted);
		Description->SetJustification(ETextJustify::Left);
		Description->SetAutoWrapText(true);
		SkillBody->AddChildToVerticalBox(Description);
	}
	return Row;
}

void USamsaraPurchaseWidget::Open(ESamsaraShopCategory InCategory, FName InId)
{
	const USamsaraGameInstance* GI = GetGameInstance<USamsaraGameInstance>();
	const USamsaraDeckConfig* Config = GI ? GI->GetDeckConfig() : nullptr;
	if (!Config)
	{
		return;
	}
	TakeWidget(); // 처음 열 때 틀을 찾아 둔다
	if (!ArtBox || !Art || !NameText || !StatusText || !CharacterInfo || !BuyButtons)
	{
		return;
	}
	Category = InCategory;
	ItemId = InId;

	FText Name = FText::FromName(ItemId);
	UTexture2D* Picture = nullptr;
	float ArtHeight = WeaponArtHeight;
	const FSamsaraCharacterDef* Character = nullptr;
	if (Category == ESamsaraShopCategory::Character)
	{
		if (const FSamsaraCharacterDef* Def = Config->FindCharacter(ItemId))
		{
			Character = Def;
			Name = Def->DisplayName;
			Picture = Def->Illustration.LoadSynchronous();
			if (!Picture)
			{
				Picture = Def->Icon.LoadSynchronous(); // 일러스트가 아직 없으면 얼굴 이미지
			}
			ArtHeight = CharacterArtHeight;
		}
	}
	else if (const FSamsaraWeaponDef* Def = Config->FindWeapon(ItemId))
	{
		Name = Def->DisplayName;
		Picture = Def->Icon.LoadSynchronous();
	}

	// 위: 전체 일러스트
	ArtBox->SetVisibility(Picture ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	if (Picture)
	{
		Art->SetBrushFromTexture(Picture);
		ArtBox->SetWidthOverride(ArtHeight * Picture->GetSizeX() / FMath::Max(1, Picture->GetSizeY())); // 원본 비율 그대로 (잘리지 않게)
		ArtBox->SetHeightOverride(ArtHeight);
	}
	NameText->SetText(Name);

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
	StatusText->SetText(FText::Format(LOCTEXT("StatusGold", "{0}  ·  보유 골드 {1} (임시)"), Status, FText::AsNumber(GI->GetGold())));

	// 가운데: 캐릭터 정보
	CharacterInfo->ClearChildren();
	CharacterInfo->SetVisibility(Character ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	if (Character)
	{
		CharacterInfo->AddChildToVerticalBox(MakeCharacterInfo(*Character, *Config));
	}

	// 아래: 기간별 구매 버튼 (팔지 않는 기간은 없음)
	BuyButtons->ClearChildren();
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
		if (UHorizontalBoxSlot* BuySlot = BuyButtons->AddChildToHorizontalBox(Buy))
		{
			BuySlot->SetPadding(FMargin(4.f, 0.f));
		}
	}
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
