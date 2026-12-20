#include "SamsaraDeckEditWidget.h"
#include "SamsaraButton.h"
#include "SamsaraGameInstance.h"
#include "SamsaraUIStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/SizeBox.h"
#include "Components/Image.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Engine/Texture2D.h"
#include "Components/ScaleBox.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WrapBox.h"
#include "Components/WrapBoxSlot.h"

#define LOCTEXT_NAMESPACE "SamsaraDeckEdit"

namespace
{
	const FLinearColor PanelColor(0.06f, 0.06f, 0.08f, 0.92f);
	const FLinearColor MutedText(0.65f, 0.65f, 0.7f);

	FLinearColor TierColor(ESamsaraSynergyTier Tier)
	{
		switch (Tier)
		{
		case ESamsaraSynergyTier::Gold:   return FLinearColor(1.0f, 0.78f, 0.2f);
		case ESamsaraSynergyTier::Silver: return FLinearColor(0.8f, 0.82f, 0.88f);
		case ESamsaraSynergyTier::Bronze: return FLinearColor(0.8f, 0.5f, 0.25f);
		default:                          return FLinearColor(0.3f, 0.3f, 0.33f);
		}
	}

	FText TierName(ESamsaraSynergyTier Tier)
	{
		switch (Tier)
		{
		case ESamsaraSynergyTier::Gold:   return LOCTEXT("Gold", "금");
		case ESamsaraSynergyTier::Silver: return LOCTEXT("Silver", "은");
		case ESamsaraSynergyTier::Bronze: return LOCTEXT("Bronze", "동");
		default:                          return FText::GetEmpty();
		}
	}
}

USamsaraGameInstance* USamsaraDeckEditWidget::GetGI() const
{
	return GetGameInstance<USamsaraGameInstance>();
}

USamsaraDeckConfig* USamsaraDeckEditWidget::GetConfig() const
{
	const USamsaraGameInstance* GI = GetGI();
	return GI ? GI->GetDeckConfig() : nullptr;
}

TSharedRef<SWidget> USamsaraDeckEditWidget::RebuildWidget()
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

UScrollBox* USamsaraDeckEditWidget::AddPanel(UCanvasPanel* Root, const FText& Title, const FAnchors& Anchors)
{
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>();
	Panel->SetBrushColor(PanelColor);
	Panel->SetPadding(FMargin(12.f));
	if (UCanvasPanelSlot* PanelSlot = Root->AddChildToCanvas(Panel))
	{
		PanelSlot->SetAnchors(Anchors);
		PanelSlot->SetOffsets(FMargin(0.f));
	}

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	Panel->SetContent(Column);

	UTextBlock* Header = SamsaraUI::MakeText(WidgetTree, Title, 16, true, MutedText);
	Header->SetJustification(ETextJustify::Left);
	if (UVerticalBoxSlot* HeaderSlot = Column->AddChildToVerticalBox(Header))
	{
		HeaderSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 8.f));
	}

	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>();
	if (UVerticalBoxSlot* ScrollSlot = Column->AddChildToVerticalBox(Scroll))
	{
		ScrollSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	return Scroll;
}

void USamsaraDeckEditWidget::BuildLayout()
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

	// 제목 + 닫기
	UTextBlock* Title = SamsaraUI::MakeText(WidgetTree, LOCTEXT("Title", "덱 편성"), 28, true);
	if (UCanvasPanelSlot* TitleSlot = Root->AddChildToCanvas(Title))
	{
		TitleSlot->SetAnchors(FAnchors(0.03f, 0.04f));
		TitleSlot->SetAutoSize(true);
	}

	USamsaraButton* Close = Cast<USamsaraButton>(SamsaraUI::MakeButton(WidgetTree, LOCTEXT("Close", "닫기"), 18, nullptr, USamsaraButton::StaticClass()));
	Close->OnClickedWithPayload.BindUObject(this, &USamsaraDeckEditWidget::HandleClose);
	if (UCanvasPanelSlot* CloseSlot = Root->AddChildToCanvas(Close))
	{
		CloseSlot->SetAnchors(FAnchors(0.97f, 0.04f));
		CloseSlot->SetAlignment(FVector2D(1.f, 0.f));
		CloseSlot->SetAutoSize(true);
	}

	// 상단: 덱 버튼, 덱 추가 (가로로 나열)
	UBorder* DeckPanel = WidgetTree->ConstructWidget<UBorder>();
	DeckPanel->SetBrushColor(PanelColor);
	DeckPanel->SetPadding(FMargin(10.f, 6.f));
	DeckPanel->SetVerticalAlignment(VAlign_Center);
	if (UCanvasPanelSlot* DeckPanelSlot = Root->AddChildToCanvas(DeckPanel))
	{
		DeckPanelSlot->SetAnchors(FAnchors(0.03f, 0.11f, 0.63f, 0.17f));
		DeckPanelSlot->SetOffsets(FMargin(0.f));
	}
	DeckList = WidgetTree->ConstructWidget<UScrollBox>();
	DeckList->SetOrientation(Orient_Horizontal);
	DeckPanel->SetContent(DeckList);

	// 좌측: 선택한 칸 캐릭터의 설명과 스탯
	CharacterInfo = AddPanel(Root, LOCTEXT("CharacterInfo", "캐릭터 설명"), FAnchors(0.03f, 0.19f, 0.24f, 0.92f));

	// 가운데 상단: 시너지
	UBorder* SynergyPanel = WidgetTree->ConstructWidget<UBorder>();
	SynergyPanel->SetBrushColor(PanelColor);
	SynergyPanel->SetPadding(FMargin(12.f, 8.f));
	SynergyPanel->SetHorizontalAlignment(HAlign_Fill);
	SynergyPanel->SetVerticalAlignment(VAlign_Center);
	if (UCanvasPanelSlot* SynergySlot = Root->AddChildToCanvas(SynergyPanel))
	{
		SynergySlot->SetAnchors(FAnchors(0.26f, 0.19f, 0.63f, 0.27f));
		SynergySlot->SetOffsets(FMargin(0.f));
	}
	SynergyBox = WidgetTree->ConstructWidget<UWrapBox>();
	SynergyBox->SetInnerSlotPadding(FVector2D(8.f, 8.f));
	SynergyPanel->SetContent(SynergyBox);

	// 가운데: 편성 칸 6개 (3 x 2)
	UBorder* SlotPanel = WidgetTree->ConstructWidget<UBorder>();
	SlotPanel->SetBrushColor(PanelColor);
	SlotPanel->SetPadding(FMargin(12.f));
	if (UCanvasPanelSlot* SlotPanelSlot = Root->AddChildToCanvas(SlotPanel))
	{
		SlotPanelSlot->SetAnchors(FAnchors(0.26f, 0.29f, 0.63f, 0.86f));
		SlotPanelSlot->SetOffsets(FMargin(0.f));
	}
	SlotGrid = WidgetTree->ConstructWidget<UUniformGridPanel>();
	SlotGrid->SetSlotPadding(FMargin(8.f));
	SlotPanel->SetContent(SlotGrid);

	// 안내 문구
	HintText = SamsaraUI::MakeText(WidgetTree, LOCTEXT("Hint", "칸을 고른 뒤 오른쪽에서 캐릭터나 장비를 누르세요."), 16, false, MutedText);
	if (UCanvasPanelSlot* HintSlot = Root->AddChildToCanvas(HintText))
	{
		HintSlot->SetAnchors(FAnchors(0.445f, 0.89f));
		HintSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		HintSlot->SetAutoSize(true);
	}

	// 우측 상단: 캐릭터 리스트 / 우측 하단: 장비 리스트
	// 구매 창 (맨 위에 겹친다. 평소에는 숨김)
	PurchasePopup = WidgetTree->ConstructWidget<UBorder>();
	PurchasePopup->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.65f));
	PurchasePopup->SetHorizontalAlignment(HAlign_Center);
	PurchasePopup->SetVerticalAlignment(VAlign_Center);
	PurchasePopup->SetVisibility(ESlateVisibility::Collapsed);

	CharacterList = AddPanel(Root, LOCTEXT("Characters", "캐릭터 리스트"), FAnchors(0.65f, 0.11f, 0.97f, 0.51f));
	WeaponList = AddPanel(Root, LOCTEXT("Weapons", "장비 리스트"), FAnchors(0.65f, 0.53f, 0.97f, 0.92f));

	if (const USamsaraDeckConfig* Config = GetConfig())
	{
		WeaponCountTexts.Reset();

		// 캐릭터: 같은 특성(시너지)끼리 묶는다. 묶음 순서는 캐릭터 목록에 처음 나온 순서.
		TArray<FString> TraitOrder;
		TMap<FString, TArray<int32>> TraitMembers;
		for (int32 Index = 0; Index < Config->Characters.Num(); ++Index)
		{
			const FString Key = Config->Characters[Index].Trait.ToString();
			if (!TraitMembers.Contains(Key))
			{
				TraitOrder.Add(Key);
			}
			TraitMembers.FindOrAdd(Key).Add(Index);
		}
		for (const FString& Key : TraitOrder)
		{
			const TArray<int32>& Members = TraitMembers[Key];
			TArray<FText> Labels;
			TArray<TSoftObjectPtr<UTexture2D>> Icons;
			for (int32 Index : Members)
			{
				Labels.Add(Config->Characters[Index].DisplayName);
				Icons.Add(Config->Characters[Index].Icon);
			}
			AddSquareGroup(CharacterList, Config->Characters[Members[0]].Trait, Members, Labels, Icons, TArray<int32>(),
				&USamsaraDeckEditWidget::HandleCharacterClicked, CharacterButtons, Config->Characters[Members[0]].TraitIcon.LoadSynchronous());
		}

		// 장비: 무기 종류별로 묶는다 (도검, 원거리, 둔기, 신기, 방어구 순)
		const UEnum* TypeEnum = StaticEnum<ESamsaraWeaponType>();
		for (int32 TypeIndex = 0; TypeIndex < TypeEnum->NumEnums() - 1; ++TypeIndex)
		{
			const ESamsaraWeaponType Type = static_cast<ESamsaraWeaponType>(TypeEnum->GetValueByIndex(TypeIndex));
			TArray<int32> Members;
			TArray<FText> Labels;
			TArray<TSoftObjectPtr<UTexture2D>> Icons;
			TArray<int32> Counts;
			for (int32 Index = 0; Index < Config->Weapons.Num(); ++Index)
			{
				if (Config->Weapons[Index].Type == Type)
				{
					Members.Add(Index);
					Labels.Add(MakeWeaponTooltip(Config->Weapons[Index]));
					Icons.Add(Config->Weapons[Index].Icon);
					Counts.Add(Config->Weapons[Index].Count);
				}
			}
			if (!Members.IsEmpty())
			{
				AddSquareGroup(WeaponList, USamsaraDeckConfig::GetWeaponTypeName(Type), Members, Labels, Icons, Counts,
					&USamsaraDeckEditWidget::HandleWeaponClicked, WeaponButtons);
			}
		}
	}

	// 구매 창은 가장 나중에 넣어 다른 패널 위에 그려지게
	if (UCanvasPanelSlot* PopupSlot = Root->AddChildToCanvas(PurchasePopup))
	{
		PopupSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		PopupSlot->SetOffsets(FMargin(0.f));
	}
}

