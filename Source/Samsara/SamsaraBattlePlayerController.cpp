#include "SamsaraBattlePlayerController.h"
#include "SamsaraBattleGameMode.h"
#include "SamsaraBattleGameState.h"
#include "SamsaraBattleUnit.h"
#include "SamsaraBattleWidget.h"
#include "SamsaraGameInstance.h"
#include "SamsaraVision.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Components/LineBatchComponent.h"
#include "Components/PostProcessComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"

#define LOCTEXT_NAMESPACE "SamsaraBattle"

namespace
{
	const FLinearColor RingTeamColors[] = { FLinearColor(0.1f, 0.4f, 1.f), FLinearColor(1.f, 0.15f, 0.1f) };
	const FLinearColor OkColor(0.1f, 1.f, 0.3f);
	const FLinearColor BadColor(1.f, 0.1f, 0.1f);
	const FLinearColor SkillColor(1.f, 0.7f, 0.1f);
	const FColor MoveAreaColor(30, 200, 90, 52);
}

ASamsaraBattlePlayerController::ASamsaraBattlePlayerController()
{
	// 카메라는 UpdateView 가 정한다
	bAutoManageActiveCameraTarget = false;
}

void ASamsaraBattlePlayerController::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASamsaraBattlePlayerController, Team);
}

ASamsaraBattleGameState* ASamsaraBattlePlayerController::GetBattle() const
{
	return GetWorld()->GetGameState<ASamsaraBattleGameState>();
}

void ASamsaraBattlePlayerController::SetupLocal()
{
	bShowMouseCursor = true;
	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);

	// 지면 표시용 선. 컨트롤러 자신은 숨겨진 액터라 별도 액터에 붙인다
	AActor* LineActor = GetWorld()->SpawnActor<AActor>();
	Lines = NewObject<ULineBatchComponent>(LineActor);
	LineActor->SetRootComponent(Lines);
	Lines->RegisterComponent();

	MoveArea = NewObject<ULineBatchComponent>(LineActor);
	MoveArea->SetupAttachment(Lines);
	MoveArea->RegisterComponent();

	Fog = NewObject<UPostProcessComponent>(LineActor);
	Fog->bUnbound = true;
	Fog->SetupAttachment(Lines);
	Fog->RegisterComponent();

	TopDownCamera = GetWorld()->SpawnActor<ACameraActor>(TopDownLocation, TopDownRotation);
	TopDownCamera->GetCameraComponent()->SetConstraintAspectRatio(false);
	TopDownCamera->GetCameraComponent()->SetFieldOfView(TopDownFOV);
	SetViewTarget(TopDownCamera);

	BattleWidget = CreateWidget<USamsaraBattleWidget>(this, USamsaraUserWidget::LoadWidgetClass<USamsaraBattleWidget>(SamsaraWidgetPaths::Battle));
	BattleWidget->AddToViewport();

	const USamsaraGameInstance* GI = GetGameInstance<USamsaraGameInstance>();
	const FSamsaraDeck* Deck = GI ? GI->GetSelectedDeck() : nullptr;
	ServerSubmitDeck(Deck ? Deck->Slots : TArray<FSamsaraDeckSlot>());
}

void ASamsaraBattlePlayerController::PlayerTick(float DeltaSeconds)
{
	Super::PlayerTick(DeltaSeconds);

	if (!TopDownCamera)
	{
		SetupLocal();
	}
	const ASamsaraBattleGameState* Battle = GetBattle();
	if (!Battle)
	{
		return; // 아직 복제되지 않았다
	}
	if (OrderTurn != Battle->TurnNumber)
	{
		OrderTurn = Battle->TurnNumber;
		SelectedUnit = nullptr;
		ClearOrder();
		bAutoSelectPending = true;
	}
	if (bAutoSelectPending && CanCommand())
	{
		// 내 턴이 시작되면 살아 있는 유닛 중 번호가 가장 낮은 유닛을 고른다
		bAutoSelectPending = false;
		ASamsaraBattleUnit* First = nullptr;
		for (ASamsaraBattleUnit* Unit : Battle->GetUnits())
		{
			if (Unit && Unit->Team == Battle->CurrentTeam && Unit->IsAlive() && (!First || Unit->Number < First->Number))
			{
				First = Unit;
			}
		}
		SelectedUnit = First;
	}
	UpdateLoading(*Battle, DeltaSeconds);
	UpdateVision(*Battle);
	UpdateView(*Battle);
	DrawIndicators(*Battle);
}

