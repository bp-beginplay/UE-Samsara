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

	// 좌측: 덱 버튼, 덱 추가
	DeckList = AddPanel(Root, LOCTEXT("Decks", "덱"), FAnchors(0.03f, 0.12f, 0.13f, 0.92f));

	// 가운데 상단: 시너지
	UBorder* SynergyPanel = WidgetTree->ConstructWidget<UBorder>();
	SynergyPanel->SetBrushColor(PanelColor);
	SynergyPanel->SetPadding(FMargin(12.f, 8.f));
	SynergyPanel->SetHorizontalAlignment(HAlign_Fill);
	SynergyPanel->SetVerticalAlignment(VAlign_Center);
	if (UCanvasPanelSlot* SynergySlot = Root->AddChildToCanvas(SynergyPanel))
	{
		SynergySlot->SetAnchors(FAnchors(0.15f, 0.12f, 0.57f, 0.22f));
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
		SlotPanelSlot->SetAnchors(FAnchors(0.15f, 0.24f, 0.57f, 0.86f));
		SlotPanelSlot->SetOffsets(FMargin(0.f));
	}
	SlotGrid = WidgetTree->ConstructWidget<UUniformGridPanel>();
	SlotGrid->SetSlotPadding(FMargin(8.f));
	SlotPanel->SetContent(SlotGrid);

	// 안내 문구
	HintText = SamsaraUI::MakeText(WidgetTree, LOCTEXT("Hint", "칸을 고른 뒤 오른쪽에서 캐릭터나 장비를 누르세요."), 16, false, MutedText);
	if (UCanvasPanelSlot* HintSlot = Root->AddChildToCanvas(HintText))
	{
		HintSlot->SetAnchors(FAnchors(0.36f, 0.89f));
		HintSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		HintSlot->SetAutoSize(true);
	}

	// 우측 상단: 캐릭터 리스트 / 우측 하단: 장비 리스트
	CharacterList = AddPanel(Root, LOCTEXT("Characters", "캐릭터 리스트"), FAnchors(0.59f, 0.12f, 0.97f, 0.51f));
	WeaponList = AddPanel(Root, LOCTEXT("Weapons", "장비 리스트"), FAnchors(0.59f, 0.53f, 0.97f, 0.92f));

	if (const USamsaraDeckConfig* Config = GetConfig())
	{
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
				&USamsaraDeckEditWidget::HandleCharacterClicked, CharacterButtons);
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
					Labels.Add(Config->Weapons[Index].DisplayName);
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
}