void USamsaraDeckEditWidget::AddSquareGroup(UScrollBox* List, const FText& Title, const TArray<int32>& Payloads,
	const TArray<FText>& Labels, const TArray<TSoftObjectPtr<UTexture2D>>& Icons, const TArray<int32>& Counts, void (USamsaraDeckEditWidget::*Handler)(int32), TArray<TObjectPtr<USamsaraButton>>& OutButtons,
	UTexture2D* TitleIcon)
{
	constexpr int32 Columns = 6;
	constexpr float ButtonSize = 64.f;

	// 묶음 제목: 이름 (개수)
	UTextBlock* GroupHeader = SamsaraUI::MakeText(WidgetTree,
		FText::Format(LOCTEXT("SquareGroup", "{0}  ({1})"), Title, Payloads.Num()),
		14, true, FLinearColor(1.f, 0.85f, 0.5f));
	GroupHeader->SetJustification(ETextJustify::Left);

	// 아이콘이 있으면 제목 왼쪽에 (캐릭터 리스트: 특성 아이콘)
	UHorizontalBox* HeaderRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	if (TitleIcon)
	{
		UImage* HeaderIcon = WidgetTree->ConstructWidget<UImage>();
		HeaderIcon->SetBrushFromTexture(TitleIcon);
		HeaderIcon->SetDesiredSizeOverride(FVector2D(20.f, 20.f));
		if (UHorizontalBoxSlot* IconSlot = HeaderRow->AddChildToHorizontalBox(HeaderIcon))
		{
			IconSlot->SetVerticalAlignment(VAlign_Center);
			IconSlot->SetPadding(FMargin(0.f, 0.f, 6.f, 0.f));
		}
	}
	if (UHorizontalBoxSlot* TextSlot = HeaderRow->AddChildToHorizontalBox(GroupHeader))
	{
		TextSlot->SetVerticalAlignment(VAlign_Center);
	}
	if (UScrollBoxSlot* HeaderSlot = Cast<UScrollBoxSlot>(List->AddChild(HeaderRow)))
	{
		HeaderSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 4.f));
	}

	// 고정 크기 정사각형 6열을 패널 폭에 맞춰 통째로 확대/축소한다
	UUniformGridPanel* Grid = WidgetTree->ConstructWidget<UUniformGridPanel>();
	Grid->SetSlotPadding(FMargin(3.f));
	UScaleBox* FitWidth = WidgetTree->ConstructWidget<UScaleBox>();
	FitWidth->SetStretch(EStretch::ScaleToFitX);
	FitWidth->SetStretchDirection(EStretchDirection::Both);
	FitWidth->SetContent(Grid);
	if (UScrollBoxSlot* GridSlot = Cast<UScrollBoxSlot>(List->AddChild(FitWidth)))
	{
		GridSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
		GridSlot->SetHorizontalAlignment(HAlign_Fill);
	}

	for (int32 Order = 0; Order < Payloads.Num(); ++Order)
	{
		UTextBlock* Label = nullptr;
		USamsaraButton* Button = Cast<USamsaraButton>(SamsaraUI::MakeButton(WidgetTree, Labels[Order], 12, &Label, USamsaraButton::StaticClass()));
		Button->Payload = Payloads[Order];
		Button->OnClickedWithPayload.BindUObject(this, Handler);
		Button->SetToolTipText(Labels[Order]);
		if (UTexture2D* Texture = Icons.IsValidIndex(Order) ? Icons[Order].LoadSynchronous() : nullptr)
		{
			// 이미지가 있으면 글자 대신 이미지를 버튼 가득 채운다. 테두리 3px로 선택 강조가 보인다.
			UImage* Picture = WidgetTree->ConstructWidget<UImage>();
			Picture->SetBrushFromTexture(Texture);
			Button->SetContent(Picture);

			// 기본 버튼 스타일의 좌우 여백(12px)을 없애 이미지가 정사각형을 유지하게 한다
			FButtonStyle Style = Button->GetStyle();
			Style.SetNormalPadding(FMargin(0.f));
			Style.SetPressedPadding(FMargin(0.f));
			Button->SetStyle(Style);
			if (UButtonSlot* PictureSlot = Cast<UButtonSlot>(Picture->Slot))
			{
				PictureSlot->SetPadding(FMargin(3.f));
				PictureSlot->SetHorizontalAlignment(HAlign_Fill);
				PictureSlot->SetVerticalAlignment(VAlign_Fill);
			}
		}
		else
		{
			if (UButtonSlot* LabelSlot = Cast<UButtonSlot>(Label->Slot))
			{
				LabelSlot->SetPadding(FMargin(2.f));
			}
			Label->SetAutoWrapText(true);
		}

		USizeBox* Square = WidgetTree->ConstructWidget<USizeBox>();
		Square->SetWidthOverride(ButtonSize);
		Square->SetHeightOverride(ButtonSize);
		if (Counts.IsValidIndex(Order))
		{
			// 버튼 좌측 상단에 개수를 겹쳐 표시 (클릭은 버튼으로 통과)
			UOverlay* Stack = WidgetTree->ConstructWidget<UOverlay>();
			if (UOverlaySlot* ButtonSlot = Stack->AddChildToOverlay(Button))
			{
				ButtonSlot->SetHorizontalAlignment(HAlign_Fill);
				ButtonSlot->SetVerticalAlignment(VAlign_Fill);
			}
			UTextBlock* CountText = SamsaraUI::MakeText(WidgetTree, FText::AsNumber(Counts[Order]), 14, true, FLinearColor::White);
			CountText->SetShadowOffset(FVector2D(1.f, 1.f));
			CountText->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.9f));
			CountText->SetVisibility(ESlateVisibility::HitTestInvisible);
			WeaponCountTexts.Add(Payloads[Order], CountText);
			if (UOverlaySlot* CountSlot = Stack->AddChildToOverlay(CountText))
			{
				CountSlot->SetHorizontalAlignment(HAlign_Left);
				CountSlot->SetVerticalAlignment(VAlign_Top);
				CountSlot->SetPadding(FMargin(6.f, 3.f, 0.f, 0.f));
			}
			Square->SetContent(Stack);
		}
		else
		{
			Square->SetContent(Button);
		}

		Grid->AddChildToUniformGrid(Square, Order / Columns, Order % Columns);
		OutButtons.Add(Button);
	}

	// 6개보다 적어도 칸 크기가 같도록 빈 칸으로 첫 줄을 채운다
	for (int32 Column = Payloads.Num(); Column < Columns; ++Column)
	{
		USizeBox* Spacer = WidgetTree->ConstructWidget<USizeBox>();
		Spacer->SetWidthOverride(ButtonSize);
		Spacer->SetHeightOverride(ButtonSize);
		Grid->AddChildToUniformGrid(Spacer, 0, Column);
	}
}