void ASamsaraBattlePlayerController::UpdateLoading(const ASamsaraBattleGameState& Battle, float DeltaSeconds)
{
	if (bBattleReady || Team == INDEX_NONE || !Battle.AreUnitsLoaded())
	{
		return;
	}
	// 모델을 불러온 직후에는 화면이 끊기므로 로딩 화면 뒤에서 잠시 기다린다. 느린 컴퓨터도 있으니 5초까지만 기다린다
	LoadedTime += DeltaSeconds;
	SmoothTime = DeltaSeconds < 0.1f ? SmoothTime + DeltaSeconds : 0.f;
	if (SmoothTime >= 0.5f || LoadedTime >= 5.f)
	{
		bBattleReady = true;
		ServerBattleReady();
	}
}

void ASamsaraBattlePlayerController::UpdateVision(const ASamsaraBattleGameState& Battle)
{
	// 혼자 양쪽을 조작할 때는 지금 턴인 팀의 시야로 본다. 전투가 끝나면 모두 보여 준다 (임시)
	const int32 ViewTeam = Battle.Phase == ESamsaraBattlePhase::Finished ? INDEX_NONE : GetNetMode() == NM_Standalone ? Battle.CurrentTeam : Team;
	USamsaraVisionSubsystem* Vision = GetWorld()->GetSubsystem<USamsaraVisionSubsystem>();
	Vision->UpdateView(ViewTeam);

	if (Fog->Settings.WeightedBlendables.Array.IsEmpty())
	{
		if (UMaterialInterface* Material = FogMaterial.LoadSynchronous())
		{
			UMaterialInstanceDynamic* Instance = UMaterialInstanceDynamic::Create(Material, this);
			Instance->SetTextureParameterValue(TEXT("Mask"), Vision->GetMask());
			Instance->SetScalarParameterValue(TEXT("MaskWorldSize"), USamsaraVisionSubsystem::MaskWorldSize);
			Fog->Settings.AddBlendable(Instance, 1.f);
		}
	}
}

void ASamsaraBattlePlayerController::UpdateView(const ASamsaraBattleGameState& Battle)
{
	// 카메라는 우리 팀 유닛이 행동할 때만 따라간다. 상대 유닛의 행동은 지금 보던 화면 그대로 본다
	// (상대 턴이면 탑다운, 우리 유닛이 공격하던 중에 반격을 받으면 우리 유닛)
	const int32 ViewTeam = GetNetMode() == NM_Standalone ? Battle.CurrentTeam : Team;
	AActor* Desired = GetViewTarget();
	if (!Battle.ViewedUnit)
	{
		Desired = TopDownCamera;
	}
	else if (Battle.ViewedUnit->Team == ViewTeam)
	{
		Desired = Battle.ViewedUnit;
	}
	if (GetViewTarget() != Desired)
	{
		SetViewTarget(Desired); // 보간 없이 바로 전환한다
	}
}

// --- 서버로 보내기 ---

void ASamsaraBattlePlayerController::ServerSubmitDeck_Implementation(const TArray<FSamsaraDeckSlot>& DeckSlots)
{
	if (ASamsaraBattleGameMode* GameMode = GetWorld()->GetAuthGameMode<ASamsaraBattleGameMode>())
	{
		GameMode->SubmitDeck(*this, DeckSlots);
	}
}

