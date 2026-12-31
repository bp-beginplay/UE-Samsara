#include "SamsaraBattleWidget.h"
#include "SamsaraBattleGameState.h"
#include "SamsaraBattlePlayerController.h"
#include "SamsaraBattleUnit.h"
#include "SamsaraButton.h"
#include "SamsaraDeckTypes.h"
#include "SamsaraGameInstance.h"
#include "SamsaraUIStyle.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Engine/Texture2D.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "SamsaraBattleUI"

namespace
{
	const FLinearColor TextTeamColors[] = { FLinearColor(0.35f, 0.65f, 1.f), FLinearColor(1.f, 0.4f, 0.35f) };

	FText TeamName(int32 Team)
	{
		return Team == 0 ? LOCTEXT("Team1", "플레이어 1") : LOCTEXT("Team2", "플레이어 2");
	}

	/** 행동 버튼 위젯 이름: <이름>Button, <이름>Frame (ESamsaraActionButton 순서) */
	const TCHAR* const ActionNames[] = { TEXT("SkillE"), TEXT("SkillR"), TEXT("Ultimate"), TEXT("Basic"), TEXT("Move"), TEXT("Execute"), TEXT("Cancel") };

	void AddShadow(UTextBlock* Text)
	{
		Text->SetShadowOffset(FVector2D(1.f, 1.f));
		Text->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.9f));
	}
}

void USamsaraBattleWidget::BindLayout()
{
	// 클릭은 맵으로 가야 하므로 버튼 말고는 마우스를 받지 않는다
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	Root = Find<UCanvasPanel>(TEXT("Root"));
	TurnText = Find<UTextBlock>(TEXT("TurnText"));
	NoticeText = Find<UTextBlock>(TEXT("NoticeText"));
	ResultText = Find<UTextBlock>(TEXT("ResultText"));
	LobbyButton = Find<UButton>(TEXT("LobbyButton"));
	UnitButtonPanel = Find<UBorder>(TEXT("UnitButtonPanel"));
	UnitButtonGrid = Find<UUniformGridPanel>(TEXT("UnitButtonGrid"));
	ActionButtonPanel = Find<UBorder>(TEXT("ActionButtonPanel"));
	MySynergy.Panel = Find<UBorder>(TEXT("SynergyPanel"));
	MySynergy.List = Find<UVerticalBox>(TEXT("SynergyList"));
	EnemySynergy.Panel = Find<UBorder>(TEXT("EnemySynergyPanel"));
	EnemySynergy.List = Find<UVerticalBox>(TEXT("EnemySynergyList"));
	UnitInfoPanel = Find<UBorder>(TEXT("UnitInfoPanel"));
	UnitInfoFace = Find<UImage>(TEXT("UnitInfoFace"));
	UnitInfoName = Find<UTextBlock>(TEXT("UnitInfoName"));
	UnitInfoHealthBar = Find<UProgressBar>(TEXT("UnitInfoHealthBar"));
	UnitInfoHealthText = Find<UTextBlock>(TEXT("UnitInfoHealthText"));
	UnitInfoStats = Find<UTextBlock>(TEXT("UnitInfoStats"));
	UnitInfoWeapon = Find<UImage>(TEXT("UnitInfoWeapon"));
	UnitInfoNoWeapon = Find<UTextBlock>(TEXT("UnitInfoNoWeapon"));
	Cover = Find<UBorder>(TEXT("Cover"));
	CoverTitle = Find<UTextBlock>(TEXT("CoverTitle"));
	CoverText = Find<UTextBlock>(TEXT("CoverText"));
	Coin = Find<UBorder>(TEXT("Coin"));
	CoinText = Find<UTextBlock>(TEXT("CoinText"));

	if (LobbyButton)
	{
		LobbyButton->OnClicked.AddUniqueDynamic(this, &USamsaraBattleWidget::HandleLobbyClicked);
	}
	// 행동 버튼: 지운 버튼은 없는 것으로 친다
	ActionButtons.Reset();
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(ActionNames); ++Index)
	{
		USamsaraButton* Button = Find<USamsaraButton>(*FString::Printf(TEXT("%sButton"), ActionNames[Index]));
		UBorder* Frame = Find<UBorder>(*FString::Printf(TEXT("%sFrame"), ActionNames[Index]));
		if (Button && Frame)
		{
			FSamsaraActionButton& Entry = ActionButtons.AddDefaulted_GetRef();
			Entry.Action = static_cast<ESamsaraActionButton>(Index);
			Entry.Button = Button;
			Entry.Frame = Frame;
			Button->Payload = Index;
			Button->DisableKeyboardFocus(); // 버튼을 누른 뒤 스페이스바가 그 버튼을 다시 누르지 않게
			Button->OnClickedWithPayload.BindUObject(this, &USamsaraBattleWidget::HandleActionButtonClicked);
		}
	}

	if (Cover)
	{
		Cover->SetVisibility(ESlateVisibility::Visible); // 첫 프레임부터 상대 위치가 보이지 않게
	}
	for (const FSamsaraSynergyView* View : { &MySynergy, &EnemySynergy })
	{
		if (View->Panel)
		{
			View->Panel->SetVisibility(ESlateVisibility::Collapsed); // 유닛이 오면 채워서 보여 준다
		}
	}
	bLayoutReady = Root && TurnText && NoticeText && ResultText && LobbyButton && UnitButtonPanel && UnitButtonGrid
		&& ActionButtonPanel && UnitInfoPanel && UnitInfoFace && UnitInfoName && UnitInfoHealthBar && UnitInfoHealthText
		&& UnitInfoStats && UnitInfoWeapon && UnitInfoNoWeapon && Cover && CoverTitle && CoverText && Coin && CoinText;
}

UTextBlock* USamsaraBattleWidget::AddText(const FVector2D& Anchor, int32 Size, const FLinearColor& Color, const TCHAR* Name)
{
	UTextBlock* Text = Named(SamsaraUI::MakeText(WidgetTree, FText::GetEmpty(), Size, true, Color), Name);
	AddShadow(Text);
	Text->SetVisibility(ESlateVisibility::HitTestInvisible);
	if (UCanvasPanelSlot* TextSlot = Root->AddChildToCanvas(Text))
	{
		TextSlot->SetAnchors(FAnchors(Anchor.X, Anchor.Y));
		TextSlot->SetAlignment(Anchor);
		TextSlot->SetAutoSize(true);
	}
	return Text;
}

