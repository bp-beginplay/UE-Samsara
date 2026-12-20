#include "SamsaraBattleGameMode.h"
#include "SamsaraBattlePlayerController.h"
#include "SamsaraBattleUnit.h"
#include "SamsaraBattleWidget.h"
#include "SamsaraGameInstance.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/LineBatchComponent.h"
#include "Engine/World.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"

#define LOCTEXT_NAMESPACE "SamsaraBattle"

namespace
{
	const FLinearColor RingTeamColors[] = { FLinearColor(0.1f, 0.4f, 1.f), FLinearColor(1.f, 0.15f, 0.1f) };
	const FLinearColor OkColor(0.1f, 1.f, 0.3f);
	const FLinearColor BadColor(1.f, 0.1f, 0.1f);
	const FLinearColor SkillColor(1.f, 0.7f, 0.1f);
	constexpr float CameraBlendTime = 0.4f;
}

ASamsaraBattleGameMode::ASamsaraBattleGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = nullptr;
	PlayerControllerClass = ASamsaraBattlePlayerController::StaticClass();
}

void ASamsaraBattleGameMode::BeginPlay()
{
	Super::BeginPlay();

	Config = ConfigAsset.LoadSynchronous();
	if (!Config)
	{
		Config = GetDefault<USamsaraBattleConfig>();
	}

	// 지면 표시용 선. GameMode 자신은 숨겨진 액터라 별도 액터에 붙인다
	AActor* LineActor = GetWorld()->SpawnActor<AActor>();
	Lines = NewObject<ULineBatchComponent>(LineActor);
	LineActor->SetRootComponent(Lines);
	Lines->RegisterComponent();

	TopDownCamera = GetWorld()->SpawnActor<ACameraActor>(TopDownLocation, TopDownRotation);
	TopDownCamera->GetCameraComponent()->SetConstraintAspectRatio(false);
	TopDownCamera->GetCameraComponent()->SetFieldOfView(TopDownFOV);

	SpawnTeams();

	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		PC->SetViewTarget(TopDownCamera);
		BattleWidget = CreateWidget<USamsaraBattleWidget>(PC, USamsaraBattleWidget::StaticClass());
		BattleWidget->AddToViewport();
	}

	if (Units.IsEmpty())
	{
		ReturnToLobby(); // 덱이 비어 있으면 전투를 시작할 수 없다
		return;
	}
	StartTurn(FMath::RandRange(0, 1)); // 선공은 무작위 (임시)
}

void ASamsaraBattleGameMode::SpawnTeams()
{
	const USamsaraGameInstance* GI = GetGameInstance<USamsaraGameInstance>();
	const USamsaraDeckConfig* DeckConfig = GI ? GI->GetDeckConfig() : nullptr;
	const FSamsaraDeck* Deck = GI ? GI->GetSelectedDeck() : nullptr;
	if (!DeckConfig || !Deck)
	{
		return;
	}

	TArray<const FSamsaraDeckSlot*> Members;
	for (const FSamsaraDeckSlot& DeckSlot : Deck->Slots)
	{
		if (DeckConfig->FindCharacter(DeckSlot.CharacterId))
		{
			Members.Add(&DeckSlot);
		}
	}

	for (int32 Team = 0; Team < 2; ++Team)
	{
		const float Side = Team == 0 ? -1.f : 1.f;
		for (int32 Index = 0; Index < Members.Num(); ++Index)
		{
			FVector Location(Side * StartLineDistance, (Index - 0.5f * (Members.Num() - 1)) * StartSpacing, 0.f);
			FHitResult Hit;
			if (GetWorld()->LineTraceSingleByObjectType(Hit, Location + FVector(0, 0, 1000), Location - FVector(0, 0, 1000),
				FCollisionObjectQueryParams(ECC_WorldStatic)))
			{
				Location.Z = Hit.ImpactPoint.Z;
			}

			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			if (ASamsaraBattleUnit* Unit = GetWorld()->SpawnActor<ASamsaraBattleUnit>(Location, FRotator(0.f, Team == 0 ? 0.f : 180.f, 0.f), Params))
			{
				Unit->Setup(*DeckConfig->FindCharacter(Members[Index]->CharacterId), DeckConfig->FindWeapon(Members[Index]->WeaponId), Team, Index + 1);
				Units.Add(Unit);
			}
		}
	}
}