void ASamsaraBattlePlayerController::ServerBattleReady_Implementation()
{
	if (ASamsaraBattleGameMode* GameMode = GetWorld()->GetAuthGameMode<ASamsaraBattleGameMode>())
	{
		GameMode->SetPlayerReady(*this);
	}
}

void ASamsaraBattlePlayerController::ServerExecuteTurn_Implementation(const FSamsaraTurnOrder& Order)
{
	if (ASamsaraBattleGameMode* GameMode = GetWorld()->GetAuthGameMode<ASamsaraBattleGameMode>())
	{
		GameMode->SubmitOrder(*this, Order);
	}
}

void ASamsaraBattlePlayerController::ClientShowNotice_Implementation(const FText& Text)
{
	ShowNotice(Text);
}

void ASamsaraBattlePlayerController::ClientReturnToLobby_Implementation()
{
	ReturnToLobby();
}

// --- 입력 ---

void ASamsaraBattlePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	auto Bind = [this](const FKey& Key, TFunction<void()> Action)
	{
		FInputKeyBinding Binding(FInputChord(Key), IE_Pressed);
		Binding.KeyDelegate.GetDelegateForManualSet().BindWeakLambda(this, [Action]() { Action(); });
		InputComponent->KeyBindings.Add(MoveTemp(Binding));
	};

	const FKey Numbers[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Numbers); ++Index)
	{
		Bind(Numbers[Index], [this, Index]() { SelectUnit(Index + 1); });
	}
	Bind(EKeys::Q, [this]() { BeginMoveTargeting(); });
	Bind(EKeys::F, [this]() { BeginSkillTargeting(ESamsaraSkillSlot::Basic); });
	Bind(EKeys::E, [this]() { BeginSkillTargeting(ESamsaraSkillSlot::SkillE); });
	Bind(EKeys::R, [this]() { BeginSkillTargeting(ESamsaraSkillSlot::SkillR); });
	Bind(EKeys::T, [this]() { BeginSkillTargeting(ESamsaraSkillSlot::Ultimate); });
	Bind(EKeys::SpaceBar, [this]() { ExecuteTurn(); });
	Bind(EKeys::LeftMouseButton, [this]() { HandleClick(); });
	Bind(EKeys::RightMouseButton, [this]() { CancelLast(); });
}

bool ASamsaraBattlePlayerController::GetPointUnderCursor(FVector& OutPoint) const
{
	FVector Origin;
	FVector Direction;
	const ASamsaraBattleGameState* Battle = GetBattle();
	if (!Battle || !DeprojectMousePositionToWorld(Origin, Direction))
	{
		return false;
	}
	// 안 보이는 적이 마우스에 걸리면 위치가 드러나므로 무시한다
	FCollisionQueryParams Params;
	for (const ASamsaraBattleUnit* Unit : Battle->GetUnits())
	{
		if (!Unit->IsSeen())
		{
			Params.AddIgnoredActor(Unit);
		}
	}
	FHitResult Hit;
	if (!GetWorld()->LineTraceSingleByChannel(Hit, Origin, Origin + Direction * 100000.0, ECC_Visibility, Params))
	{
		return false;
	}
	const ASamsaraBattleUnit* HitUnit = Cast<ASamsaraBattleUnit>(Hit.GetActor());
	OutPoint = HitUnit ? HitUnit->GetFootLocation() : FVector(Hit.ImpactPoint);
	return true;
}

void ASamsaraBattlePlayerController::HandleClick()
{
	FVector Point;
	if (Targeting != ESamsaraTargeting::None && GetPointUnderCursor(Point))
	{
		ConfirmPoint(Point);
	}
}

// --- 턴 조작 ---

bool ASamsaraBattlePlayerController::CanCommand() const
{
	const ASamsaraBattleGameState* Battle = GetBattle();
	return Battle && Battle->Phase == ESamsaraBattlePhase::Input
		&& (Team == Battle->CurrentTeam || GetNetMode() == NM_Standalone);
}