void USamsaraDeckEditWidget::Refresh()
{
	RefreshDeckList();
	RefreshSlots();
	RefreshSynergy();
	RefreshLists();
	RefreshCharacterInfo();
}

void USamsaraDeckEditWidget::RefreshCharacterInfo()
{
	const USamsaraGameInstance* GI = GetGI();
	const USamsaraDeckConfig* Config = GetConfig();
	const FSamsaraDeck* Deck = GI ? GI->GetSelectedDeck() : nullptr;
	if (!CharacterInfo)
	{
		return;
	}
	CharacterInfo->ClearChildren();

	auto AddRow = [this](UWidget* Widget, float Top)
	{
		if (UScrollBoxSlot* RowSlot = Cast<UScrollBoxSlot>(CharacterInfo->AddChild(Widget)))
		{
			RowSlot->SetPadding(FMargin(0.f, Top, 0.f, 0.f));
			RowSlot->SetHorizontalAlignment(HAlign_Fill);
		}
	};

	const FSamsaraDeckSlot* Selected = (Deck && Deck->Slots.IsValidIndex(SelectedSlot)) ? &Deck->Slots[SelectedSlot] : nullptr;
	const FSamsaraCharacterDef* Character = (Config && Selected) ? Config->FindCharacter(Selected->CharacterId) : nullptr;
	if (!Character)
	{
		UTextBlock* Empty = SamsaraUI::MakeText(WidgetTree, LOCTEXT("InfoEmpty", "캐릭터가 있는 칸을 고르면 설명과 스탯이 나옵니다."), 18, false, MutedText);
		Empty->SetAutoWrapText(true);
		Empty->SetJustification(ETextJustify::Left);
		AddRow(Empty, 0.f);
		return;
	}

	// 이미지 (정사각형)
	if (UTexture2D* Portrait = Character->Icon.LoadSynchronous())
	{
		UImage* Picture = WidgetTree->ConstructWidget<UImage>();
		Picture->SetBrushFromTexture(Portrait);
		USizeBox* Square = WidgetTree->ConstructWidget<USizeBox>();
		Square->SetWidthOverride(220.f);
		Square->SetHeightOverride(220.f);
		Square->SetContent(Picture);
		if (UScrollBoxSlot* PictureSlot = Cast<UScrollBoxSlot>(CharacterInfo->AddChild(Square)))
		{
			PictureSlot->SetHorizontalAlignment(HAlign_Center);
		}
	}

	// 이름
	UTextBlock* Name = SamsaraUI::MakeText(WidgetTree, Character->DisplayName, 26, true);
	Name->SetJustification(ETextJustify::Left);
	AddRow(Name, 8.f);

	// 특성 (아이콘 + 이름), 장착 가능 무기 종류
	UHorizontalBox* TraitRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	if (UTexture2D* TraitTexture = Character->TraitIcon.LoadSynchronous())
	{
		UImage* TraitImage = WidgetTree->ConstructWidget<UImage>();
		TraitImage->SetBrushFromTexture(TraitTexture);
		TraitImage->SetDesiredSizeOverride(FVector2D(24.f, 24.f));
		if (UHorizontalBoxSlot* IconSlot = TraitRow->AddChildToHorizontalBox(TraitImage))
		{
			IconSlot->SetVerticalAlignment(VAlign_Center);
			IconSlot->SetPadding(FMargin(0.f, 0.f, 6.f, 0.f));
		}
	}
	if (UHorizontalBoxSlot* TraitTextSlot = TraitRow->AddChildToHorizontalBox(SamsaraUI::MakeText(WidgetTree, Character->Trait, 18, false, MutedText)))
	{
		TraitTextSlot->SetVerticalAlignment(VAlign_Center);
	}
	AddRow(TraitRow, 4.f);

	UTextBlock* WeaponType = SamsaraUI::MakeText(WidgetTree,
		FText::Format(LOCTEXT("InfoWeaponType", "무기: {0}"), USamsaraDeckConfig::GetWeaponTypeName(Character->WeaponType)), 18, false, MutedText);
	WeaponType->SetJustification(ETextJustify::Left);
	AddRow(WeaponType, 2.f);

	// 보유하지 않은 캐릭터면 구매 버튼
	if (!GI->IsOwned(ESamsaraShopCategory::Character, Character->Id))
	{
		USamsaraButton* Buy = Cast<USamsaraButton>(SamsaraUI::MakeButton(WidgetTree, LOCTEXT("BuyCharacter", "미보유 - 구매"), 18, nullptr, USamsaraButton::StaticClass()));
		Buy->SetBackgroundColor(FLinearColor(1.f, 0.75f, 0.25f));
		Buy->OnClickedWithPayload.BindUObject(this, &USamsaraDeckEditWidget::HandleBuySlotCharacter);
		AddRow(Buy, 8.f);
	}

	// 장착 무기 (설명은 스탯 아래 "장착 무기" 칸에)
	const FSamsaraWeaponDef* Weapon = Config->FindWeapon(Selected->WeaponId);

	// 설명 (있을 때만)
	if (!Character->Description.IsEmpty())
	{
		UTextBlock* Description = SamsaraUI::MakeText(WidgetTree, Character->Description, 17, false);
		Description->SetAutoWrapText(true);
		Description->SetJustification(ETextJustify::Left);
		AddRow(Description, 10.f);
	}

	// 스탯: 이름은 왼쪽, 오른쪽에 최종 값(캐릭터 + 무기)과 무기로 바뀐 만큼
	struct FStatLine { FText Name; int32 Base; int32 Bonus; };
	const FStatLine Stats[] = {
		{ LOCTEXT("StatHealth", "체력"), Character->Health, Weapon ? Weapon->BonusHealth : 0 },
		{ LOCTEXT("StatAttack", "공격력"), Character->Attack, Weapon ? Weapon->BonusAttack : 0 },
		{ LOCTEXT("StatDefense", "방어력"), Character->Defense, Weapon ? Weapon->BonusDefense : 0 },
		{ LOCTEXT("StatSpeed", "속도"), Character->Speed, Weapon ? Weapon->BonusSpeed : 0 },
	};
	bool bFirst = true;
	for (const FStatLine& Stat : Stats)
	{
		UBorder* Row = WidgetTree->ConstructWidget<UBorder>();
		Row->SetBrushColor(FLinearColor(1.f, 1.f, 1.f, 0.05f));
		Row->SetPadding(FMargin(12.f, 7.f));
		UHorizontalBox* Line = WidgetTree->ConstructWidget<UHorizontalBox>();
		Row->SetContent(Line);
		UTextBlock* Label = SamsaraUI::MakeText(WidgetTree, Stat.Name, 20, false, MutedText);
		if (UHorizontalBoxSlot* LabelSlot = Line->AddChildToHorizontalBox(Label))
		{
			LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			LabelSlot->SetHorizontalAlignment(HAlign_Left);
		}
		// 최종 값(증감량). 무기로 오른 값은 초록, 내린 값은 빨강
		const FLinearColor ChangeColor = Stat.Bonus > 0 ? FLinearColor(0.4f, 0.9f, 0.45f) : (Stat.Bonus < 0 ? FLinearColor(1.f, 0.45f, 0.4f) : FLinearColor::White);
		UTextBlock* Value = SamsaraUI::MakeText(WidgetTree, FText::AsNumber(Stat.Base + Stat.Bonus), 20, true, ChangeColor);
		if (UHorizontalBoxSlot* ValueSlot = Line->AddChildToHorizontalBox(Value))
		{
			ValueSlot->SetVerticalAlignment(VAlign_Center);
		}
		if (Stat.Bonus != 0)
		{
			const FText BonusText = FText::Format(LOCTEXT("StatBonus", "({0}{1})"), FText::FromString(Stat.Bonus > 0 ? TEXT("+") : TEXT("")), FText::AsNumber(Stat.Bonus));
			UTextBlock* Bonus = SamsaraUI::MakeText(WidgetTree, BonusText, 20, true, ChangeColor);
			if (UHorizontalBoxSlot* BonusSlot = Line->AddChildToHorizontalBox(Bonus))
			{
				BonusSlot->SetVerticalAlignment(VAlign_Center);
			}
		}
		AddRow(Row, bFirst ? 16.f : 6.f);
		bFirst = false;
	}

	// 장착 무기 설명: 무기 이미지 + 이름, 종류, 스탯 변화, 설명
	UTextBlock* WeaponHeader = SamsaraUI::MakeText(WidgetTree, LOCTEXT("InfoWeaponHeader", "장착 무기"), 18, true, MutedText);
	WeaponHeader->SetJustification(ETextJustify::Left);
	AddRow(WeaponHeader, 18.f);
	if (!Weapon)
	{
		UTextBlock* None = SamsaraUI::MakeText(WidgetTree, LOCTEXT("InfoNoWeapon", "없음"), 18, false, MutedText);
		None->SetJustification(ETextJustify::Left);
		AddRow(None, 4.f);
		return;
	}

	UBorder* WeaponCard = WidgetTree->ConstructWidget<UBorder>();
	WeaponCard->SetBrushColor(FLinearColor(1.f, 1.f, 1.f, 0.05f));
	WeaponCard->SetPadding(FMargin(10.f));
	UHorizontalBox* WeaponRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	WeaponCard->SetContent(WeaponRow);
	if (UTexture2D* WeaponIcon = Weapon->Icon.LoadSynchronous())
	{
		UImage* WeaponPicture = WidgetTree->ConstructWidget<UImage>();
		WeaponPicture->SetBrushFromTexture(WeaponIcon);
		USizeBox* IconBox = WidgetTree->ConstructWidget<USizeBox>();
		IconBox->SetWidthOverride(64.f);
		IconBox->SetHeightOverride(64.f);
		IconBox->SetContent(WeaponPicture);
		if (UHorizontalBoxSlot* IconSlot = WeaponRow->AddChildToHorizontalBox(IconBox))
		{
			IconSlot->SetVerticalAlignment(VAlign_Top);
			IconSlot->SetPadding(FMargin(0.f, 0.f, 10.f, 0.f));
		}
	}
	UVerticalBox* WeaponText = WidgetTree->ConstructWidget<UVerticalBox>();
	if (UHorizontalBoxSlot* TextSlot = WeaponRow->AddChildToHorizontalBox(WeaponText))
	{
		TextSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	auto AddWeaponLine = [this, WeaponText](const FText& Text, int32 Size, bool bBold, const FLinearColor& Color)
	{
		UTextBlock* Line = SamsaraUI::MakeText(WidgetTree, Text, Size, bBold, Color);
		Line->SetJustification(ETextJustify::Left);
		Line->SetAutoWrapText(true);
		WeaponText->AddChildToVerticalBox(Line);
	};
	AddWeaponLine(Weapon->DisplayName, 20, true, FLinearColor::White);
	AddWeaponLine(FText::Format(LOCTEXT("InfoWeaponKind", "종류: {0}"), USamsaraDeckConfig::GetWeaponTypeName(Weapon->Type)), 16, false, MutedText);

	// 스탯 변화 (예: 공격력 +6, 속도 -2)
	TArray<FString> Changes;
	auto AddChange = [&Changes](const TCHAR* Name, int32 Bonus)
	{
		if (Bonus != 0)
		{
			Changes.Add(FString::Printf(TEXT("%s %s%d"), Name, Bonus > 0 ? TEXT("+") : TEXT(""), Bonus));
		}
	};
	AddChange(TEXT("체력"), Weapon->BonusHealth);
	AddChange(TEXT("공격력"), Weapon->BonusAttack);
	AddChange(TEXT("방어력"), Weapon->BonusDefense);
	AddChange(TEXT("속도"), Weapon->BonusSpeed);
	AddWeaponLine(Changes.IsEmpty() ? LOCTEXT("InfoWeaponNoChange", "스탯 변화 없음") : FText::FromString(FString::Join(Changes, TEXT(", "))),
		16, true, FLinearColor(0.4f, 0.9f, 0.45f));

	if (!Weapon->Description.IsEmpty())
	{
		AddWeaponLine(Weapon->Description, 16, false, FLinearColor::White);
	}
	AddRow(WeaponCard, 4.f);

	// 보유하지 않은 무기면 구매 버튼
	if (!GI->IsOwned(ESamsaraShopCategory::Weapon, Weapon->Id))
	{
		USamsaraButton* Buy = Cast<USamsaraButton>(SamsaraUI::MakeButton(WidgetTree, LOCTEXT("BuyWeapon", "미보유 - 무기 구매"), 18, nullptr, USamsaraButton::StaticClass()));
		Buy->SetBackgroundColor(FLinearColor(1.f, 0.75f, 0.25f));
		Buy->OnClickedWithPayload.BindUObject(this, &USamsaraDeckEditWidget::HandleBuySlotWeapon);
		AddRow(Buy, 6.f);
	}
}

FText USamsaraDeckEditWidget::MakeWeaponTooltip(const FSamsaraWeaponDef& Weapon)
{
	// 무기 이름 + 스탯 변화 (예: "도검 1  공격력 +5")
	FString Text = Weapon.DisplayName.ToString();
	auto Append = [&Text](const TCHAR* Name, int32 Bonus)
	{
		if (Bonus != 0)
		{
			Text += FString::Printf(TEXT("  %s %s%d"), Name, Bonus > 0 ? TEXT("+") : TEXT(""), Bonus);
		}
	};
	Append(TEXT("체력"), Weapon.BonusHealth);
	Append(TEXT("공격력"), Weapon.BonusAttack);
	Append(TEXT("방어력"), Weapon.BonusDefense);
	Append(TEXT("속도"), Weapon.BonusSpeed);
	return FText::FromString(Text);
}

void USamsaraDeckEditWidget::RefreshDeckList()
{
	const USamsaraGameInstance* GI = GetGI();
	if (!GI || !DeckList)
	{
		return;
	}
	DeckList->ClearChildren();

	const TArray<FSamsaraDeck>& Decks = GI->GetDecks();
	for (int32 Index = 0; Index < Decks.Num(); ++Index)
	{
		USamsaraButton* Button = Cast<USamsaraButton>(SamsaraUI::MakeButton(WidgetTree, Decks[Index].Name, 18, nullptr, USamsaraButton::StaticClass()));
		Button->Payload = Index;
		Button->SetHighlighted(Index == GI->GetSelectedDeckIndex());
		Button->OnClickedWithPayload.BindUObject(this, &USamsaraDeckEditWidget::HandleDeckClicked);
		if (UScrollBoxSlot* EntrySlot = Cast<UScrollBoxSlot>(DeckList->AddChild(Button)))
		{
			EntrySlot->SetPadding(FMargin(0.f, 0.f, 8.f, 0.f));
			EntrySlot->SetVerticalAlignment(VAlign_Center);
		}
	}

	USamsaraButton* Add = Cast<USamsaraButton>(SamsaraUI::MakeButton(WidgetTree, LOCTEXT("AddDeck", "+ 덱 추가"), 18, nullptr, USamsaraButton::StaticClass()));
	Add->SetBackgroundColor(FLinearColor(0.6f, 0.6f, 0.65f));
	Add->OnClickedWithPayload.BindUObject(this, &USamsaraDeckEditWidget::HandleAddDeck);
	if (UScrollBoxSlot* AddSlot = Cast<UScrollBoxSlot>(DeckList->AddChild(Add)))
	{
		AddSlot->SetVerticalAlignment(VAlign_Center);
	}
}

void USamsaraDeckEditWidget::RefreshSlots()
{
	const USamsaraGameInstance* GI = GetGI();
	const USamsaraDeckConfig* Config = GetConfig();
	const FSamsaraDeck* Deck = GI ? GI->GetSelectedDeck() : nullptr;
	if (!Deck || !SlotGrid)
	{
		return;
	}
	SlotGrid->ClearChildren();

	for (int32 SlotIndex = 0; SlotIndex < Deck->Slots.Num(); ++SlotIndex)
	{
		const FSamsaraDeckSlot& DeckSlot = Deck->Slots[SlotIndex];
		const FSamsaraCharacterDef* Character = Config ? Config->FindCharacter(DeckSlot.CharacterId) : nullptr;
		const FSamsaraWeaponDef* Weapon = Config ? Config->FindWeapon(DeckSlot.WeaponId) : nullptr;

		// 칸 = 캐릭터 이미지(큰 정사각형) + 그 아래 무기 이미지와 특성 아이콘(작은 정사각형 둘). 글자 없음, 크기 고정
		UBorder* Card = WidgetTree->ConstructWidget<UBorder>();
		Card->SetBrushColor(SlotIndex == SelectedSlot ? FLinearColor(1.f, 0.75f, 0.25f, 0.55f) : FLinearColor(1.f, 1.f, 1.f, 0.06f));
		Card->SetPadding(FMargin(SlotCardPadding));

		UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
		Card->SetContent(Column);

		// 캐릭터 (누르면 이 칸 선택). 캐릭터가 있으면 우측 상단에 X (칸 비우기)
		USamsaraButton* CharacterButton = MakeImageButton(Character ? Character->Icon.LoadSynchronous() : nullptr, SlotIndex, &USamsaraDeckEditWidget::HandleSlotClicked);
		CharacterButton->SetToolTipText(Character ? Character->DisplayName : FText::GetEmpty());
		// 기간이 끝나 보유하지 않게 된 캐릭터는 흐리게 (빼거나 상점에서 다시 산다)
		if (Character && !GI->IsOwned(ESamsaraShopCategory::Character, Character->Id))
		{
			CharacterButton->SetRenderOpacity(0.35f);
			CharacterButton->SetToolTipText(FText::Format(LOCTEXT("SlotNotOwned", "{0} (미보유: 상점에서 구매)"), Character->DisplayName));
		}
		Column->AddChildToVerticalBox(MakeSquare(CharacterButton, SlotPortraitSize,
			Character ? MakeRemoveButton(SlotIndex, &USamsaraDeckEditWidget::HandleSlotClear) : nullptr));

		UHorizontalBox* Bottom = WidgetTree->ConstructWidget<UHorizontalBox>();
		if (UVerticalBoxSlot* BottomSlot = Column->AddChildToVerticalBox(Bottom))
		{
			BottomSlot->SetPadding(FMargin(0.f, SlotGap, 0.f, 0.f));
		}
		const float SmallSize = (SlotPortraitSize - SlotGap) * 0.5f;

		// 장착 무기 (누르면 이 칸 선택). 무기가 있으면 우측 상단에 X (무기만 빼기)
		USamsaraButton* WeaponButton = MakeImageButton(Weapon ? Weapon->Icon.LoadSynchronous() : nullptr, SlotIndex, &USamsaraDeckEditWidget::HandleSlotClicked);
		WeaponButton->SetToolTipText(Weapon ? Weapon->DisplayName : FText::GetEmpty());
		if (Weapon && !GI->IsOwned(ESamsaraShopCategory::Weapon, Weapon->Id))
		{
			WeaponButton->SetRenderOpacity(0.35f);
			WeaponButton->SetToolTipText(FText::Format(LOCTEXT("SlotNotOwned", "{0} (미보유: 상점에서 구매)"), Weapon->DisplayName));
		}
		if (UHorizontalBoxSlot* WeaponSlot = Bottom->AddChildToHorizontalBox(MakeSquare(WeaponButton, SmallSize,
			Weapon ? MakeRemoveButton(SlotIndex, &USamsaraDeckEditWidget::HandleWeaponClear) : nullptr)))
		{
			WeaponSlot->SetPadding(FMargin(0.f, 0.f, SlotGap, 0.f));
		}

		// 특성(시너지) 아이콘
		UBorder* TraitBack = WidgetTree->ConstructWidget<UBorder>();
		TraitBack->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.3f));
		TraitBack->SetPadding(FMargin(0.f));
		if (UTexture2D* TraitTexture = Character ? Character->TraitIcon.LoadSynchronous() : nullptr)
		{
			UImage* TraitImage = WidgetTree->ConstructWidget<UImage>();
			TraitImage->SetBrushFromTexture(TraitTexture);
			TraitBack->SetContent(TraitImage);
			TraitBack->SetToolTipText(Character->Trait);
		}
		Bottom->AddChildToHorizontalBox(MakeSquare(TraitBack, SmallSize, nullptr));

		if (UUniformGridSlot* GridSlot = SlotGrid->AddChildToUniformGrid(Card, SlotIndex / 3, SlotIndex % 3))
		{
			GridSlot->SetHorizontalAlignment(HAlign_Center);
			GridSlot->SetVerticalAlignment(VAlign_Center);
		}
	}
}