void USamsaraBattleWidget::BuildLayout()
{
	Root = Make<UCanvasPanel>(TEXT("Root"));
	Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	WidgetTree->RootWidget = Root;

	// 미리보기 글자는 디자이너에서 보이라고 넣어 둔 것이다. 게임에서는 매 프레임 덮어쓴다
	AddText(FVector2D(0.5f, 0.03f), 28, FLinearColor::White, TEXT("TurnText"))->SetText(LOCTEXT("TurnPreview", "내 턴   30초"));
	AddText(FVector2D(0.5f, 0.12f), 22, FLinearColor(1.f, 0.85f, 0.4f), TEXT("NoticeText"));
	AddText(FVector2D(0.5f, 0.42f), 56, FLinearColor(1.f, 0.85f, 0.4f), TEXT("ResultText"));

	LobbyButton = Named(SamsaraUI::MakeButton(WidgetTree, LOCTEXT("ToLobby", "로비로"), 24), TEXT("LobbyButton"));
	LobbyButton->SetVisibility(ESlateVisibility::Collapsed);
	if (UCanvasPanelSlot* ButtonSlot = Root->AddChildToCanvas(LobbyButton))
	{
		ButtonSlot->SetAnchors(FAnchors(0.5f, 0.56f));
		ButtonSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		ButtonSlot->SetAutoSize(true);
	}
	// 좌측 하단: 유닛 선택 버튼 (한 줄에 3개)
	UnitButtonGrid = Make<UUniformGridPanel>(TEXT("UnitButtonGrid"));
	UnitButtonGrid->SetSlotPadding(FMargin(4.f));
	// 밝은 바닥 위에서도 이름이 읽히도록 어두운 바탕을 깐다
	UnitButtonPanel = Make<UBorder>(TEXT("UnitButtonPanel"));
	UnitButtonPanel->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.55f));
	UnitButtonPanel->SetPadding(FMargin(6.f));
	UnitButtonPanel->SetContent(UnitButtonGrid);
	if (UCanvasPanelSlot* GridSlot = Root->AddChildToCanvas(UnitButtonPanel))
	{
		GridSlot->SetAnchors(FAnchors(0.f, 1.f));
		GridSlot->SetAlignment(FVector2D(0.f, 1.f));
		GridSlot->SetPosition(FVector2D(16.f, -16.f));
		GridSlot->SetAutoSize(true);
	}
	BuildActionButtons();
	BuildUnitInfo();
	// 좌우를 바꾸려면 마지막 값을 서로 바꾸거나 WBP_Battle에서 두 창을 옮긴다
	BuildSynergy(TEXT("SynergyPanel"), TEXT("SynergyList"), LOCTEXT("MySynergyTitle", "우리 팀 시너지"), true);
	BuildSynergy(TEXT("EnemySynergyPanel"), TEXT("EnemySynergyList"), LOCTEXT("EnemySynergyTitle", "상대 팀 시너지"), false);
	BuildCover();
}

void USamsaraBattleWidget::BuildUnitInfo()
{
	// [얼굴] [번호 이름 / 체력 막대 / 스탯]
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();

	UnitInfoFace = Make<UImage>(TEXT("UnitInfoFace"));
	USizeBox* FaceBox = WidgetTree->ConstructWidget<USizeBox>();
	FaceBox->SetWidthOverride(72.f);
	FaceBox->SetHeightOverride(72.f);
	FaceBox->SetContent(UnitInfoFace);
	UBorder* FaceFrame = WidgetTree->ConstructWidget<UBorder>();
	FaceFrame->SetBrushColor(FLinearColor(1.f, 0.75f, 0.25f));
	FaceFrame->SetPadding(FMargin(3.f));
	FaceFrame->SetContent(FaceBox);
	if (UHorizontalBoxSlot* FaceSlot = Row->AddChildToHorizontalBox(FaceFrame))
	{
		FaceSlot->SetVerticalAlignment(VAlign_Center);
		FaceSlot->SetPadding(FMargin(0.f, 0.f, 10.f, 0.f));
	}

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	UnitInfoName = Named(SamsaraUI::MakeText(WidgetTree, LOCTEXT("UnitInfoNamePreview", "1  이름"), 18, true), TEXT("UnitInfoName"));
	UnitInfoName->SetJustification(ETextJustify::Left);
	Column->AddChildToVerticalBox(UnitInfoName);

	// 체력 막대 위에 "현재/최대"를 겹친다
	UOverlay* HealthStack = WidgetTree->ConstructWidget<UOverlay>();
	UnitInfoHealthBar = Make<UProgressBar>(TEXT("UnitInfoHealthBar"));
	UnitInfoHealthBar->SetPercent(1.f);
	UnitInfoHealthBar->SetFillColorAndOpacity(FLinearColor(0.25f, 0.8f, 0.3f));
	if (UOverlaySlot* BarSlot = HealthStack->AddChildToOverlay(UnitInfoHealthBar))
	{
		BarSlot->SetHorizontalAlignment(HAlign_Fill);
		BarSlot->SetVerticalAlignment(VAlign_Fill);
	}
	UnitInfoHealthText = Named(SamsaraUI::MakeText(WidgetTree, LOCTEXT("UnitInfoHealthPreview", "체력 100 / 100"), 12, true), TEXT("UnitInfoHealthText"));
	AddShadow(UnitInfoHealthText);
	if (UOverlaySlot* HealthTextSlot = HealthStack->AddChildToOverlay(UnitInfoHealthText))
	{
		HealthTextSlot->SetHorizontalAlignment(HAlign_Center);
		HealthTextSlot->SetVerticalAlignment(VAlign_Center);
	}
	USizeBox* HealthBox = WidgetTree->ConstructWidget<USizeBox>();
	HealthBox->SetWidthOverride(260.f);
	HealthBox->SetHeightOverride(18.f);
	HealthBox->SetContent(HealthStack);
	if (UVerticalBoxSlot* HealthSlot = Column->AddChildToVerticalBox(HealthBox))
	{
		HealthSlot->SetPadding(FMargin(0.f, 4.f));
	}

	UnitInfoStats = Named(SamsaraUI::MakeText(WidgetTree, LOCTEXT("UnitInfoStatsPreview", "공격력 0     방어력 0     속도 0"), 14, false, FLinearColor(0.9f, 0.9f, 0.9f)), TEXT("UnitInfoStats"));
	UnitInfoStats->SetJustification(ETextJustify::Left);
	Column->AddChildToVerticalBox(UnitInfoStats);
	if (UHorizontalBoxSlot* ColumnSlot = Row->AddChildToHorizontalBox(Column))
	{
		ColumnSlot->SetVerticalAlignment(VAlign_Center);
	}

	// 장착 무기: 이미지 위에 "장비", 장착하지 않았으면 빈 칸에 "없음"
	UVerticalBox* WeaponColumn = WidgetTree->ConstructWidget<UVerticalBox>();
	UTextBlock* WeaponTitle = SamsaraUI::MakeText(WidgetTree, LOCTEXT("UnitInfoWeapon", "장비"), 12, true, FLinearColor(0.8f, 0.8f, 0.8f));
	WeaponColumn->AddChildToVerticalBox(WeaponTitle)->SetHorizontalAlignment(HAlign_Center);
	UOverlay* WeaponStack = WidgetTree->ConstructWidget<UOverlay>();
	UBorder* WeaponBack = WidgetTree->ConstructWidget<UBorder>();
	WeaponBack->SetBrushColor(FLinearColor(0.08f, 0.08f, 0.1f, 1.f));
	if (UOverlaySlot* BackSlot = WeaponStack->AddChildToOverlay(WeaponBack))
	{
		BackSlot->SetHorizontalAlignment(HAlign_Fill);
		BackSlot->SetVerticalAlignment(VAlign_Fill);
	}
	UnitInfoWeapon = Make<UImage>(TEXT("UnitInfoWeapon"));
	if (UOverlaySlot* ImageSlot = WeaponStack->AddChildToOverlay(UnitInfoWeapon))
	{
		ImageSlot->SetHorizontalAlignment(HAlign_Fill);
		ImageSlot->SetVerticalAlignment(VAlign_Fill);
	}
	UnitInfoNoWeapon = Named(SamsaraUI::MakeText(WidgetTree, LOCTEXT("UnitInfoNoWeapon", "없음"), 12, false, FLinearColor(0.6f, 0.6f, 0.6f)), TEXT("UnitInfoNoWeapon"));
	if (UOverlaySlot* NoneSlot = WeaponStack->AddChildToOverlay(UnitInfoNoWeapon))
	{
		NoneSlot->SetHorizontalAlignment(HAlign_Center);
		NoneSlot->SetVerticalAlignment(VAlign_Center);
	}
	USizeBox* WeaponBox = WidgetTree->ConstructWidget<USizeBox>();
	WeaponBox->SetWidthOverride(52.f);
	WeaponBox->SetHeightOverride(52.f);
	WeaponBox->SetContent(WeaponStack);
	UBorder* WeaponFrame = WidgetTree->ConstructWidget<UBorder>();
	WeaponFrame->SetBrushColor(FLinearColor(0.45f, 0.45f, 0.5f));
	WeaponFrame->SetPadding(FMargin(2.f));
	WeaponFrame->SetContent(WeaponBox);
	WeaponColumn->AddChildToVerticalBox(WeaponFrame)->SetHorizontalAlignment(HAlign_Center);
	if (UHorizontalBoxSlot* WeaponSlot = Row->AddChildToHorizontalBox(WeaponColumn))
	{
		WeaponSlot->SetVerticalAlignment(VAlign_Center);
		WeaponSlot->SetPadding(FMargin(12.f, 0.f, 0.f, 0.f));
	}

	UnitInfoPanel = Make<UBorder>(TEXT("UnitInfoPanel"));
	UnitInfoPanel->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.55f));
	UnitInfoPanel->SetPadding(FMargin(8.f));
	UnitInfoPanel->SetContent(Row);
	if (UCanvasPanelSlot* PanelSlot = Root->AddChildToCanvas(UnitInfoPanel))
	{
		PanelSlot->SetAnchors(FAnchors(0.5f, 1.f));
		PanelSlot->SetAlignment(FVector2D(0.5f, 1.f));
		PanelSlot->SetPosition(FVector2D(0.f, -16.f)); // 좌우 하단 패널과 같은 높이
		PanelSlot->SetAutoSize(true);
	}
}