void ASamsaraBattlePlayerController::ClearOrder()
{
	Targeting = ESamsaraTargeting::None;
	bHasMovePoint = false;
	bHasSkillPoint = false;
	MovePath.Reset();
}

FVector ASamsaraBattlePlayerController::GetSkillOrigin() const
{
	return bHasMovePoint ? MovePath.Last() : SelectedUnit->GetFootLocation();
}

void ASamsaraBattlePlayerController::SelectUnit(int32 Number)
{
	if (!CanCommand())
	{
		return;
	}
	const ASamsaraBattleGameState* Battle = GetBattle();
	ASamsaraBattleUnit* Unit = Battle->FindUnit(Battle->CurrentTeam, Number);
	if (!Unit)
	{
		return;
	}
	if (!Unit->IsAlive())
	{
		ShowNotice(LOCTEXT("DeadUnit", "쓰러진 유닛입니다."));
	}
	else if (SelectedUnit != Unit)
	{
		SelectedUnit = Unit;
		ClearOrder();
	}
}

void ASamsaraBattlePlayerController::BeginMoveTargeting()
{
	if (!CanCommand())
	{
		return;
	}
	if (!SelectedUnit)
	{
		ShowNotice(LOCTEXT("SelectFirst", "숫자키로 유닛을 먼저 고르세요."));
		return;
	}
	// 이동 지점이 바뀌면 사거리 기준도 바뀌므로 스킬 지점도 다시 정한다
	ClearOrder();
	Targeting = ESamsaraTargeting::Move;
	ShowMoveArea();
}

void ASamsaraBattlePlayerController::BeginSkillTargeting(ESamsaraSkillSlot SkillSlot)
{
	if (!CanCommand())
	{
		return;
	}
	if (!SelectedUnit)
	{
		ShowNotice(LOCTEXT("SelectFirst", "숫자키로 유닛을 먼저 고르세요."));
		return;
	}
	if (SkillSlot != ESamsaraSkillSlot::Basic)
	{
		// 일반스킬과 궁극기의 내용은 기획 미정
		ShowNotice(LOCTEXT("SkillUndecided", "아직 정해지지 않은 스킬입니다."));
		return;
	}
	bHasSkillPoint = false;
	Targeting = ESamsaraTargeting::Skill;
}

bool ASamsaraBattlePlayerController::ConfirmPoint(FVector Point)
{
	if (!CanCommand() || !SelectedUnit)
	{
		return false;
	}

	if (Targeting == ESamsaraTargeting::Move)
	{
		TArray<FVector> Path;
		bool bInRange = false;
		if (!GetBattle()->FindMovePath(*SelectedUnit, Point, Path, bInRange))
		{
			ShowNotice(LOCTEXT("CannotReach", "갈 수 없는 지점입니다."));
			return false;
		}
		if (!bInRange)
		{
			ShowNotice(LOCTEXT("MoveTooFar", "이동 한도를 넘는 지점입니다."));
			return false;
		}
		MovePath = MoveTemp(Path);
		bHasMovePoint = true;
		Targeting = ESamsaraTargeting::None;
		return true;
	}

	if (Targeting == ESamsaraTargeting::Skill)
	{
		if (FVector::Dist2D(GetSkillOrigin(), Point) > GetBattle()->GetBasicRange(*SelectedUnit))
		{
			ShowNotice(LOCTEXT("SkillTooFar", "스킬 사거리 밖입니다."));
			return false;
		}
		SkillPoint = Point;
		bHasSkillPoint = true;
		Targeting = ESamsaraTargeting::None;
		return true;
	}
	return false;
}