void USamsaraDeckEditWidget::AddSquareGroup(UScrollBox* List, const FText& Title, const TArray<int32>& Payloads,
	const TArray<FText>& Labels, const TArray<TSoftObjectPtr<UTexture2D>>& Icons, const TArray<int32>& Counts, void (USamsaraDeckEditWidget::*Handler)(int32), TArray<TObjectPtr<USamsaraButton>>& OutButtons)
{
	constexpr int32 Columns = 6;
	constexpr float ButtonSize = 64.f;

	// 묶음 제목: 이름 (개수)
	UTextBlock* GroupHeader = SamsaraUI::MakeText(WidgetTree,
		FText::Format(LOCTEXT("SquareGroup", "{0}  ({1})"), Title, Payloads.Num()),
		14, true, FLinearColor(1.f, 0.85f, 0.5f));
	GroupHeader->SetJustification(ETextJustify::Left);
	if (UScrollBoxSlot* HeaderSlot = Cast<UScrollBoxSlot>(List->AddChild(GroupHeader)))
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
			EntrySlot->SetPadding(FMargin(0.f, 0.f, 0.f, 8.f));
			EntrySlot->SetHorizontalAlignment(HAlign_Fill);
		}
	}

	USamsaraButton* Add = Cast<USamsaraButton>(SamsaraUI::MakeButton(WidgetTree, LOCTEXT("AddDeck", "+ 덱 추가"), 18, nullptr, USamsaraButton::StaticClass()));
	Add->SetBackgroundColor(FLinearColor(0.6f, 0.6f, 0.65f));
	Add->OnClickedWithPayload.BindUObject(this, &USamsaraDeckEditWidget::HandleAddDeck);
	if (UScrollBoxSlot* AddSlot = Cast<UScrollBoxSlot>(DeckList->AddChild(Add)))
	{
		AddSlot->SetHorizontalAlignment(HAlign_Fill);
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

		UBorder* Card = WidgetTree->ConstructWidget<UBorder>();
		Card->SetBrushColor(SlotIndex == SelectedSlot ? FLinearColor(1.f, 0.75f, 0.25f, 0.35f) : FLinearColor(1.f, 1.f, 1.f, 0.06f));
		Card->SetPadding(FMargin(10.f));

		UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
		Card->SetContent(Column);

		// 캐릭터 (누르면 이 칸 선택)
		const FText CharacterLabel = Character ? Character->DisplayName : LOCTEXT("EmptySlot", "빈 칸");
		USamsaraButton* CharacterButton = Cast<USamsaraButton>(SamsaraUI::MakeButton(WidgetTree, CharacterLabel, 20, nullptr, USamsaraButton::StaticClass()));
		CharacterButton->Payload = SlotIndex;
		CharacterButton->SetHighlighted(SlotIndex == SelectedSlot);
		CharacterButton->OnClickedWithPayload.BindUObject(this, &USamsaraDeckEditWidget::HandleSlotClicked);
		if (UTexture2D* Portrait = Character ? Character->Icon.LoadSynchronous() : nullptr)
		{
			// 캐릭터 이미지를 칸 가득 (넘치는 부분은 잘라냄) + 아래에 이름
			UImage* Picture = WidgetTree->ConstructWidget<UImage>();
			Picture->SetBrushFromTexture(Portrait);
			UScaleBox* Fill = WidgetTree->ConstructWidget<UScaleBox>();
			Fill->SetStretch(EStretch::ScaleToFill);
			Fill->SetContent(Picture);

			UTextBlock* NameText = SamsaraUI::MakeText(WidgetTree, Character->DisplayName, 18, true, FLinearColor::White);
			NameText->SetShadowOffset(FVector2D(1.f, 1.f));
			NameText->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.9f));

			UOverlay* Stack = WidgetTree->ConstructWidget<UOverlay>();
			Stack->SetClipping(EWidgetClipping::ClipToBounds);
			if (UOverlaySlot* FillSlot = Stack->AddChildToOverlay(Fill))
			{
				FillSlot->SetHorizontalAlignment(HAlign_Fill);
				FillSlot->SetVerticalAlignment(VAlign_Fill);
			}
			// 이름 뒤에 반투명 띠를 깔아 이미지 위에서도 읽히게
			UBorder* NameBand = WidgetTree->ConstructWidget<UBorder>();
			NameBand->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.55f));
			NameBand->SetPadding(FMargin(4.f, 2.f));
			NameBand->SetHorizontalAlignment(HAlign_Center);
			NameBand->SetContent(NameText);
			if (UOverlaySlot* NameSlot = Stack->AddChildToOverlay(NameBand))
			{
				NameSlot->SetHorizontalAlignment(HAlign_Fill);
				NameSlot->SetVerticalAlignment(VAlign_Bottom);
			}

			CharacterButton->SetContent(Stack);
			FButtonStyle Style = CharacterButton->GetStyle();
			Style.SetNormalPadding(FMargin(0.f));
			Style.SetPressedPadding(FMargin(0.f));
			CharacterButton->SetStyle(Style);
			if (UButtonSlot* StackSlot = Cast<UButtonSlot>(Stack->Slot))
			{
				StackSlot->SetPadding(FMargin(4.f));
				StackSlot->SetHorizontalAlignment(HAlign_Fill);
				StackSlot->SetVerticalAlignment(VAlign_Fill);
			}
		}
		// 캐릭터 영역: 캐릭터 버튼 + 우측 상단 빼기(칸 비우기)
		UOverlay* CharacterArea = WidgetTree->ConstructWidget<UOverlay>();
		if (UOverlaySlot* ButtonSlot = CharacterArea->AddChildToOverlay(CharacterButton))
		{
			ButtonSlot->SetHorizontalAlignment(HAlign_Fill);
			ButtonSlot->SetVerticalAlignment(VAlign_Fill);
		}
		if (Character)
		{
			if (UOverlaySlot* RemoveSlot = CharacterArea->AddChildToOverlay(MakeRemoveButton(SlotIndex, &USamsaraDeckEditWidget::HandleSlotClear)))
			{
				RemoveSlot->SetHorizontalAlignment(HAlign_Right);
				RemoveSlot->SetVerticalAlignment(VAlign_Top);
				RemoveSlot->SetPadding(FMargin(0.f, 6.f, 6.f, 0.f));
			}
		}
		if (UVerticalBoxSlot* CharacterSlot = Column->AddChildToVerticalBox(CharacterArea))
		{
			CharacterSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}

		// 특성: 캐릭터가 없어도 같은 높이를 차지해 칸 크기가 바뀌지 않게
		UTextBlock* TraitText = SamsaraUI::MakeText(WidgetTree, Character ? Character->Trait : FText::GetEmpty(), 14, false, MutedText);
		USizeBox* TraitBox = WidgetTree->ConstructWidget<USizeBox>();
		TraitBox->SetHeightOverride(24.f);
		TraitBox->SetContent(TraitText);
		if (UVerticalBoxSlot* TraitSlot = Column->AddChildToVerticalBox(TraitBox))
		{
			TraitSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 0.f));
			TraitSlot->SetHorizontalAlignment(HAlign_Center);
		}

		// 장착 무기: 무기 이미지 + 이름, 항상 같은 높이. 무기가 있으면 우측 상단에 빼기(무기만 빼기)
		const FText WeaponLabel = Weapon ? Weapon->DisplayName : LOCTEXT("NoWeapon", "무기 없음");
		UTextBlock* WeaponText = SamsaraUI::MakeText(WidgetTree, WeaponLabel, 16, false, Weapon ? FLinearColor::White : MutedText);
		UHorizontalBox* WeaponRow = WidgetTree->ConstructWidget<UHorizontalBox>();
		if (UTexture2D* WeaponIcon = Weapon ? Weapon->Icon.LoadSynchronous() : nullptr)
		{
			UImage* WeaponPicture = WidgetTree->ConstructWidget<UImage>();
			WeaponPicture->SetBrushFromTexture(WeaponIcon);
			WeaponPicture->SetDesiredSizeOverride(FVector2D(32.f, 32.f));
			if (UHorizontalBoxSlot* IconSlot = WeaponRow->AddChildToHorizontalBox(WeaponPicture))
			{
				IconSlot->SetVerticalAlignment(VAlign_Center);
				IconSlot->SetPadding(FMargin(0.f, 0.f, 6.f, 0.f));
			}
		}
		if (UHorizontalBoxSlot* LabelSlot = WeaponRow->AddChildToHorizontalBox(WeaponText))
		{
			LabelSlot->SetVerticalAlignment(VAlign_Center);
		}

		UBorder* WeaponBox = WidgetTree->ConstructWidget<UBorder>();
		WeaponBox->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.25f));
		WeaponBox->SetHorizontalAlignment(HAlign_Center);
		WeaponBox->SetVerticalAlignment(VAlign_Center);
		WeaponBox->SetContent(WeaponRow);
		// 빼기 버튼이 무기 이름을 가리지 않게 오른쪽을 비워 둠
		WeaponBox->SetPadding(FMargin(4.f, 0.f, Weapon ? 44.f : 4.f, 0.f));

		UOverlay* WeaponArea = WidgetTree->ConstructWidget<UOverlay>();
		if (UOverlaySlot* BoxSlot = WeaponArea->AddChildToOverlay(WeaponBox))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Fill);
			BoxSlot->SetVerticalAlignment(VAlign_Fill);
		}
		if (Weapon)
		{
			if (UOverlaySlot* RemoveSlot = WeaponArea->AddChildToOverlay(MakeRemoveButton(SlotIndex, &USamsaraDeckEditWidget::HandleWeaponClear)))
			{
				RemoveSlot->SetHorizontalAlignment(HAlign_Right);
				RemoveSlot->SetVerticalAlignment(VAlign_Top);
				RemoveSlot->SetPadding(FMargin(0.f, 2.f, 2.f, 0.f));
			}
		}

		USizeBox* WeaponSize = WidgetTree->ConstructWidget<USizeBox>();
		WeaponSize->SetHeightOverride(44.f);
		WeaponSize->SetContent(WeaponArea);
		if (UVerticalBoxSlot* WeaponSlot = Column->AddChildToVerticalBox(WeaponSize))
		{
			WeaponSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 0.f));
		}

		if (UUniformGridSlot* GridSlot = SlotGrid->AddChildToUniformGrid(Card, SlotIndex / 3, SlotIndex % 3))
		{
			GridSlot->SetHorizontalAlignment(HAlign_Fill);
			GridSlot->SetVerticalAlignment(VAlign_Fill);
		}
	}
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
		const bool bCanEquip = !SelectedCharacter || USamsaraDeckConfig::CanEquip(*SelectedCharacter, Weapon);
		Button->SetIsEnabled(bCanEquip);
		Button->SetRenderOpacity(bCanEquip ? 1.f : 0.35f);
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