void USamsaraBattleWidget::UpdateUnitInfo(const ASamsaraBattleUnit* Unit)
{
	UnitInfoPanel->SetVisibility(Unit ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (!Unit)
	{
		UnitInfoShown = nullptr;
		return;
	}
	if (UnitInfoShown != Unit)
	{
		UnitInfoShown = Unit;
		if (UTexture2D* Face = Unit->GetCharacter().Icon.LoadSynchronous())
		{
			UnitInfoFace->SetBrushFromTexture(Face);
		}
		UnitInfoName->SetText(FText::Format(LOCTEXT("UnitInfoName", "{0}  {1}"), Unit->Number, Unit->GetCharacter().DisplayName));
	}
	// 장착 무기는 유닛보다 늦게 복제될 수 있어 매번 확인한다
	const USamsaraGameInstance* GI = GetGameInstance<USamsaraGameInstance>();
	const USamsaraDeckConfig* DeckConfig = GI ? GI->GetDeckConfig() : nullptr;
	const FSamsaraWeaponDef* Weapon = DeckConfig && !Unit->WeaponId.IsNone() ? DeckConfig->FindWeapon(Unit->WeaponId) : nullptr;
	UTexture2D* WeaponTexture = Weapon ? Weapon->Icon.LoadSynchronous() : nullptr;
	if (WeaponTexture)
	{
		if (UnitInfoWeapon->GetBrush().GetResourceObject() != WeaponTexture)
		{
			UnitInfoWeapon->SetBrushFromTexture(WeaponTexture);
		}
		UnitInfoWeapon->SetVisibility(ESlateVisibility::HitTestInvisible);
		UnitInfoNoWeapon->SetVisibility(ESlateVisibility::Collapsed);
	}
	else
	{
		UnitInfoWeapon->SetVisibility(ESlateVisibility::Collapsed);
		UnitInfoNoWeapon->SetText(Weapon ? Weapon->DisplayName : LOCTEXT("UnitInfoNoWeapon", "없음"));
		UnitInfoNoWeapon->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	UnitInfoHealthBar->SetPercent(static_cast<float>(Unit->Health) / FMath::Max(1, Unit->MaxHealth));
	UnitInfoHealthText->SetText(FText::Format(LOCTEXT("UnitInfoHealth", "체력 {0} / {1}"), Unit->Health, Unit->MaxHealth));
	UnitInfoStats->SetText(FText::Format(LOCTEXT("UnitInfoStats", "공격력 {0}     방어력 {1}     속도 {2}"), Unit->Attack, Unit->Defense, Unit->Speed));
}

void USamsaraBattleWidget::BuildSynergy(const TCHAR* PanelName, const TCHAR* ListName, const FText& Title, bool bLeft)
{
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	Column->AddChildToVerticalBox(SamsaraUI::MakeText(WidgetTree, Title, 14, true, FLinearColor(0.85f, 0.85f, 0.85f)))->SetHorizontalAlignment(HAlign_Left);
	Column->AddChildToVerticalBox(Make<UVerticalBox>(ListName));
	USizeBox* Width = WidgetTree->ConstructWidget<USizeBox>();
	Width->SetMinDesiredWidth(190.f);
	Width->SetContent(Column);

	UBorder* Panel = Make<UBorder>(PanelName);
	Panel->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.55f));
	Panel->SetPadding(FMargin(10.f, 8.f));
	Panel->SetContent(Width);
	if (UCanvasPanelSlot* PanelSlot = Root->AddChildToCanvas(Panel))
	{
		const float Side = bLeft ? 0.f : 1.f;
		PanelSlot->SetAnchors(FAnchors(Side, 0.5f));
		PanelSlot->SetAlignment(FVector2D(Side, 0.5f));
		PanelSlot->SetPosition(FVector2D(bLeft ? 16.f : -16.f, 0.f));
		PanelSlot->SetAutoSize(true);
	}
}