void ASamsaraBattleGameMode::StartTurn(int32 Team)
{
	CurrentTeam = Team;
	Phase = ESamsaraBattlePhase::Input;
	TimeLeft = Config->TurnTimeLimit;
	SelectedUnit = nullptr;
	ClearOrder();
	ViewUnit(nullptr);
}

void ASamsaraBattleGameMode::EndTurn()
{
	CheckVictory();
	if (Phase != ESamsaraBattlePhase::Finished)
	{
		StartTurn(1 - CurrentTeam);
	}
}

void ASamsaraBattleGameMode::CheckVictory()
{
	// 기획서: 적을 모두 쓰러뜨리면 승리
	for (int32 Team = 0; Team < 2; ++Team)
	{
		const bool bAnyAlive = Units.ContainsByPredicate([Team](const ASamsaraBattleUnit* Unit) { return Unit->Team == Team && Unit->IsAlive(); });
		if (!bAnyAlive)
		{
			Winner = 1 - Team;
			Phase = ESamsaraBattlePhase::Finished;
			SelectedUnit = nullptr;
			ClearOrder();
			ViewUnit(nullptr);
			return;
		}
	}
}

void ASamsaraBattleGameMode::ClearOrder()
{
	Targeting = ESamsaraTargeting::None;
	bHasMovePoint = false;
	bHasSkillPoint = false;
	MovePath.Reset();
}

void ASamsaraBattleGameMode::ViewUnit(ASamsaraBattleUnit* Unit)
{
	AActor* ViewTarget = TopDownCamera;
	if (Unit)
	{
		ViewTarget = Unit;
	}
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (PC && PC->GetViewTarget() != ViewTarget)
	{
		PC->SetViewTargetWithBlend(ViewTarget, CameraBlendTime, VTBlend_Cubic);
	}
}

// --- 턴 조작 ---

void ASamsaraBattleGameMode::SelectUnit(int32 Number)
{
	if (Phase != ESamsaraBattlePhase::Input)
	{
		return;
	}
	for (ASamsaraBattleUnit* Unit : Units)
	{
		if (Unit->Team == CurrentTeam && Unit->Number == Number)
		{
			if (!Unit->IsAlive())
			{
				ShowNotice(LOCTEXT("DeadUnit", "쓰러진 유닛입니다."));
			}
			else if (SelectedUnit != Unit)
			{
				SelectedUnit = Unit;
				ClearOrder();
			}
			return;
		}
	}
}

void ASamsaraBattleGameMode::BeginMoveTargeting()
{
	if (Phase != ESamsaraBattlePhase::Input)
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
}