bool ASamsaraBattlePlayerController::CancelLast()
{
	UE_LOG(LogTemp, Log, TEXT("Battle: 우클릭 취소 (명령 가능 %d, 유닛 %d, 스킬 지점 %d, 이동 지점 %d)"),
		CanCommand(), SelectedUnit != nullptr, bHasSkillPoint, bHasMovePoint);
	if (!CanCommand() || !SelectedUnit)
	{
		return false;
	}
	if (bHasSkillPoint)
	{
		// 스킬 지점(대상)만 지우고 같은 스킬의 지점을 다시 고르게 한다
		bHasSkillPoint = false;
		Targeting = ESamsaraTargeting::Skill;
		ShowNotice(LOCTEXT("CancelSkillPoint", "스킬 대상을 취소했습니다. 다시 좌클릭으로 고르세요."));
	}
	else if (Targeting == ESamsaraTargeting::Skill)
	{
		Targeting = ESamsaraTargeting::None;
		ShowNotice(LOCTEXT("CancelSkill", "스킬을 취소했습니다."));
	}
	else if (bHasMovePoint)
	{
		// 이동 지점만 지우고 이동 지점을 다시 고르게 한다
		bHasMovePoint = false;
		MovePath.Reset();
		Targeting = ESamsaraTargeting::Move;
		ShowMoveArea();
		ShowNotice(LOCTEXT("CancelMovePoint", "이동 지점을 취소했습니다. 다시 좌클릭으로 고르세요."));
	}
	else if (Targeting == ESamsaraTargeting::Move)
	{
		Targeting = ESamsaraTargeting::None;
		ShowNotice(LOCTEXT("CancelMove", "이동을 취소했습니다."));
	}
	else
	{
		return false;
	}
	return true;
}

void ASamsaraBattlePlayerController::ExecuteTurn()
{
	if (!CanCommand())
	{
		return;
	}
	if (!SelectedUnit || (!bHasMovePoint && !bHasSkillPoint))
	{
		ShowNotice(LOCTEXT("NothingToDo", "이동 지점이나 스킬 지점을 먼저 정하세요."));
		return;
	}

	FSamsaraTurnOrder Order;
	Order.TurnNumber = OrderTurn;
	Order.UnitNumber = SelectedUnit->Number;
	Order.bHasMovePoint = bHasMovePoint;
	Order.MovePoint = bHasMovePoint ? MovePath.Last() : FVector::ZeroVector;
	Order.bHasSkillPoint = bHasSkillPoint;
	Order.SkillPoint = SkillPoint;
	Targeting = ESamsaraTargeting::None;
	ServerExecuteTurn(Order);
}

// --- 표시 ---

void ASamsaraBattlePlayerController::DrawRing(const FVector& Center, float RingRadius, const FLinearColor& Color, float Thickness)
{
	constexpr int32 Segments = 48;
	const FVector Base = Center + FVector(0, 0, 5);
	FVector Previous = Base + FVector(RingRadius, 0, 0);
	for (int32 Index = 1; Index <= Segments; ++Index)
	{
		const float Angle = UE_TWO_PI * Index / Segments;
		const FVector Next = Base + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * RingRadius;
		Lines->DrawLine(Previous, Next, Color, SDPG_World, Thickness, 0.f);
		Previous = Next;
	}
}

void ASamsaraBattlePlayerController::ShowMoveArea()
{
	TArray<FVector> Triangles;
	TArray<FVector> Edges;
	GetBattle()->BuildMoveArea(SelectedUnit, Triangles, Edges);

	MoveArea->Flush();
	const FVector Lift(0.0, 0.0, 4.0); // 바닥과 겹쳐 깜빡이지 않게 조금 띄운다
	TArray<int32> Indices;
	Indices.Reserve(Triangles.Num() * 2);
	for (int32 Index = 0; Index + 2 < Triangles.Num(); Index += 3)
	{
		// 어느 쪽에서 봐도 보이도록 양면으로 그린다
		Indices.Append({ Index, Index + 1, Index + 2, Index, Index + 2, Index + 1 });
	}
	for (FVector& Vertex : Triangles)
	{
		Vertex += Lift;
	}
	if (!Triangles.IsEmpty())
	{
		MoveArea->DrawMesh(Triangles, Indices, MoveAreaColor, SDPG_World, 0.f);
	}
	for (int32 Index = 0; Index + 1 < Edges.Num(); Index += 2)
	{
		MoveArea->DrawLine(Edges[Index] + Lift, Edges[Index + 1] + Lift, OkColor, SDPG_World, 6.f, 0.f);
	}
}