void USamsaraBattleWidget::UpdateSynergy(FSamsaraSynergyView& View, const ASamsaraBattleGameState& Battle, int32 Team)
{
	const USamsaraGameInstance* GI = GetGameInstance<USamsaraGameInstance>();
	const USamsaraDeckConfig* Config = GI ? GI->GetDeckConfig() : nullptr;
	if (!View.Panel || !View.List || !Config)
	{
		return;
	}
	TArray<TObjectPtr<ASamsaraBattleUnit>> Units;
	for (ASamsaraBattleUnit* Unit : Battle.GetUnits())
	{
		if (Unit->Team == Team && !Unit->GetCharacter().Id.IsNone())
		{
			Units.Add(Unit);
		}
	}
	Units.Sort([](const ASamsaraBattleUnit& A, const ASamsaraBattleUnit& B) { return A.Number < B.Number; });
	if (View.Units == Units)
	{
		return;
	}
	View.Units = Units;

	// 덱 편성 화면과 같은 기준으로 센다. 쓰러진 유닛도 편성에 있으므로 그대로 센다
	struct FTraitCount { const FSamsaraCharacterDef* Character; int32 Count; };
	TArray<FTraitCount> Traits;
	for (const ASamsaraBattleUnit* Unit : Units)
	{
		const FSamsaraCharacterDef& Character = Unit->GetCharacter();
		if (Character.Trait.IsEmpty())
		{
			continue;
		}
		FTraitCount* Found = Traits.FindByPredicate([&Character](const FTraitCount& Item) { return Item.Character->Trait.ToString() == Character.Trait.ToString(); });
		if (Found)
		{
			++Found->Count;
		}
		else
		{
			Traits.Add({ &Character, 1 });
		}
	}
	// 인원이 많은(단계가 높은) 특성부터, 같으면 편성 순서대로
	Traits.StableSort([](const FTraitCount& A, const FTraitCount& B) { return A.Count > B.Count; });

	View.List->ClearChildren();
	const FLinearColor Dimmed(0.5f, 0.5f, 0.53f);
	for (const FTraitCount& Trait : Traits)
	{
		const ESamsaraSynergyTier Tier = Config->GetTier(Trait.Count);
		const bool bActive = Tier != ESamsaraSynergyTier::None;
		const FLinearColor Color = SamsaraUI::TierColor(Tier);

		// [단계 색 테두리의 아이콘] [인원 수] [특성 이름 / 단계별 필요 인원]
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
		USizeBox* IconBox = WidgetTree->ConstructWidget<USizeBox>();
		IconBox->SetWidthOverride(36.f);
		IconBox->SetHeightOverride(36.f);
		if (UTexture2D* Texture = Trait.Character->TraitIcon.LoadSynchronous())
		{
			UImage* Icon = WidgetTree->ConstructWidget<UImage>();
			Icon->SetBrushFromTexture(Texture);
			Icon->SetOpacity(bActive ? 1.f : 0.45f);
			IconBox->SetContent(Icon);
		}
		UBorder* IconBack = WidgetTree->ConstructWidget<UBorder>();
		IconBack->SetBrushColor(FLinearColor(0.05f, 0.05f, 0.07f));
		IconBack->SetPadding(FMargin(0.f));
		IconBack->SetContent(IconBox);
		UBorder* IconFrame = WidgetTree->ConstructWidget<UBorder>();
		IconFrame->SetBrushColor(Color);
		IconFrame->SetPadding(FMargin(3.f));
		IconFrame->SetContent(IconBack);
		Row->AddChildToHorizontalBox(IconFrame)->SetVerticalAlignment(VAlign_Center);

		UTextBlock* CountText = SamsaraUI::MakeText(WidgetTree, FText::AsNumber(Trait.Count), 20, true, bActive ? FLinearColor::White : Dimmed);
		AddShadow(CountText);
		USizeBox* CountBox = WidgetTree->ConstructWidget<USizeBox>();
		CountBox->SetWidthOverride(32.f);
		CountBox->SetContent(CountText);
		Row->AddChildToHorizontalBox(CountBox)->SetVerticalAlignment(VAlign_Center);

		UVerticalBox* Texts = WidgetTree->ConstructWidget<UVerticalBox>();
		UTextBlock* NameText = SamsaraUI::MakeText(WidgetTree, Trait.Character->Trait, 15, bActive, bActive ? FLinearColor::White : Dimmed);
		AddShadow(NameText);
		Texts->AddChildToVerticalBox(NameText)->SetHorizontalAlignment(HAlign_Left);
		// 지금 단계의 필요 인원만 단계 색으로 밝힌다: 2 > 4 > 6
		UHorizontalBox* Steps = WidgetTree->ConstructWidget<UHorizontalBox>();
		const int32 Needed[] = { Config->BronzeCount, Config->SilverCount, Config->GoldCount };
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Needed); ++Index)
		{
			if (Index > 0)
			{
				Steps->AddChildToHorizontalBox(SamsaraUI::MakeText(WidgetTree, INVTEXT(" > "), 12, false, Dimmed));
			}
			const bool bCurrent = static_cast<int32>(Tier) == Index + 1;
			UTextBlock* StepText = SamsaraUI::MakeText(WidgetTree, FText::AsNumber(Needed[Index]), 12, bCurrent, bCurrent ? Color : Dimmed);
			AddShadow(StepText);
			Steps->AddChildToHorizontalBox(StepText);
		}
		Texts->AddChildToVerticalBox(Steps)->SetHorizontalAlignment(HAlign_Left);
		Row->AddChildToHorizontalBox(Texts)->SetVerticalAlignment(VAlign_Center);

		View.List->AddChildToVerticalBox(Row)->SetPadding(FMargin(0.f, 6.f, 0.f, 0.f));
	}
	// 맵 클릭을 막지 않는다
	View.Panel->SetVisibility(Traits.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
}