USamsaraButton* USamsaraDeckEditWidget::MakeImageButton(UTexture2D* Texture, int32 Payload, void (USamsaraDeckEditWidget::*Handler)(int32))
{
	USamsaraButton* Button = Cast<USamsaraButton>(SamsaraUI::MakeButton(WidgetTree, FText::GetEmpty(), 12, nullptr, USamsaraButton::StaticClass()));
	Button->Payload = Payload;
	Button->SetHighlighted(false);
	Button->OnClickedWithPayload.BindUObject(this, Handler);
	FButtonStyle Style = Button->GetStyle();
	Style.SetNormalPadding(FMargin(0.f));
	Style.SetPressedPadding(FMargin(0.f));
	Button->SetStyle(Style);
	if (Texture)
	{
		UImage* Picture = WidgetTree->ConstructWidget<UImage>();
		Picture->SetBrushFromTexture(Texture);
		Button->SetContent(Picture);
		if (UButtonSlot* PictureSlot = Cast<UButtonSlot>(Picture->Slot))
		{
			PictureSlot->SetPadding(FMargin(2.f));
			PictureSlot->SetHorizontalAlignment(HAlign_Fill);
			PictureSlot->SetVerticalAlignment(VAlign_Fill);
		}
	}
	else
	{
		// 비어 있으면 어두운 빈 정사각형
		Button->SetContent(nullptr);
		Button->SetBackgroundColor(FLinearColor(0.25f, 0.25f, 0.28f));
	}
	return Button;
}