void ASamsaraBattlePlayerController::DrawIndicators(const ASamsaraBattleGameState& Battle)
{
	if (!Lines)
	{
		return;
	}
	Lines->Flush();
	MoveArea->SetVisibility(Targeting == ESamsaraTargeting::Move && Battle.Phase == ESamsaraBattlePhase::Input);
	if (Battle.Phase != ESamsaraBattlePhase::Input)
	{
		return;
	}

	for (const ASamsaraBattleUnit* Unit : Battle.GetUnits())
	{
		if (Unit->IsAlive() && Unit->IsSeen())
		{
			const bool bSelected = Unit == SelectedUnit;
			DrawRing(Unit->GetFootLocation(), bSelected ? 80.f : 55.f, RingTeamColors[Unit->Team], bSelected ? 12.f : 5.f);
		}
	}
	if (!SelectedUnit)
	{
		return;
	}

	auto DrawPath = [this](const TArray<FVector>& Path, const FLinearColor& Color)
	{
		for (int32 Index = 1; Index < Path.Num(); ++Index)
		{
			Lines->DrawLine(Path[Index - 1] + FVector(0, 0, 8), Path[Index] + FVector(0, 0, 8), Color, SDPG_World, 8.f, 0.f);
		}
		DrawRing(Path.Last(), 45.f, Color, 8.f);
	};

	FVector Cursor;
	const bool bHasCursor = GetPointUnderCursor(Cursor);

	if (bHasMovePoint)
	{
		DrawPath(MovePath, OkColor);
	}
	else if (Targeting == ESamsaraTargeting::Move && bHasCursor)
	{
		// 마우스 위치까지의 최단 경로 미리보기: 갈 수 있으면 초록, 아니면 빨강
		TArray<FVector> Path;
		bool bInRange = false;
		if (Battle.FindMovePath(*SelectedUnit, Cursor, Path, bInRange))
		{
			DrawPath(Path, bInRange ? OkColor : BadColor);
		}
		else
		{
			DrawRing(Cursor, 45.f, BadColor, 8.f);
		}
	}

	if (Targeting == ESamsaraTargeting::Skill || bHasSkillPoint)
	{
		const float Range = Battle.GetBasicRange(*SelectedUnit);
		const float PointRadius = Battle.GetConfig().BasicAttackPointRadius * 100.f;
		DrawRing(GetSkillOrigin(), Range, SkillColor);
		if (bHasSkillPoint)
		{
			DrawRing(SkillPoint, PointRadius, SkillColor, 8.f);
		}
		else if (bHasCursor)
		{
			DrawRing(Cursor, PointRadius, FVector::Dist2D(GetSkillOrigin(), Cursor) <= Range ? OkColor : BadColor, 8.f);
		}
	}
}

void ASamsaraBattlePlayerController::ShowNotice(const FText& Text)
{
	Notice = Text;
	NoticeUntil = GetWorld()->GetTimeSeconds() + 2.f;
}

FText ASamsaraBattlePlayerController::GetNotice() const
{
	return GetWorld()->GetTimeSeconds() < NoticeUntil ? Notice : FText::GetEmpty();
}

void ASamsaraBattlePlayerController::ReturnToLobby()
{
	if (USamsaraGameInstance* GI = GetGameInstance<USamsaraGameInstance>())
	{
		GI->OpenLobby();
	}
}

#undef LOCTEXT_NAMESPACE