void USamsaraBattleWidget::BuildActionButtons()
{
	// 스킬, 기본공격, 이동은 정사각형, 실행과 취소는 가로로 긴 직사각형
	constexpr float Square = 64.f;
	constexpr float WideWidth = 106.f;
	constexpr float WideHeight = 44.f;
	struct FRowItem { ESamsaraActionButton Action; FText Name; FText Key; float Width; float Height; };
	const TArray<TArray<FRowItem>> Rows = {
		{
			{ ESamsaraActionButton::SkillE, LOCTEXT("ActSkill1", "스킬1"), LOCTEXT("KeyE", "E"), Square, Square },
			{ ESamsaraActionButton::SkillR, LOCTEXT("ActSkill2", "스킬2"), LOCTEXT("KeyR", "R"), Square, Square },
			{ ESamsaraActionButton::Ultimate, LOCTEXT("ActSkill3", "스킬3"), LOCTEXT("KeyT", "T"), Square, Square },
		},
		{
			{ ESamsaraActionButton::Basic, LOCTEXT("ActBasic", "기본공격"), LOCTEXT("KeyF", "F"), Square, Square },
			{ ESamsaraActionButton::Move, LOCTEXT("ActMove", "이동"), LOCTEXT("KeyQ", "Q"), Square, Square },
		},
		{
			{ ESamsaraActionButton::Execute, LOCTEXT("ActExecute", "실행"), LOCTEXT("KeySpace", "스페이스바"), WideWidth, WideHeight },
			{ ESamsaraActionButton::Cancel, LOCTEXT("ActCancel", "취소"), LOCTEXT("KeyRightClick", "우클릭"), WideWidth, WideHeight },
		},
	};

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	for (const TArray<FRowItem>& Row : Rows)
	{
		UHorizontalBox* Line = WidgetTree->ConstructWidget<UHorizontalBox>();
		if (&Row == &Rows[1])
		{
			// 기본공격 왼쪽: 패시브 스킬 칸. 버튼이 아니라 누를 수 없다. 패시브 내용은 기획 미정
			UVerticalBox* Texts = WidgetTree->ConstructWidget<UVerticalBox>();
			Texts->AddChildToVerticalBox(SamsaraUI::MakeText(WidgetTree, LOCTEXT("Passive", "패시브"), 13, true, FLinearColor(0.85f, 0.85f, 0.85f)))->SetHorizontalAlignment(HAlign_Center);
			Texts->AddChildToVerticalBox(SamsaraUI::MakeText(WidgetTree, LOCTEXT("PassiveUndecided", "미정"), 12, false, FLinearColor(0.6f, 0.6f, 0.6f)))->SetHorizontalAlignment(HAlign_Center);
			UBorder* Plate = WidgetTree->ConstructWidget<UBorder>();
			Plate->SetBrush(FSlateRoundedBoxBrush(FLinearColor(0.12f, 0.12f, 0.14f, 1.f), 4.f, FLinearColor(0.45f, 0.45f, 0.5f, 1.f), 1.f));
			Plate->SetHorizontalAlignment(HAlign_Center);
			Plate->SetVerticalAlignment(VAlign_Center);
			Plate->SetContent(Texts);
			Plate->SetToolTipText(LOCTEXT("PassiveTip", "패시브 스킬 (미정)"));
			USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>();
			Box->SetWidthOverride(Square);
			Box->SetHeightOverride(Square);
			Box->SetContent(Plate);
			UBorder* Frame = WidgetTree->ConstructWidget<UBorder>();
			Frame->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.f));
			Frame->SetPadding(FMargin(3.f));
			Frame->SetContent(Box);
			if (UHorizontalBoxSlot* PassiveSlot = Line->AddChildToHorizontalBox(Frame))
			{
				PassiveSlot->SetPadding(FMargin(2.f));
			}
		}
		for (const FRowItem& Item : Row)
		{
			FSamsaraActionButton& Entry = ActionButtons.AddDefaulted_GetRef();
			Entry.Action = Item.Action;

			// 버튼 안에 위는 행동 이름, 아래는 키
			const TCHAR* ActionName = ActionNames[static_cast<int32>(Item.Action)];
			Entry.Button = Cast<USamsaraButton>(SamsaraUI::MakeButton(WidgetTree, Item.Name, 14, nullptr, USamsaraButton::StaticClass()));
			Named(Entry.Button.Get(), *FString::Printf(TEXT("%sButton"), ActionName));
			Entry.Button->Payload = static_cast<int32>(Item.Action);
			UVerticalBox* Texts = WidgetTree->ConstructWidget<UVerticalBox>();
			UTextBlock* NameText = SamsaraUI::MakeText(WidgetTree, Item.Name, 13, true, FLinearColor(0.05f, 0.05f, 0.07f));
			UTextBlock* KeyText = SamsaraUI::MakeText(WidgetTree, Item.Key, 12, true, FLinearColor(0.35f, 0.22f, 0.02f));
			Texts->AddChildToVerticalBox(NameText)->SetHorizontalAlignment(HAlign_Center);
			Texts->AddChildToVerticalBox(KeyText)->SetHorizontalAlignment(HAlign_Center);
			Entry.Button->SetContent(Texts);
			// 정사각형 버튼에 "기본공격"이 다 들어가도록 기본 버튼의 좌우 여백을 없앤다
			FButtonStyle Style = Entry.Button->GetStyle();
			Style.SetNormalPadding(FMargin(0.f));
			Style.SetPressedPadding(FMargin(0.f));
			Entry.Button->SetStyle(Style);
			if (UButtonSlot* TextSlot = Cast<UButtonSlot>(Texts->Slot))
			{
				TextSlot->SetPadding(FMargin(2.f));
				TextSlot->SetHorizontalAlignment(HAlign_Center);
				TextSlot->SetVerticalAlignment(VAlign_Center);
			}

			USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>();
			Box->SetWidthOverride(Item.Width);
			Box->SetHeightOverride(Item.Height);
			Box->SetContent(Entry.Button);
			Entry.Frame = Make<UBorder>(*FString::Printf(TEXT("%sFrame"), ActionName));
			Entry.Frame->SetPadding(FMargin(3.f));
			Entry.Frame->SetContent(Box);
			if (UHorizontalBoxSlot* ItemSlot = Line->AddChildToHorizontalBox(Entry.Frame))
			{
				ItemSlot->SetPadding(FMargin(2.f));
			}
		}
		if (UVerticalBoxSlot* LineSlot = Column->AddChildToVerticalBox(Line))
		{
			LineSlot->SetHorizontalAlignment(HAlign_Right);
		}
	}

	ActionButtonPanel = Make<UBorder>(TEXT("ActionButtonPanel"));
	ActionButtonPanel->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.55f));
	ActionButtonPanel->SetPadding(FMargin(6.f));
	ActionButtonPanel->SetContent(Column);
	if (UCanvasPanelSlot* PanelSlot = Root->AddChildToCanvas(ActionButtonPanel))
	{
		PanelSlot->SetAnchors(FAnchors(1.f, 1.f));
		PanelSlot->SetAlignment(FVector2D(1.f, 1.f));
		PanelSlot->SetPosition(FVector2D(-16.f, -16.f));
		PanelSlot->SetAutoSize(true);
	}
}