UWidget* USamsaraDeckEditWidget::MakeSquare(UWidget* Content, float Size, UWidget* CornerButton)
{
	UOverlay* Stack = WidgetTree->ConstructWidget<UOverlay>();
	if (UOverlaySlot* ContentSlot = Stack->AddChildToOverlay(Content))
	{
		ContentSlot->SetHorizontalAlignment(HAlign_Fill);
		ContentSlot->SetVerticalAlignment(VAlign_Fill);
	}
	if (CornerButton)
	{
		if (UOverlaySlot* CornerSlot = Stack->AddChildToOverlay(CornerButton))
		{
			CornerSlot->SetHorizontalAlignment(HAlign_Right);
			CornerSlot->SetVerticalAlignment(VAlign_Top);
			CornerSlot->SetPadding(FMargin(0.f, 3.f, 3.f, 0.f));
		}
	}
	USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>();
	Box->SetWidthOverride(Size);
	Box->SetHeightOverride(Size);
	Box->SetContent(Stack);
	return Box;
}

void USamsaraDeckEditWidget::RefreshSynergy()
{
	const USamsaraGameInstance* GI = GetGI();
	const USamsaraDeckConfig* Config = GetConfig();
	const FSamsaraDeck* Deck = GI ? GI->GetSelectedDeck() : nullptr;
	if (!Deck || !Config || !SynergyBox)
	{
		return;
	}
	SynergyBox->ClearChildren();

	// 특성별 인원 수 (편성 순서대로)
	TArray<FString> Order;
	TMap<FString, int32> Counts;
	TMap<FString, FText> Names;
	for (const FSamsaraDeckSlot& DeckSlot : Deck->Slots)
	{
		if (const FSamsaraCharacterDef* Character = Config->FindCharacter(DeckSlot.CharacterId))
		{
			const FString Key = Character->Trait.ToString();
			if (!Counts.Contains(Key))
			{
				Order.Add(Key);
				Names.Add(Key, Character->Trait);
			}
			++Counts.FindOrAdd(Key);
		}
	}

	if (Order.IsEmpty())
	{
		UTextBlock* Empty = SamsaraUI::MakeText(WidgetTree, LOCTEXT("NoSynergy", "시너지 없음"), 16, false, MutedText);
		SynergyBox->AddChildToWrapBox(Empty);
		return;
	}

	for (const FString& Key : Order)
	{
		const int32 Count = Counts[Key];
		const ESamsaraSynergyTier Tier = Config->GetTier(Count);

		FText Label;
		if (Tier == ESamsaraSynergyTier::None)
		{
			Label = FText::Format(LOCTEXT("SynergyInactive", "{0}  {1}/{2}"), Names[Key], Count, Config->BronzeCount);
		}
		else
		{
			Label = FText::Format(LOCTEXT("SynergyActive", "{0} · {1}  ({2})"), Names[Key], TierName(Tier), Count);
		}

		UBorder* Badge = WidgetTree->ConstructWidget<UBorder>();
		Badge->SetBrushColor(TierColor(Tier));
		Badge->SetPadding(FMargin(14.f, 6.f));
		const bool bActive = Tier != ESamsaraSynergyTier::None;
		Badge->SetContent(SamsaraUI::MakeText(WidgetTree, Label, 16, bActive,
			bActive ? FLinearColor(0.05f, 0.05f, 0.07f) : FLinearColor::White));
		SynergyBox->AddChildToWrapBox(Badge);
	}
}