USamsaraButton* USamsaraDeckEditWidget::MakeRemoveButton(int32 SlotIndex, void (USamsaraDeckEditWidget::*Handler)(int32))
{
	UTextBlock* Label = nullptr;
	USamsaraButton* Button = Cast<USamsaraButton>(SamsaraUI::MakeButton(WidgetTree, LOCTEXT("Remove", "빼기"), 14, &Label, USamsaraButton::StaticClass()));
	Button->Payload = SlotIndex;
	Button->SetBackgroundColor(FLinearColor(0.85f, 0.3f, 0.3f));
	Button->OnClickedWithPayload.BindUObject(this, Handler);
	FButtonStyle Style = Button->GetStyle();
	Style.SetNormalPadding(FMargin(0.f));
	Style.SetPressedPadding(FMargin(0.f));
	Button->SetStyle(Style);
	if (UButtonSlot* LabelSlot = Cast<UButtonSlot>(Label->Slot))
	{
		LabelSlot->SetPadding(FMargin(10.f, 3.f));
	}
	return Button;
}

void USamsaraDeckEditWidget::HandleCharacterClicked(int32 CharacterIndex)
{
	USamsaraGameInstance* GI = GetGI();
	const USamsaraDeckConfig* Config = GetConfig();
	if (!GI || !Config || !Config->Characters.IsValidIndex(CharacterIndex))
	{
		return;
	}

	const int32 DeckIndex = GI->GetSelectedDeckIndex();
	GI->SetSlotCharacter(DeckIndex, SelectedSlot, Config->Characters[CharacterIndex].Id);

	// 다음 빈 칸으로 선택을 옮겨 연달아 편성하기 쉽게
	if (const FSamsaraDeck* Deck = GI->GetSelectedDeck())
	{
		for (int32 Step = 1; Step < Deck->Slots.Num(); ++Step)
		{
			const int32 Next = (SelectedSlot + Step) % Deck->Slots.Num();
			if (Deck->Slots[Next].IsEmpty())
			{
				SelectedSlot = Next;
				break;
			}
		}
	}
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

	GI->SetSlotWeapon(GI->GetSelectedDeckIndex(), SelectedSlot, Weapon.Id);
	ShowHint(LOCTEXT("Hint", "칸을 고른 뒤 오른쪽에서 캐릭터나 장비를 누르세요."));
	Refresh();
}

void USamsaraDeckEditWidget::HandleClose(int32 /*Unused*/)
{
	OnClosed.Broadcast();
}

#undef LOCTEXT_NAMESPACE