void USamsaraBattleWidget::UpdateActionButtons(const ASamsaraBattleGameState& Battle, const ASamsaraBattlePlayerController& Player)
{
	const bool bCanCommand = Player.CanCommand();
	const bool bHasUnit = bCanCommand && Player.GetSelectedUnit();
	const ESamsaraTargeting Targeting = Player.GetTargeting();
	for (const FSamsaraActionButton& Entry : ActionButtons)
	{
		bool bEnabled = bHasUnit;
		bool bActive = false;
		switch (Entry.Action)
		{
		case ESamsaraActionButton::Basic:
			bActive = Targeting == ESamsaraTargeting::Skill || Player.HasSkillPoint();
			break;
		case ESamsaraActionButton::Move:
			bActive = Targeting == ESamsaraTargeting::Move || Player.HasMovePoint();
			break;
		case ESamsaraActionButton::Execute:
			bEnabled = bCanCommand; // 정한 지점이 없으면 바로 턴을 끝낸다
			break;
		case ESamsaraActionButton::Cancel:
			bEnabled = bHasUnit && (Targeting != ESamsaraTargeting::None || Player.HasMovePoint() || Player.HasSkillPoint());
			break;
		default:
			// 스킬1~3은 내용이 미정이라 눌러도 안내만 나온다
			break;
		}
		bActive = bActive && bHasUnit;
		Entry.Button->SetIsEnabled(bEnabled);
		Entry.Button->SetHighlighted(bActive);
		Entry.Frame->SetBrushColor(bActive ? FLinearColor(1.f, 0.75f, 0.25f) : FLinearColor(0.f, 0.f, 0.f, 0.f));
	}
	ActionButtonPanel->SetVisibility(Battle.Phase == ESamsaraBattlePhase::Finished ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
}

void USamsaraBattleWidget::HandleActionButtonClicked(int32 Action)
{
	ASamsaraBattlePlayerController* Player = GetOwningPlayer<ASamsaraBattlePlayerController>();
	if (!Player)
	{
		return;
	}
	switch (static_cast<ESamsaraActionButton>(Action))
	{
	case ESamsaraActionButton::SkillE: Player->BeginSkillTargeting(ESamsaraSkillSlot::SkillE); break;
	case ESamsaraActionButton::SkillR: Player->BeginSkillTargeting(ESamsaraSkillSlot::SkillR); break;
	case ESamsaraActionButton::Ultimate: Player->BeginSkillTargeting(ESamsaraSkillSlot::Ultimate); break;
	case ESamsaraActionButton::Basic: Player->BeginSkillTargeting(ESamsaraSkillSlot::Basic); break;
	case ESamsaraActionButton::Move: Player->BeginMoveTargeting(); break;
	case ESamsaraActionButton::Execute: Player->ExecuteTurn(); break;
	case ESamsaraActionButton::Cancel: Player->CancelLast(); break;
	}
}

void USamsaraBattleWidget::UpdateUnitButtons(const ASamsaraBattleGameState& Battle, const ASamsaraBattlePlayerController& Player)
{
	const bool bAlone = GetWorld()->GetNetMode() == NM_Standalone;
	const int32 MyTeam = bAlone ? Battle.CurrentTeam : Player.Team;
	TArray<ASamsaraBattleUnit*> Mine = Battle.GetUnits().FilterByPredicate([MyTeam](const ASamsaraBattleUnit* Unit)
	{
		return Unit->Team == MyTeam && !Unit->GetCharacter().Id.IsNone();
	});
	Mine.Sort([](const ASamsaraBattleUnit& A, const ASamsaraBattleUnit& B) { return A.Number < B.Number; });

	bool bSame = Mine.Num() == UnitButtons.Num();
	for (int32 Index = 0; bSame && Index < Mine.Num(); ++Index)
	{
		bSame = UnitButtons[Index].Unit == Mine[Index];
	}
	if (!bSame)
	{
		UnitButtonGrid->ClearChildren();
		UnitButtons.Reset();
		constexpr int32 Columns = 3;
		for (int32 Index = 0; Index < Mine.Num(); ++Index)
		{
			ASamsaraBattleUnit* Unit = Mine[Index];
			FSamsaraUnitButton& Entry = UnitButtons.AddDefaulted_GetRef();
			Entry.Unit = Unit;

			Entry.Button = Cast<USamsaraButton>(SamsaraUI::MakeButton(WidgetTree, Unit->GetCharacter().DisplayName, 11, nullptr, USamsaraButton::StaticClass()));
			Entry.Button->Payload = Unit->Number;
			Entry.Button->DisableKeyboardFocus();
			Entry.Button->OnClickedWithPayload.BindUObject(this, &USamsaraBattleWidget::HandleUnitButtonClicked);
			Entry.Button->SetToolTipText(Unit->GetCharacter().DisplayName);
			if (UTexture2D* Face = Unit->GetCharacter().Icon.LoadSynchronous())
			{
				UImage* Picture = WidgetTree->ConstructWidget<UImage>();
				Picture->SetBrushFromTexture(Face);
				Entry.Button->SetContent(Picture);
				FButtonStyle Style = Entry.Button->GetStyle();
				Style.SetNormalPadding(FMargin(0.f));
				Style.SetPressedPadding(FMargin(0.f));
				Entry.Button->SetStyle(Style);
				if (UButtonSlot* PictureSlot = Cast<UButtonSlot>(Picture->Slot))
				{
					PictureSlot->SetPadding(FMargin(2.f));
					PictureSlot->SetHorizontalAlignment(HAlign_Fill);
					PictureSlot->SetVerticalAlignment(VAlign_Fill);
				}
			}

			// 얼굴 위 좌측 상단에 숫자키, 아래에 체력 막대를 겹친다 (클릭은 버튼으로 통과)
			UOverlay* Stack = WidgetTree->ConstructWidget<UOverlay>();
			if (UOverlaySlot* ButtonSlot = Stack->AddChildToOverlay(Entry.Button))
			{
				ButtonSlot->SetHorizontalAlignment(HAlign_Fill);
				ButtonSlot->SetVerticalAlignment(VAlign_Fill);
			}
			UTextBlock* KeyText = SamsaraUI::MakeText(WidgetTree, FText::AsNumber(Unit->Number), 14, true);
			UBorder* KeyBack = WidgetTree->ConstructWidget<UBorder>();
			KeyBack->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.75f));
			KeyBack->SetPadding(FMargin(6.f, 0.f));
			KeyBack->SetContent(KeyText);
			KeyBack->SetVisibility(ESlateVisibility::HitTestInvisible);
			if (UOverlaySlot* KeySlot = Stack->AddChildToOverlay(KeyBack))
			{
				KeySlot->SetHorizontalAlignment(HAlign_Left);
				KeySlot->SetVerticalAlignment(VAlign_Top);
				KeySlot->SetPadding(FMargin(4.f));
			}
			USizeBox* BarBox = WidgetTree->ConstructWidget<USizeBox>();
			BarBox->SetHeightOverride(6.f);
			BarBox->SetVisibility(ESlateVisibility::HitTestInvisible);
			Entry.HealthBar = WidgetTree->ConstructWidget<UProgressBar>();
			Entry.HealthBar->SetFillColorAndOpacity(TextTeamColors[Unit->Team]);
			BarBox->AddChild(Entry.HealthBar);
			if (UOverlaySlot* BarSlot = Stack->AddChildToOverlay(BarBox))
			{
				BarSlot->SetHorizontalAlignment(HAlign_Fill);
				BarSlot->SetVerticalAlignment(VAlign_Bottom);
				BarSlot->SetPadding(FMargin(4.f));
			}

			USizeBox* Square = WidgetTree->ConstructWidget<USizeBox>();
			Square->SetWidthOverride(72.f);
			Square->SetHeightOverride(72.f);
			Square->SetContent(Stack);
			Entry.Frame = WidgetTree->ConstructWidget<UBorder>();
			Entry.Frame->SetPadding(FMargin(4.f));
			Entry.Frame->SetContent(Square);

			UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
			Column->AddChildToVerticalBox(Entry.Frame);
			UTextBlock* NameText = SamsaraUI::MakeText(WidgetTree, Unit->GetCharacter().DisplayName, 12, true);
			AddShadow(NameText);
			Entry.Name = NameText;
			if (UVerticalBoxSlot* NameSlot = Column->AddChildToVerticalBox(NameText))
			{
				NameSlot->SetHorizontalAlignment(HAlign_Center);
			}
			if (UUniformGridSlot* CellSlot = UnitButtonGrid->AddChildToUniformGrid(Column, Index / Columns, Index % Columns))
			{
				CellSlot->SetHorizontalAlignment(HAlign_Center);
			}
		}
	}

	const bool bCanCommand = Player.CanCommand();
	for (const FSamsaraUnitButton& Entry : UnitButtons)
	{
		const bool bAlive = Entry.Unit && Entry.Unit->IsAlive();
		const bool bSelected = bCanCommand && Entry.Unit == Player.GetSelectedUnit();
		Entry.Button->SetIsEnabled(bCanCommand && bAlive);
		Entry.Button->SetHighlighted(bSelected);
		Entry.Frame->SetBrushColor(bSelected ? FLinearColor(1.f, 0.75f, 0.25f) : FLinearColor(0.f, 0.f, 0.f, 0.5f));
		Entry.Frame->SetRenderOpacity(bAlive ? 1.f : 0.35f);
		Entry.Name->SetColorAndOpacity(FSlateColor(bSelected ? FLinearColor(1.f, 0.8f, 0.3f) : FLinearColor::White));
		Entry.HealthBar->SetPercent(Entry.Unit ? static_cast<float>(Entry.Unit->Health) / FMath::Max(1, Entry.Unit->MaxHealth) : 0.f);
	}
	UnitButtonPanel->SetVisibility(UnitButtons.IsEmpty() ? ESlateVisibility::Collapsed : Battle.Phase == ESamsaraBattlePhase::Finished ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
}