void ASamsaraBattleGameMode::BeginSkillTargeting(ESamsaraSkillSlot SkillSlot)
{
	if (Phase != ESamsaraBattlePhase::Input)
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

bool ASamsaraBattleGameMode::ConfirmPoint(FVector Point)
{
	if (Phase != ESamsaraBattlePhase::Input || !SelectedUnit)
	{
		return false;
	}

	if (Targeting == ESamsaraTargeting::Move)
	{
		TArray<FVector> Path;
		bool bInRange = false;
		if (!FindMovePath(Point, Path, bInRange))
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
		if (FVector::Dist2D(GetSkillOrigin(), Point) > GetBasicRange(*SelectedUnit))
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

void ASamsaraBattleGameMode::ExecuteTurn()
{
	if (Phase != ESamsaraBattlePhase::Input)
	{
		return;
	}
	if (!SelectedUnit || (!bHasMovePoint && !bHasSkillPoint))
	{
		ShowNotice(LOCTEXT("NothingToDo", "이동 지점이나 스킬 지점을 먼저 정하세요."));
		return;
	}

	Phase = ESamsaraBattlePhase::Executing;
	Targeting = ESamsaraTargeting::None;
	AttackQueue.Reset();
	bSkillStarted = false;
	bAttackPlaying = false;
	EndDelay = 0.8f;

	ViewUnit(SelectedUnit);
	if (bHasMovePoint)
	{
		SelectedUnit->StartMove(MovePath);
	}
}

// --- 거리 계산 ---

bool ASamsaraBattleGameMode::FindMovePath(const FVector& Point, TArray<FVector>& OutPath, bool& bOutInRange) const
{
	bOutInRange = false;

	// 다른 유닛이 서 있는 자리에는 설 수 없다
	for (const ASamsaraBattleUnit* Unit : Units)
	{
		if (Unit != SelectedUnit && Unit->IsAlive() && FVector::Dist2D(Unit->GetFootLocation(), Point) < ASamsaraBattleUnit::Radius * 2.f)
		{
			return false;
		}
	}

	const UNavigationPath* NavPath = UNavigationSystemV1::FindPathToLocationSynchronously(GetWorld(), SelectedUnit->GetFootLocation(), Point);
	if (!NavPath || !NavPath->IsValid() || NavPath->IsPartial() || NavPath->PathPoints.Num() < 2)
	{
		return false;
	}

	OutPath = NavPath->PathPoints;
	// 내비게이션 메시는 바닥에서 조금 떠 있으므로 바닥 높이로 맞춘다
	for (FVector& PathPoint : OutPath)
	{
		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByObjectType(Hit, PathPoint + FVector(0, 0, 50), PathPoint - FVector(0, 0, 200),
			FCollisionObjectQueryParams(ECC_WorldStatic)))
		{
			PathPoint.Z = Hit.ImpactPoint.Z;
		}
	}

	float Length = 0.f;
	for (int32 Index = 1; Index < OutPath.Num(); ++Index)
	{
		Length += FVector::Dist(OutPath[Index - 1], OutPath[Index]);
	}
	bOutInRange = Length <= SelectedUnit->Speed * Config->MetersPerSpeed * 100.f;
	return true;
}

FVector ASamsaraBattleGameMode::GetSkillOrigin() const
{
	return bHasMovePoint ? MovePath.Last() : SelectedUnit->GetFootLocation();
}

float ASamsaraBattleGameMode::GetBasicRange(const ASamsaraBattleUnit& Unit) const
{
	return Config->GetBasicAttackRange(Unit.GetCharacter().WeaponType);
}

ASamsaraBattleUnit* ASamsaraBattleGameMode::FindEnemyAt(const FVector& Point, int32 AttackerTeam) const
{
	ASamsaraBattleUnit* Best = nullptr;
	float BestDistance = Config->BasicAttackPointRadius * 100.f;
	for (ASamsaraBattleUnit* Unit : Units)
	{
		const float Distance = FVector::Dist2D(Unit->GetFootLocation(), Point);
		if (Unit->Team != AttackerTeam && Unit->IsAlive() && Distance <= BestDistance)
		{
			Best = Unit;
			BestDistance = Distance;
		}
	}
	return Best;
}

// --- 실행 ---

void ASamsaraBattleGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (Units.IsEmpty())
	{
		return;
	}
	if (Phase == ESamsaraBattlePhase::Input)
	{
		TimeLeft -= DeltaSeconds;
		if (TimeLeft <= 0.f)
		{
			EndTurn(); // 기획서: 제한 시간을 넘기면 행동 없이 바로 상대 턴
		}
	}
	else if (Phase == ESamsaraBattlePhase::Executing)
	{
		TickExecution(DeltaSeconds);
	}
	DrawIndicators();
}

void ASamsaraBattleGameMode::BeginSkill()
{
	bSkillStarted = true;
	if (!bHasSkillPoint)
	{
		return;
	}

	SelectedUnit->FaceTo(SkillPoint);
	ASamsaraBattleUnit* Target = FindEnemyAt(SkillPoint, SelectedUnit->Team);

	// 지원: Target 이 기본공격 사거리 안에 있는 아군들이 먼저 기본공격을 한다
	if (Target && FMath::FRand() < Config->SupportChance)
	{
		for (ASamsaraBattleUnit* Ally : Units)
		{
			if (Ally != SelectedUnit && Ally->Team == SelectedUnit->Team && Ally->IsAlive()
				&& FVector::Dist2D(Ally->GetFootLocation(), Target->GetFootLocation()) <= GetBasicRange(*Ally))
			{
				AttackQueue.Add(FAttackStep{ Ally, Target, EAttackKind::Support });
			}
		}
	}
	AttackQueue.Add(FAttackStep{ SelectedUnit.Get(), Target, EAttackKind::Main });
}

void ASamsaraBattleGameMode::TickExecution(float DeltaSeconds)
{
	if (SelectedUnit->IsMoving())
	{
		return;
	}
	if (!bSkillStarted)
	{
		BeginSkill();
	}

	if (bAttackPlaying)
	{
		AttackTime += DeltaSeconds;
		if (!bHitDone && AttackTime >= AttackLength * 0.4f)
		{
			bHitDone = true;
			const FAttackStep Step = AttackQueue[0]; // 반격이 대기열에 끼어들 수 있어 복사해 둔다
			ResolveAttack(Step);
		}
		if (AttackTime >= AttackLength)
		{
			if (ASamsaraBattleUnit* Attacker = AttackQueue[0].Attacker.Get())
			{
				Attacker->PlayIdle();
			}
			AttackQueue.RemoveAt(0);
			bAttackPlaying = false;
		}
		return;
	}

	while (!AttackQueue.IsEmpty())
	{
		const FAttackStep Step = AttackQueue[0];
		ASamsaraBattleUnit* Attacker = Step.Attacker.Get();
		ASamsaraBattleUnit* Target = Step.Target.Get();
		// 앞선 공격으로 쓰러졌으면 건너뛴다 (지점에 적이 없는 기본공격은 헛손질로 실행)
		if (!Attacker || !Attacker->IsAlive() || (Target && !Target->IsAlive()))
		{
			AttackQueue.RemoveAt(0);
			continue;
		}

		if (Target)
		{
			Attacker->FaceTo(Target->GetFootLocation());
		}
		if (Step.Kind == EAttackKind::Support)
		{
			Attacker->ShowPopup(LOCTEXT("Support", "지원"));
		}
		else if (Step.Kind == EAttackKind::Counter)
		{
			Attacker->ShowPopup(LOCTEXT("Counter", "반격"));
		}
		ViewUnit(Attacker);
		AttackLength = FMath::Max(0.3f, Attacker->PlayAttack());
		AttackTime = 0.f;
		bHitDone = false;
		bAttackPlaying = true;
		return;
	}

	EndDelay -= DeltaSeconds;
	if (EndDelay <= 0.f)
	{
		EndTurn();
	}
}

void ASamsaraBattleGameMode::ResolveAttack(const FAttackStep& Step)
{
	ASamsaraBattleUnit* Attacker = Step.Attacker.Get();
	ASamsaraBattleUnit* Target = Step.Target.Get();
	if (!Attacker || !Target || !Target->IsAlive())
	{
		return;
	}

	// 반격은 공격자가 자신의 기본공격 사거리 안에 있을 때만 한다
	const bool bCanCounter = FVector::Dist2D(Attacker->GetFootLocation(), Target->GetFootLocation()) <= GetBasicRange(*Target);
	// 반격에 의한 피격 반응은 일어나지 않는다
	const ESamsaraReaction Reaction = Step.Kind == EAttackKind::Counter
		? ESamsaraReaction::None
		: Config->RollReaction([]() { return FMath::FRand(); }, bCanCounter);

	if (Reaction == ESamsaraReaction::Evade)
	{
		Target->ShowPopup(LOCTEXT("Evade", "회피"));
		UE_LOG(LogTemp, Log, TEXT("[Battle] %s -> %s kind=%d evaded"), *Attacker->GetCharacter().Id.ToString(),
			*Target->GetCharacter().Id.ToString(), static_cast<int32>(Step.Kind));
		return;
	}

	const bool bCritical = FMath::FRand() < Config->CriticalChance;
	const bool bWeakness = FMath::FRand() < Config->WeaknessChance;
	const float Element = USamsaraBattleConfig::GetElementMultiplier(Attacker->GetCharacter().Element, Target->GetCharacter().Element);
	const int32 Damage = Config->CalcDamage(Attacker->Attack, Target->Defense, Element, bCritical, bWeakness, Reaction == ESamsaraReaction::Guard);
	Target->ApplyDamage(Damage);

	FString Text = FString::Printf(TEXT("-%d"), Damage);
	if (Reaction == ESamsaraReaction::Guard) Text = TEXT("방어 ") + Text;
	if (bWeakness)                           Text = TEXT("약점 ") + Text;
	if (bCritical)                           Text = TEXT("치명타 ") + Text;
	Target->ShowPopup(FText::FromString(Text));

	UE_LOG(LogTemp, Log, TEXT("[Battle] %s -> %s kind=%d reaction=%d crit=%d weak=%d damage=%d hp=%d dist=%.0f range=%.0f"),
		*Attacker->GetCharacter().Id.ToString(), *Target->GetCharacter().Id.ToString(), static_cast<int32>(Step.Kind),
		static_cast<int32>(Reaction), bCritical ? 1 : 0, bWeakness ? 1 : 0, Damage, Target->Health,
		FVector::Dist2D(Attacker->GetFootLocation(), Target->GetFootLocation()), GetBasicRange(*Target));

	if (Reaction == ESamsaraReaction::Counter && Target->IsAlive())
	{
		AttackQueue.Insert(FAttackStep{ Target, Attacker, EAttackKind::Counter }, 1); // 지금 공격 바로 다음
	}
}

// --- 표시 ---

void ASamsaraBattleGameMode::DrawRing(const FVector& Center, float RingRadius, const FLinearColor& Color, float Thickness)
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

void ASamsaraBattleGameMode::DrawIndicators()
{
	if (!Lines)
	{
		return;
	}
	Lines->Flush();
	if (Phase != ESamsaraBattlePhase::Input)
	{
		return;
	}

	for (const ASamsaraBattleUnit* Unit : Units)
	{
		if (Unit->IsAlive())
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
	const ASamsaraBattlePlayerController* PC = Cast<ASamsaraBattlePlayerController>(GetWorld()->GetFirstPlayerController());
	const bool bHasCursor = PC && PC->GetPointUnderCursor(Cursor);

	if (bHasMovePoint)
	{
		DrawPath(MovePath, OkColor);
	}
	else if (Targeting == ESamsaraTargeting::Move && bHasCursor)
	{
		// 마우스 위치까지의 최단 경로 미리보기: 갈 수 있으면 초록, 아니면 빨강
		TArray<FVector> Path;
		bool bInRange = false;
		if (FindMovePath(Cursor, Path, bInRange))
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
		const float Range = GetBasicRange(*SelectedUnit);
		const float PointRadius = Config->BasicAttackPointRadius * 100.f;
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

void ASamsaraBattleGameMode::ShowNotice(const FText& Text)
{
	Notice = Text;
	NoticeUntil = GetWorld()->GetTimeSeconds() + 2.f;
}

FText ASamsaraBattleGameMode::GetNotice() const
{
	return GetWorld()->GetTimeSeconds() < NoticeUntil ? Notice : FText::GetEmpty();
}

void ASamsaraBattleGameMode::ReturnToLobby()
{
	if (USamsaraGameInstance* GI = GetGameInstance<USamsaraGameInstance>())
	{
		GI->OpenLobby();
	}
}

#undef LOCTEXT_NAMESPACE