void USamsaraDeckEditWidget::RefreshLists()
{
	const USamsaraGameInstance* GI = GetGI();
	const USamsaraDeckConfig* Config = GetConfig();
	const FSamsaraDeck* Deck = GI ? GI->GetSelectedDeck() : nullptr;
	if (!Deck || !Config)
	{
		return;
	}

	// 덱에 들어 있는 캐릭터 강조
	for (USamsaraButton* Button : CharacterButtons)
	{
		const FName Id = Config->Characters.IsValidIndex(Button->Payload) ? Config->Characters[Button->Payload].Id : NAME_None;
		const bool bInDeck = Deck->Slots.ContainsByPredicate([Id](const FSamsaraDeckSlot& S) { return S.CharacterId == Id; });
		Button->SetHighlighted(bInDeck);
		// 보유하지 않은 캐릭터와 이미 덱에 들어간 캐릭터는 고를 수 없게 비활성
		const bool bOwned = GI->IsOwned(ESamsaraShopCategory::Character, Id);
		const FText Name = Config->Characters.IsValidIndex(Button->Payload) ? Config->Characters[Button->Payload].DisplayName : FText::GetEmpty();
		Button->SetToolTipText(bOwned ? Name : FText::Format(LOCTEXT("ListNotOwned", "{0} (미보유: 상점에서 구매)"), Name));
		// 미보유는 흐리게 두되 누를 수 있다 (누르면 구매 창)
		const bool bCanPick = !bOwned || !bInDeck || Config->bAllowDuplicateCharacters;
		Button->SetIsEnabled(bCanPick);
		Button->SetRenderOpacity(bOwned && bCanPick ? 1.f : (bOwned ? 0.35f : 0.5f));
	}

	// 선택한 칸에 장착된 무기 강조, 그 캐릭터가 장착할 수 없는 종류는 비활성
	const FSamsaraDeckSlot* Selected = Deck->Slots.IsValidIndex(SelectedSlot) ? &Deck->Slots[SelectedSlot] : nullptr;
	const FSamsaraCharacterDef* SelectedCharacter = Selected ? Config->FindCharacter(Selected->CharacterId) : nullptr;
	for (USamsaraButton* Button : WeaponButtons)
	{
		if (!Config->Weapons.IsValidIndex(Button->Payload))
		{
			continue;
		}
		const FSamsaraWeaponDef& Weapon = Config->Weapons[Button->Payload];
		Button->SetHighlighted(Selected && !Selected->WeaponId.IsNone() && Weapon.Id == Selected->WeaponId);
		// 무기 개수 제한 (이 덱 안에서만 센다): 남은 개수를 표시하고, 다 쓰면 비활성
		// 보유하지 않은 무기는 개수 0
		const bool bOwned = GI->IsOwned(ESamsaraShopCategory::Weapon, Weapon.Id);
		Button->SetToolTipText(bOwned ? MakeWeaponTooltip(Weapon) : FText::Format(LOCTEXT("ListNotOwned", "{0} (미보유: 상점에서 구매)"), MakeWeaponTooltip(Weapon)));
		const int32 Remaining = (bOwned ? Weapon.Count : 0) - USamsaraDeckConfig::CountEquipped(*Deck, Weapon.Id);
		const bool bSelectedHasIt = Selected && Selected->WeaponId == Weapon.Id;
		if (const TObjectPtr<UTextBlock>* CountText = WeaponCountTexts.Find(Button->Payload))
		{
			(*CountText)->SetText(FText::AsNumber(FMath::Max(Remaining, 0)));
			(*CountText)->SetColorAndOpacity(Remaining > 0 ? FLinearColor::White : FLinearColor(1.f, 0.4f, 0.4f));
		}
		const bool bCanEquip = !bOwned || (!SelectedCharacter || USamsaraDeckConfig::CanEquip(*SelectedCharacter, Weapon)) && (Remaining > 0 || bSelectedHasIt);
		Button->SetIsEnabled(bCanEquip);
		Button->SetRenderOpacity(bOwned && bCanEquip ? 1.f : (bOwned ? 0.35f : 0.5f));
	}
}