void USamsaraBattleWidget::HandleUnitButtonClicked(int32 Number)
{
	if (ASamsaraBattlePlayerController* Player = GetOwningPlayer<ASamsaraBattlePlayerController>())
	{
		Player->SelectUnit(Number);
	}
}

void USamsaraBattleWidget::BuildCover()
{
	// 로딩 속도가 달라도 상대 위치가 드러나지 않도록 불투명하게 덮는다
	Cover = Make<UBorder>(TEXT("Cover"));
	Cover->SetBrushColor(FLinearColor(0.02f, 0.02f, 0.03f, 1.f));
	Cover->SetPadding(FMargin(0.f));
	Cover->SetHorizontalAlignment(HAlign_Fill);
	Cover->SetVerticalAlignment(VAlign_Fill);
	Cover->SetVisibility(ESlateVisibility::Collapsed); // 디자이너에서 다른 위젯을 가리지 않게. 게임에서는 BindLayout에서 켠다
	if (UCanvasPanelSlot* CoverSlot = Root->AddChildToCanvas(Cover))
	{
		CoverSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		CoverSlot->SetOffsets(FMargin(0.f));
		CoverSlot->SetZOrder(100);
	}
	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	Cover->SetContent(Canvas);

	auto Place = [Canvas](UWidget* Widget, float Height)
	{
		UCanvasPanelSlot* WidgetSlot = Canvas->AddChildToCanvas(Widget);
		WidgetSlot->SetAnchors(FAnchors(0.5f, Height));
		WidgetSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		WidgetSlot->SetAutoSize(true);
		return WidgetSlot;
	};
	CoverTitle = Named(SamsaraUI::MakeText(WidgetTree, LOCTEXT("CoverTitlePreview", "로딩 중"), 56, true), TEXT("CoverTitle"));
	Place(CoverTitle, 0.2f);
	CoverText = Named(SamsaraUI::MakeText(WidgetTree, FText::GetEmpty(), 26, true), TEXT("CoverText"));
	Place(CoverText, 0.8f);

	Coin = Make<UBorder>(TEXT("Coin"));
	Coin->SetHorizontalAlignment(HAlign_Center);
	Coin->SetVerticalAlignment(VAlign_Center);
	Coin->SetVisibility(ESlateVisibility::Collapsed);
	CoinText = Named(SamsaraUI::MakeText(WidgetTree, FText::GetEmpty(), 44, true, FLinearColor(0.08f, 0.06f, 0.03f)), TEXT("CoinText"));
	Coin->SetContent(CoinText);
	if (UCanvasPanelSlot* CoinSlot = Place(Coin, 0.52f))
	{
		CoinSlot->SetAutoSize(false);
		CoinSlot->SetSize(FVector2D(220.f, 220.f));
	}
}

void USamsaraBattleWidget::UpdateCover(const ASamsaraBattleGameState* Battle, const ASamsaraBattlePlayerController* Player)
{
	const bool bCoinToss = Battle && Player && Battle->Phase == ESamsaraBattlePhase::CoinToss;
	const bool bLoading = !Battle || !Player || Battle->Phase == ESamsaraBattlePhase::Waiting;
	Cover->SetVisibility(bCoinToss || bLoading ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	Coin->SetVisibility(bCoinToss ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

	if (bLoading)
	{
		// 유닛은 양쪽 덱이 모두 모인 뒤에 생기므로, 유닛이 없거나 내 준비가 끝났으면 상대를 기다리는 것이다
		const bool bWaitingOpponent = Battle && Player && (Battle->Units.IsEmpty() || Player->IsBattleReady());
		CoverTitle->SetText(LOCTEXT("Loading", "로딩 중"));
		CoverText->SetColorAndOpacity(FSlateColor(FLinearColor(0.7f, 0.7f, 0.75f)));
		CoverText->SetText(bWaitingOpponent ? LOCTEXT("Waiting", "상대를 기다리는 중") : LOCTEXT("LoadingUnits", "전투를 불러오는 중"));
	}
	if (!bCoinToss)
	{
		return;
	}

	const float SpinTime = FMath::Max(0.1f, Battle->GetConfig().CoinSpinTime);
	const float Ratio = FMath::Clamp(static_cast<float>(Battle->GetServerWorldTimeSeconds() - Battle->CoinTossTime) / SpinTime, 0.f, 1.f);
	const bool bLanded = Ratio >= 1.f;
	const bool bAlone = GetWorld()->GetNetMode() == NM_Standalone;
	const int32 FirstTeam = Battle->CurrentTeam;
	const bool bWin = FirstTeam == (bAlone ? 0 : Player->Team);

	// 앞면은 내가 선공, 뒷면은 후공. 점점 느려지다가 결과 면이 위로 온 채 멈춘다
	constexpr float HalfTurns = 14.f;
	const float Angle = (FMath::InterpEaseOut(0.f, HalfTurns, Ratio, 2.f) + (bWin ? 0.f : 1.f)) * UE_PI;
	const float Facing = FMath::Cos(Angle);
	const bool bFront = Facing >= 0.f;
	const FLinearColor Face = bFront ? FLinearColor(1.f, 0.72f, 0.2f) : FLinearColor(0.62f, 0.66f, 0.72f);
	Coin->SetBrush(FSlateRoundedBoxBrush(Face, 110.f, Face * 0.45f, 10.f));
	CoinText->SetText(bAlone ? FText::AsNumber(bFront ? 1 : 2) : bFront ? LOCTEXT("First", "선공") : LOCTEXT("Second", "후공"));
	FWidgetTransform Transform;
	Transform.Scale = FVector2D(1.f, FMath::Max(0.04f, FMath::Abs(Facing)));
	Transform.Translation = FVector2D(0.f, -150.f * 4.f * Ratio * (1.f - Ratio));
	Coin->SetRenderTransform(Transform);

	CoverTitle->SetText(LOCTEXT("CoinToss", "선공 정하기"));
	CoverText->SetColorAndOpacity(FSlateColor(TextTeamColors[FirstTeam]));
	CoverText->SetText(!bLanded ? FText::GetEmpty()
		: bAlone ? FText::Format(LOCTEXT("TeamFirst", "{0} 선공"), TeamName(FirstTeam))
		: bWin ? LOCTEXT("MineFirst", "내가 먼저 시작합니다") : LOCTEXT("OpponentFirst", "상대가 먼저 시작합니다"));
}

void USamsaraBattleWidget::BuildUnitLabels(const ASamsaraBattleGameState& Battle)
{
	for (ASamsaraBattleUnit* Unit : Battle.GetUnits())
	{
		if (Unit->GetCharacter().Id.IsNone() || Labels.ContainsByPredicate([Unit](const FSamsaraUnitLabel& Other) { return Other.Unit == Unit; }))
		{
			continue;
		}
		FSamsaraUnitLabel& Label = Labels.AddDefaulted_GetRef();
		Label.Unit = Unit;
		Label.Box = WidgetTree->ConstructWidget<UVerticalBox>();

		Label.Popup = SamsaraUI::MakeText(WidgetTree, FText::GetEmpty(), 20, true, FLinearColor(1.f, 0.85f, 0.4f));
		AddShadow(Label.Popup);
		Label.Box->AddChildToVerticalBox(Label.Popup);

		UTextBlock* NameText = SamsaraUI::MakeText(WidgetTree,
			FText::Format(LOCTEXT("UnitName", "{0} {1}"), Unit->Number, Unit->GetCharacter().DisplayName), 13, true);
		// 밝은 바닥 위에서도 읽히도록 어두운 바탕을 깐다
		UBorder* NameBack = WidgetTree->ConstructWidget<UBorder>();
		NameBack->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.6f));
		NameBack->SetPadding(FMargin(6.f, 1.f));
		NameBack->SetContent(NameText);
		if (UVerticalBoxSlot* NameSlot = Label.Box->AddChildToVerticalBox(NameBack))
		{
			NameSlot->SetHorizontalAlignment(HAlign_Center);
		}

		USizeBox* BarBox = WidgetTree->ConstructWidget<USizeBox>();
		BarBox->SetWidthOverride(90.f);
		BarBox->SetHeightOverride(8.f);
		Label.HealthBar = WidgetTree->ConstructWidget<UProgressBar>();
		Label.HealthBar->SetFillColorAndOpacity(TextTeamColors[Unit->Team]);
		BarBox->AddChild(Label.HealthBar);
		if (UVerticalBoxSlot* BarSlot = Label.Box->AddChildToVerticalBox(BarBox))
		{
			BarSlot->SetHorizontalAlignment(HAlign_Center);
		}

		Label.HealthText = SamsaraUI::MakeText(WidgetTree, FText::GetEmpty(), 10, true);
		AddShadow(Label.HealthText);
		Label.Box->AddChildToVerticalBox(Label.HealthText);

		if (UCanvasPanelSlot* LabelSlot = Root->AddChildToCanvas(Label.Box))
		{
			LabelSlot->SetAlignment(FVector2D(0.5f, 1.f));
			LabelSlot->SetAutoSize(true);
			LabelSlot->SetZOrder(-1);
		}
	}
}

void USamsaraBattleWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!bLayoutReady)
	{
		return;
	}
	const ASamsaraBattleGameState* Battle = GetWorld() ? GetWorld()->GetGameState<ASamsaraBattleGameState>() : nullptr;
	const ASamsaraBattlePlayerController* Player = GetOwningPlayer<ASamsaraBattlePlayerController>();
	UpdateCover(Battle, Player);
	if (!Battle || !Player)
	{
		return;
	}
	BuildUnitLabels(*Battle);
	UpdateUnitButtons(*Battle, *Player);
	UpdateActionButtons(*Battle, *Player);
	const int32 MyTeam = GetWorld()->GetNetMode() == NM_Standalone ? Battle->CurrentTeam : Player->Team;
	if (MyTeam != INDEX_NONE)
	{
		UpdateSynergy(MySynergy, *Battle, MyTeam);
		UpdateSynergy(EnemySynergy, *Battle, 1 - MyTeam);
	}

	const ESamsaraBattlePhase Phase = Battle->Phase;
	const bool bFinished = Phase == ESamsaraBattlePhase::Finished;
	const int32 Team = Battle->CurrentTeam;
	// 혼자 양쪽을 조작할 때는 내 턴과 상대 턴의 구분이 없다
	const bool bAlone = GetWorld()->GetNetMode() == NM_Standalone;
	const FText TurnName = bAlone ? TeamName(Team)
		: Team == Player->Team ? LOCTEXT("Mine", "내") : LOCTEXT("Opponent", "상대");
	TurnText->SetColorAndOpacity(FSlateColor(TextTeamColors[Team]));
	TurnText->SetText(
		bFinished ? FText::GetEmpty()
		: Phase == ESamsaraBattlePhase::Input ? FText::Format(LOCTEXT("TurnInput", "{0} 턴   {1}초"), TurnName, FMath::CeilToInt(Battle->GetTimeLeft()))
		: FText::Format(LOCTEXT("TurnExecute", "{0} 턴"), TurnName));
	NoticeText->SetText(Player->GetNotice());

	UpdateUnitInfo(Battle->Phase == ESamsaraBattlePhase::Input && Player->CanCommand() ? Player->GetSelectedUnit() : nullptr);

	ResultText->SetText(
		!bFinished ? FText::GetEmpty()
		: Battle->Winner == INDEX_NONE ? LOCTEXT("Disconnected", "상대의 연결이 끊겼습니다")
		: bAlone ? FText::Format(LOCTEXT("Result", "{0} 승리"), TeamName(Battle->Winner))
		: Battle->Winner == Player->Team ? LOCTEXT("Win", "승리") : LOCTEXT("Lose", "패배"));
	LobbyButton->SetVisibility(bFinished ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);

	for (FSamsaraUnitLabel& Label : Labels)
	{
		const FText Popup = Label.Unit ? Label.Unit->GetPopup() : FText::GetEmpty();
		FVector2D Position = FVector2D::ZeroVector;
		const bool bShow = Label.Unit && Label.Unit->IsSeen() && (Label.Unit->IsAlive() || !Popup.IsEmpty())
			&& UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(GetOwningPlayer(),
				Label.Unit->GetFootLocation() + FVector(0, 0, 215), Position, false);
		Label.Box->SetVisibility(bShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (bShow)
		{
			Label.Popup->SetText(Popup);
			Label.HealthBar->SetPercent(static_cast<float>(Label.Unit->Health) / Label.Unit->MaxHealth);
			Label.HealthText->SetText(FText::Format(LOCTEXT("Health", "{0}/{1}"), Label.Unit->Health, Label.Unit->MaxHealth));
			if (UCanvasPanelSlot* LabelSlot = Cast<UCanvasPanelSlot>(Label.Box->Slot))
			{
				LabelSlot->SetPosition(Position);
			}
		}
	}
}

void USamsaraBattleWidget::HandleLobbyClicked()
{
	if (ASamsaraBattlePlayerController* Player = GetOwningPlayer<ASamsaraBattlePlayerController>())
	{
		Player->ReturnToLobby();
	}
}

#undef LOCTEXT_NAMESPACE
