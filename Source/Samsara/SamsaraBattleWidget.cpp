#include "SamsaraBattleWidget.h"
#include "SamsaraBattleGameState.h"
#include "SamsaraBattlePlayerController.h"
#include "SamsaraBattleUnit.h"
#include "SamsaraUIStyle.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "SamsaraBattleUI"

namespace
{
	const FLinearColor TextTeamColors[] = { FLinearColor(0.35f, 0.65f, 1.f), FLinearColor(1.f, 0.4f, 0.35f) };

	FText TeamName(int32 Team)
	{
		return Team == 0 ? LOCTEXT("Team1", "플레이어 1") : LOCTEXT("Team2", "플레이어 2");
	}

	void AddShadow(UTextBlock* Text)
	{
		Text->SetShadowOffset(FVector2D(1.f, 1.f));
		Text->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.9f));
	}
}

TSharedRef<SWidget> USamsaraBattleWidget::RebuildWidget()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}
	if (!WidgetTree->RootWidget)
	{
		BuildLayout();
	}
	return Super::RebuildWidget();
}

UTextBlock* USamsaraBattleWidget::AddText(const FVector2D& Anchor, int32 Size, const FLinearColor& Color)
{
	UTextBlock* Text = SamsaraUI::MakeText(WidgetTree, FText::GetEmpty(), Size, true, Color);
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
	// 클릭은 맵으로 가야 하므로 버튼 말고는 마우스를 받지 않는다
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	Root = WidgetTree->ConstructWidget<UCanvasPanel>();
	Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	WidgetTree->RootWidget = Root;

	TurnText = AddText(FVector2D(0.5f, 0.03f), 28, FLinearColor::White);
	NoticeText = AddText(FVector2D(0.5f, 0.12f), 22, FLinearColor(1.f, 0.85f, 0.4f));
	UnitText = AddText(FVector2D(0.5f, 0.91f), 20, FLinearColor::White);
	GuideText = AddText(FVector2D(0.5f, 0.97f), 16, FLinearColor(0.85f, 0.85f, 0.85f));
	ResultText = AddText(FVector2D(0.5f, 0.42f), 56, FLinearColor(1.f, 0.85f, 0.4f));

	LobbyButton = SamsaraUI::MakeButton(WidgetTree, LOCTEXT("ToLobby", "로비로"), 24);
	LobbyButton->OnClicked.AddDynamic(this, &USamsaraBattleWidget::HandleLobbyClicked);
	LobbyButton->SetVisibility(ESlateVisibility::Collapsed);
	if (UCanvasPanelSlot* ButtonSlot = Root->AddChildToCanvas(LobbyButton))
	{
		ButtonSlot->SetAnchors(FAnchors(0.5f, 0.56f));
		ButtonSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		ButtonSlot->SetAutoSize(true);
	}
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

	const ASamsaraBattleGameState* Battle = GetWorld() ? GetWorld()->GetGameState<ASamsaraBattleGameState>() : nullptr;
	const ASamsaraBattlePlayerController* Player = GetOwningPlayer<ASamsaraBattlePlayerController>();
	if (!Battle || !Player)
	{
		return;
	}
	BuildUnitLabels(*Battle);

	const ESamsaraBattlePhase Phase = Battle->Phase;
	const bool bFinished = Phase == ESamsaraBattlePhase::Finished;
	const int32 Team = Battle->CurrentTeam;
	// 혼자 양쪽을 조작할 때는 내 턴과 상대 턴의 구분이 없다
	const bool bAlone = GetWorld()->GetNetMode() == NM_Standalone;
	const FText TurnName = bAlone ? TeamName(Team)
		: Team == Player->Team ? LOCTEXT("Mine", "내") : LOCTEXT("Opponent", "상대");
	TurnText->SetColorAndOpacity(Phase == ESamsaraBattlePhase::Waiting ? FSlateColor(FLinearColor::White) : FSlateColor(TextTeamColors[Team]));
	TurnText->SetText(
		bFinished ? FText::GetEmpty()
		: Phase == ESamsaraBattlePhase::Waiting ? LOCTEXT("Waiting", "상대를 기다리는 중")
		: Phase == ESamsaraBattlePhase::Input ? FText::Format(LOCTEXT("TurnInput", "{0} 턴   {1}초"), TurnName, FMath::CeilToInt(Battle->GetTimeLeft()))
		: FText::Format(LOCTEXT("TurnExecute", "{0} 턴"), TurnName));
	NoticeText->SetText(Player->GetNotice());

	// 다음에 할 일을 안내한다
	FText Guide;
	FText UnitInfo;
	if (Player->CanCommand())
	{
		const ASamsaraBattleUnit* Unit = Player->GetSelectedUnit();
		if (Unit)
		{
			UnitInfo = FText::Format(LOCTEXT("UnitInfo", "{0} {1}   체력 {2}/{3}   공격력 {4}   방어력 {5}   속도 {6}"),
				Unit->Number, Unit->GetCharacter().DisplayName, Unit->Health, Unit->MaxHealth, Unit->Attack, Unit->Defense, Unit->Speed);
		}

		if (!Unit)
		{
			Guide = LOCTEXT("GuideSelect", "숫자키 1~6: 명령할 유닛 선택");
		}
		else if (Player->GetTargeting() == ESamsaraTargeting::Move)
		{
			Guide = LOCTEXT("GuideMove", "좌클릭: 이동 지점 설정");
		}
		else if (Player->GetTargeting() == ESamsaraTargeting::Skill)
		{
			Guide = LOCTEXT("GuideSkill", "좌클릭: 스킬 지점 설정");
		}
		else if (Player->HasMovePoint() || Player->HasSkillPoint())
		{
			Guide = LOCTEXT("GuideExecute", "Q: 이동   F: 기본공격   스페이스바: 실행");
		}
		else
		{
			Guide = LOCTEXT("GuideOrder", "Q: 이동   F: 기본공격");
		}
	}
	UnitText->SetText(UnitInfo);
	GuideText->SetText(Guide);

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