void USamsaraDeckEditWidget::ShowHint(const FText& Message)
{
	if (HintText)
	{
		HintText->SetText(Message);
	}
}

void USamsaraDeckEditWidget::HandleDeckClicked(int32 DeckIndex)
{
	if (USamsaraGameInstance* GI = GetGI())
	{
		GI->SelectDeck(DeckIndex);
		SelectedSlot = 0;
		Refresh();
	}
}

void USamsaraDeckEditWidget::HandleAddDeck(int32 /*Unused*/)
{
	if (USamsaraGameInstance* GI = GetGI())
	{
		GI->AddDeck();
		SelectedSlot = 0;
		Refresh();
	}
}

void USamsaraDeckEditWidget::HandleSlotClicked(int32 SlotIndex)
{
	SelectedSlot = SlotIndex;
	RefreshSlots();
	RefreshLists();
	RefreshCharacterInfo();
}

void USamsaraDeckEditWidget::HandleSlotClear(int32 SlotIndex)
{
	if (USamsaraGameInstance* GI = GetGI())
	{
		GI->ClearSlot(GI->GetSelectedDeckIndex(), SlotIndex);
		SelectedSlot = SlotIndex;
		Refresh();
	}
}

void USamsaraDeckEditWidget::HandleWeaponClear(int32 SlotIndex)
{
	if (USamsaraGameInstance* GI = GetGI())
	{
		GI->ClearSlotWeapon(GI->GetSelectedDeckIndex(), SlotIndex);
		SelectedSlot = SlotIndex;
		Refresh();
	}
}

UWidget* USamsaraDeckEditWidget::MakeRemoveButton(int32 SlotIndex, void (USamsaraDeckEditWidget::*Handler)(int32))
{
	// 작은 정사각형 X 버튼
	const USamsaraDeckConfig* Config = GetConfig();
	USamsaraButton* Button = MakeImageButton(Config ? Config->RemoveIcon.LoadSynchronous() : nullptr, SlotIndex, Handler);
	Button->SetBackgroundColor(FLinearColor(0.85f, 0.25f, 0.25f));
	if (UButtonSlot* PictureSlot = Button->GetContent() ? Cast<UButtonSlot>(Button->GetContent()->Slot) : nullptr)
	{
		PictureSlot->SetPadding(FMargin(0.f));
	}
	USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>();
	Box->SetWidthOverride(RemoveButtonSize);
	Box->SetHeightOverride(RemoveButtonSize);
	Box->SetContent(Button);
	return Box;
}

void USamsaraDeckEditWidget::HandleCharacterClicked(int32 CharacterIndex)
{
	USamsaraGameInstance* GI = GetGI();
	const USamsaraDeckConfig* Config = GetConfig();
	if (!GI || !Config || !Config->Characters.IsValidIndex(CharacterIndex))
	{
		return;
	}

	// 보유하지 않은 캐릭터는 구매 창
	if (!GI->IsOwned(ESamsaraShopCategory::Character, Config->Characters[CharacterIndex].Id))
	{
		OpenPurchase(static_cast<uint8>(ESamsaraShopCategory::Character), Config->Characters[CharacterIndex].Id);
		return;
	}

	const int32 DeckIndex = GI->GetSelectedDeckIndex();
	GI->SetSlotCharacter(DeckIndex, SelectedSlot, Config->Characters[CharacterIndex].Id);

	// 선택한 칸은 그대로 둔다 (바로 무기를 장착할 수 있게)

	ShowHint(LOCTEXT("Hint", "칸을 고른 뒤 오른쪽에서 캐릭터나 장비를 누르세요."));
	Refresh();
}

void USamsaraDeckEditWidget::HandleWeaponClicked(int32 WeaponIndex)
{
	USamsaraGameInstance* GI = GetGI();
	const USamsaraDeckConfig* Config = GetConfig();
	const FSamsaraDeck* Deck = GI ? GI->GetSelectedDeck() : nullptr;
	if (!Deck || !Config || !Config->Weapons.IsValidIndex(WeaponIndex))
	{
		return;
	}

	// 보유하지 않은 무기는 구매 창
	if (!GI->IsOwned(ESamsaraShopCategory::Weapon, Config->Weapons[WeaponIndex].Id))
	{
		OpenPurchase(static_cast<uint8>(ESamsaraShopCategory::Weapon), Config->Weapons[WeaponIndex].Id);
		return;
	}

	if (!Deck->Slots.IsValidIndex(SelectedSlot) || Deck->Slots[SelectedSlot].IsEmpty())
	{
		ShowHint(LOCTEXT("NeedCharacter", "무기를 장착할 캐릭터가 있는 칸을 먼저 고르세요."));
		return;
	}

	const FSamsaraCharacterDef* Character = Config->FindCharacter(Deck->Slots[SelectedSlot].CharacterId);
	const FSamsaraWeaponDef& Weapon = Config->Weapons[WeaponIndex];
	if (Character && !USamsaraDeckConfig::CanEquip(*Character, Weapon))
	{
		ShowHint(FText::Format(LOCTEXT("CannotEquip", "{0}은(는) {1}을(를) 장착할 수 없습니다."), Character->DisplayName, USamsaraDeckConfig::GetWeaponTypeName(Weapon.Type)));
		return;
	}

	if (USamsaraDeckConfig::CountEquipped(*Deck, Weapon.Id, SelectedSlot) >= Weapon.Count)
	{
		ShowHint(FText::Format(LOCTEXT("NoSpareWeapon", "이 덱에 남은 {0}이(가) 없습니다."), Weapon.DisplayName));
		return;
	}

	GI->SetSlotWeapon(GI->GetSelectedDeckIndex(), SelectedSlot, Weapon.Id);
	ShowHint(LOCTEXT("Hint", "칸을 고른 뒤 오른쪽에서 캐릭터나 장비를 누르세요."));
	Refresh();
}

void USamsaraDeckEditWidget::OpenPurchase(uint8 Category, FName Id)
{
	USamsaraGameInstance* GI = GetGI();
	const USamsaraDeckConfig* Config = GetConfig();
	if (!GI || !Config || !PurchasePopup)
	{
		return;
	}
	PurchaseCategory = Category;
	PurchaseId = Id;
	const ESamsaraShopCategory ShopCategory = static_cast<ESamsaraShopCategory>(Category);

	FText Name = FText::FromName(Id);
	UTexture2D* Icon = nullptr;
	if (ShopCategory == ESamsaraShopCategory::Character)
	{
		if (const FSamsaraCharacterDef* Def = Config->FindCharacter(Id)) { Name = Def->DisplayName; Icon = Def->Icon.LoadSynchronous(); }
	}
	else if (const FSamsaraWeaponDef* Def = Config->FindWeapon(Id))
	{
		Name = Def->DisplayName;
		Icon = Def->Icon.LoadSynchronous();
	}

	UBorder* Box = WidgetTree->ConstructWidget<UBorder>();
	Box->SetBrushColor(FLinearColor(0.1f, 0.1f, 0.13f, 1.f));
	Box->SetPadding(FMargin(24.f));
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	Box->SetContent(Column);
	auto AddLine = [this, Column](UWidget* Widget, float Top)
	{
		if (UVerticalBoxSlot* LineSlot = Column->AddChildToVerticalBox(Widget))
		{
			LineSlot->SetPadding(FMargin(0.f, Top, 0.f, 0.f));
			LineSlot->SetHorizontalAlignment(HAlign_Center);
		}
	};

	if (Icon)
	{
		UImage* Picture = WidgetTree->ConstructWidget<UImage>();
		Picture->SetBrushFromTexture(Icon);
		USizeBox* Square = WidgetTree->ConstructWidget<USizeBox>();
		Square->SetWidthOverride(120.f);
		Square->SetHeightOverride(120.f);
		Square->SetContent(Picture);
		AddLine(Square, 0.f);
	}
	AddLine(SamsaraUI::MakeText(WidgetTree, FText::Format(LOCTEXT("PurchaseTitle", "{0} 구매"), Name), 24, true), 10.f);
	AddLine(SamsaraUI::MakeText(WidgetTree, LOCTEXT("PurchaseNotice", "보유하지 않아 덱에 넣을 수 없습니다. 기간을 골라 사세요."), 16, false, MutedText), 4.f);
	AddLine(SamsaraUI::MakeText(WidgetTree, FText::Format(LOCTEXT("PurchaseGold", "보유 골드 {0} (임시)"), FText::AsNumber(GI->GetGold())), 18, true, FLinearColor(1.f, 0.82f, 0.35f)), 8.f);

	// 기간별 구매 버튼 (상점과 같은 가격)
	UHorizontalBox* Periods = WidgetTree->ConstructWidget<UHorizontalBox>();
	for (int32 PeriodIndex = 0; PeriodIndex <= static_cast<int32>(ESamsaraRentalPeriod::Permanent); ++PeriodIndex)
	{
		const ESamsaraRentalPeriod Period = static_cast<ESamsaraRentalPeriod>(PeriodIndex);
		const int32 Price = Config->GetPrice(ShopCategory, Period);
		if (Price < 0)
		{
			continue;
		}
		const FText PeriodText = StaticEnum<ESamsaraRentalPeriod>()->GetDisplayNameTextByValue(PeriodIndex);
		USamsaraButton* Buy = Cast<USamsaraButton>(SamsaraUI::MakeButton(WidgetTree,
			FText::Format(LOCTEXT("PurchasePeriod", "{0}\n{1} 골드"), PeriodText, FText::AsNumber(Price)), 16, nullptr, USamsaraButton::StaticClass()));
		Buy->Payload = PeriodIndex;
		Buy->OnClickedWithPayload.BindUObject(this, &USamsaraDeckEditWidget::HandlePurchaseBuy);
		const bool bCanBuy = GI->GetGold() >= Price;
		Buy->SetIsEnabled(bCanBuy);
		Buy->SetRenderOpacity(bCanBuy ? 1.f : 0.4f);
		if (UHorizontalBoxSlot* BuySlot = Periods->AddChildToHorizontalBox(Buy))
		{
			BuySlot->SetPadding(FMargin(4.f, 0.f));
		}
	}
	AddLine(Periods, 16.f);

	USamsaraButton* Cancel = Cast<USamsaraButton>(SamsaraUI::MakeButton(WidgetTree, LOCTEXT("PurchaseCancel", "취소"), 18, nullptr, USamsaraButton::StaticClass()));
	Cancel->SetBackgroundColor(FLinearColor(0.6f, 0.6f, 0.65f));
	Cancel->OnClickedWithPayload.BindUObject(this, &USamsaraDeckEditWidget::HandlePurchaseCancel);
	AddLine(Cancel, 16.f);

	PurchasePopup->SetContent(Box);
	PurchasePopup->SetVisibility(ESlateVisibility::Visible);
}

void USamsaraDeckEditWidget::HandlePurchaseBuy(int32 PeriodIndex)
{
	USamsaraGameInstance* GI = GetGI();
	if (!GI)
	{
		return;
	}
	FText Error;
	const ESamsaraRentalPeriod Period = static_cast<ESamsaraRentalPeriod>(PeriodIndex);
	if (GI->Buy(static_cast<ESamsaraShopCategory>(PurchaseCategory), PurchaseId, Period, Error))
	{
		ShowHint(FText::Format(LOCTEXT("PurchaseDone", "구매 완료 ({0}). 이제 덱에 넣을 수 있습니다."), StaticEnum<ESamsaraRentalPeriod>()->GetDisplayNameTextByValue(PeriodIndex)));
	}
	else
	{
		ShowHint(Error);
	}
	PurchasePopup->SetVisibility(ESlateVisibility::Collapsed);
	Refresh();
}

void USamsaraDeckEditWidget::HandlePurchaseCancel(int32 /*Unused*/)
{
	PurchasePopup->SetVisibility(ESlateVisibility::Collapsed);
}

void USamsaraDeckEditWidget::HandleBuySlotCharacter(int32 /*Unused*/)
{
	const USamsaraGameInstance* GI = GetGI();
	const FSamsaraDeck* Deck = GI ? GI->GetSelectedDeck() : nullptr;
	if (Deck && Deck->Slots.IsValidIndex(SelectedSlot))
	{
		OpenPurchase(static_cast<uint8>(ESamsaraShopCategory::Character), Deck->Slots[SelectedSlot].CharacterId);
	}
}

void USamsaraDeckEditWidget::HandleBuySlotWeapon(int32 /*Unused*/)
{
	const USamsaraGameInstance* GI = GetGI();
	const FSamsaraDeck* Deck = GI ? GI->GetSelectedDeck() : nullptr;
	if (Deck && Deck->Slots.IsValidIndex(SelectedSlot))
	{
		OpenPurchase(static_cast<uint8>(ESamsaraShopCategory::Weapon), Deck->Slots[SelectedSlot].WeaponId);
	}
}

void USamsaraDeckEditWidget::HandleClose(int32 /*Unused*/)
{
	OnClosed.Broadcast();
}

#undef LOCTEXT_NAMESPACE
