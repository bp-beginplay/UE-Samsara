#include "SamsaraBattleGameMode.h"
#include "SamsaraBattleGameState.h"
#include "SamsaraBattleUnit.h"
#include "SamsaraGameInstance.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "SamsaraBattle"

ASamsaraBattleGameMode::ASamsaraBattleGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = nullptr;
	PlayerControllerClass = ASamsaraBattlePlayerController::StaticClass();
	GameStateClass = ASamsaraBattleGameState::StaticClass();
}

ASamsaraBattleGameState& ASamsaraBattleGameMode::Battle() const
{
	return *GetGameState<ASamsaraBattleGameState>();
}

// --- 접속과 덱 ---

void ASamsaraBattleGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	// 방을 연 플레이어가 먼저 들어오므로 팀 0, 다음에 접속한 플레이어가 팀 1
	if (ASamsaraBattlePlayerController* PC = Cast<ASamsaraBattlePlayerController>(NewPlayer))
	{
		for (int32 Team = 0; Team < 2; ++Team)
		{
			if (!Players[Team].IsValid())
			{
				Players[Team] = PC;
				PC->Team = Team;
				break;
			}
		}
	}
}

void ASamsaraBattleGameMode::Logout(AController* Exiting)
{
	for (int32 Team = 0; Team < 2; ++Team)
	{
		if (Exiting && Players[Team].Get() == Exiting)
		{
			Players[Team] = nullptr;
			Decks[Team].Reset();
			const ASamsaraBattleGameState* State = GetGameState<ASamsaraBattleGameState>();
			if (State && !State->Units.IsEmpty() && State->Phase != ESamsaraBattlePhase::Finished)
			{
				Finish(INDEX_NONE); // 상대의 연결이 끊기면 승패 없이 끝낸다 (임시)
			}
		}
	}
	Super::Logout(Exiting);
}

void ASamsaraBattleGameMode::SubmitDeck(ASamsaraBattlePlayerController& Player, const TArray<FSamsaraDeckSlot>& DeckSlots)
{
	const USamsaraGameInstance* GI = GetGameInstance<USamsaraGameInstance>();
	const USamsaraDeckConfig* DeckConfig = GI ? GI->GetDeckConfig() : nullptr;
	if (!DeckConfig || Player.Team == INDEX_NONE || !Battle().Units.IsEmpty())
	{
		return;
	}

	// 다른 컴퓨터에서 온 덱이므로 편성 규칙에 맞는 것만 받는다
	FSamsaraDeck Deck;
	for (const FSamsaraDeckSlot& DeckSlot : DeckSlots)
	{
		const FSamsaraCharacterDef* Character = DeckConfig->FindCharacter(DeckSlot.CharacterId);
		const bool bDuplicate = Deck.Slots.ContainsByPredicate([&DeckSlot](const FSamsaraDeckSlot& Other) { return Other.CharacterId == DeckSlot.CharacterId; });
		if (!Character || Deck.Slots.Num() >= USamsaraGameInstance::MaxDeckSize || (bDuplicate && !DeckConfig->bAllowDuplicateCharacters))
		{
			continue;
		}
		FSamsaraDeckSlot Accepted = DeckSlot;
		const FSamsaraWeaponDef* Weapon = DeckConfig->FindWeapon(DeckSlot.WeaponId);
		if (!Weapon || !USamsaraDeckConfig::CanEquip(*Character, *Weapon) || USamsaraDeckConfig::CountEquipped(Deck, DeckSlot.WeaponId) >= Weapon->Count)
		{
			Accepted.WeaponId = NAME_None;
		}
		Deck.Slots.Add(Accepted);
	}

	if (Deck.Slots.IsEmpty())
	{
		Player.ClientReturnToLobby(); // 덱이 비어 있으면 전투를 시작할 수 없다
		return;
	}
	Decks[Player.Team] = MoveTemp(Deck.Slots);
}

void ASamsaraBattleGameMode::SpawnTeam(int32 Team, const TArray<FSamsaraDeckSlot>& Members)
{
	const USamsaraDeckConfig* DeckConfig = GetGameInstance<USamsaraGameInstance>()->GetDeckConfig();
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
			Unit->Setup(*DeckConfig->FindCharacter(Members[Index].CharacterId), DeckConfig->FindWeapon(Members[Index].WeaponId), Team, Index + 1);
			Unit->SetSightRange(Battle().GetConfig().VisionRange * 100.f);
			Battle().Units.Add(Unit);
		}
	}
}

void ASamsaraBattleGameMode::TryStartBattle()
{
	// 혼자 실행하면(매칭이 없는 로비 PvP) 양쪽 모두 자기 덱을 쓴다 (임시)
	const bool bAlone = GetNetMode() == NM_Standalone;
	if (Decks[0].IsEmpty() || (!bAlone && Decks[1].IsEmpty()))
	{
		return;
	}
	ASamsaraBattleGameState& State = Battle();
	if (State.Units.IsEmpty())
	{
		SpawnTeam(0, Decks[0]);
		SpawnTeam(1, bAlone ? Decks[0] : Decks[1]);
		State.ForceNetUpdate();
	}
	if (!bReady[0] || (!bAlone && !bReady[1]))
	{
		return;
	}

	// 결과는 서버가 정하고, 각 화면은 같은 시각에 맞춰 동전이 도는 모습만 보여 준다
	State.CurrentTeam = FMath::RandRange(0, 1);
	State.CoinTossTime = State.GetServerWorldTimeSeconds();
	State.Phase = ESamsaraBattlePhase::CoinToss;
	State.ForceNetUpdate();
}

void ASamsaraBattleGameMode::SetPlayerReady(const ASamsaraBattlePlayerController& Player)
{
	if (Player.Team != INDEX_NONE && !Battle().Units.IsEmpty())
	{
		bReady[Player.Team] = true;
	}
}

// --- 턴 ---

void ASamsaraBattleGameMode::StartTurn(int32 Team)
{
	ASamsaraBattleGameState& State = Battle();
	State.CurrentTeam = Team;
	State.Phase = ESamsaraBattlePhase::Input;
	State.TurnEndTime = State.GetServerWorldTimeSeconds() + State.GetConfig().TurnTimeLimit;
	State.ViewedUnit = nullptr;
	++State.TurnNumber;
	State.ForceNetUpdate();
	ActingUnit = nullptr;
}

void ASamsaraBattleGameMode::EndTurn()
{
	// 기획서: 적을 모두 쓰러뜨리면 승리
	for (int32 Team = 0; Team < 2; ++Team)
	{
		const bool bAnyAlive = Battle().Units.ContainsByPredicate([Team](const ASamsaraBattleUnit* Unit) { return Unit->Team == Team && Unit->IsAlive(); });
		if (!bAnyAlive)
		{
			Finish(1 - Team);
			return;
		}
	}
	StartTurn(1 - Battle().CurrentTeam);
}

void ASamsaraBattleGameMode::Finish(int32 Winner)
{
	ASamsaraBattleGameState& State = Battle();
	State.Winner = Winner;
	State.Phase = ESamsaraBattlePhase::Finished;
	State.ViewedUnit = nullptr;
	++State.TurnNumber;
	State.ForceNetUpdate();
	ActingUnit = nullptr;
	AttackQueue.Reset();
}

void ASamsaraBattleGameMode::SubmitOrder(ASamsaraBattlePlayerController& Player, const FSamsaraTurnOrder& Order)
{
	ASamsaraBattleGameState& State = Battle();
	if (!Player.CanCommand() || Order.TurnNumber != State.TurnNumber)
	{
		return; // 상대 턴이거나 이미 지나간 턴의 명령
	}
	if (!Order.bHasMovePoint && !Order.bHasSkillPoint)
	{
		EndTurn(); // 아무 지점도 정하지 않고 실행하면 행동 없이 턴을 끝낸다
		return;
	}
	ASamsaraBattleUnit* Unit = State.FindUnit(State.CurrentTeam, Order.UnitNumber);
	if (!Unit || !Unit->IsAlive())
	{
		return;
	}

	// 거리와 경로는 서버에서 다시 계산해 확인한다
	TArray<FVector> Path;
	if (Order.bHasMovePoint)
	{
		bool bInRange = false;
		if (!State.FindMovePath(*Unit, Order.MovePoint, Path, bInRange) || !bInRange)
		{
			Player.ClientShowNotice(LOCTEXT("CannotReach", "갈 수 없는 지점입니다."));
			return;
		}
	}
	if (Order.bHasSkillPoint)
	{
		const FVector Origin = Order.bHasMovePoint ? Path.Last() : Unit->GetFootLocation();
		if (FVector::Dist2D(Origin, Order.SkillPoint) > State.GetBasicRange(*Unit) + 1.f)
		{
			Player.ClientShowNotice(LOCTEXT("SkillTooFar", "스킬 사거리 밖입니다."));
			return;
		}
	}

	ActingUnit = Unit;
	bHasSkillPoint = Order.bHasSkillPoint;
	SkillPoint = Order.SkillPoint;
	AttackQueue.Reset();
	bSkillStarted = false;
	bAttackPlaying = false;
	EndDelay = 0.4f;

	State.Phase = ESamsaraBattlePhase::Executing;
	State.ViewedUnit = Unit;
	State.ForceNetUpdate();
	if (Order.bHasMovePoint)
	{
		StopBeforeHiddenEnemy(*Unit, Path);
		Unit->MulticastStartMove(Path);
	}
}

void ASamsaraBattleGameMode::StopBeforeHiddenEnemy(const ASamsaraBattleUnit& Unit, TArray<FVector>& Path) const
{
	constexpr float Gap = ASamsaraBattleUnit::Radius * 2.f;
	constexpr float Step = 10.f;
	auto IsBlocked = [this, &Unit](const FVector& Point)
	{
		return Battle().GetUnits().ContainsByPredicate([&](const ASamsaraBattleUnit* Other)
		{
			return Other != &Unit && Other->IsAlive() && FVector::Dist2D(Other->GetFootLocation(), Point) < Gap;
		});
	};
	// 끝에서부터 조금씩 되돌아온다. 시작 위치까지 막혀 있으면 움직이지 않는다
	while (Path.Num() > 1 && IsBlocked(Path.Last()))
	{
		const FVector Back = Path[Path.Num() - 2] - Path.Last();
		if (Back.Size() <= Step)
		{
			Path.Pop();
		}
		else
		{
			Path.Last() += Back.GetSafeNormal() * Step;
		}
	}
}

void ASamsaraBattleGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	switch (Battle().Phase)
	{
	case ESamsaraBattlePhase::Waiting:
		TryStartBattle();
		break;
	case ESamsaraBattlePhase::CoinToss:
		if (Battle().GetServerWorldTimeSeconds() >= Battle().CoinTossTime + Battle().GetConfig().CoinSpinTime + Battle().GetConfig().CoinResultTime)
		{
			StartTurn(Battle().CurrentTeam);
		}
		break;
	case ESamsaraBattlePhase::Input:
		if (Battle().GetTimeLeft() <= 0.f)
		{
			EndTurn(); // 기획서: 제한 시간을 넘기면 행동 없이 바로 상대 턴
		}
		break;
	case ESamsaraBattlePhase::Executing:
		TickExecution(DeltaSeconds);
		break;
	default:
		break;
	}
}

// --- 실행 ---

ASamsaraBattleUnit* ASamsaraBattleGameMode::FindEnemyAt(const FVector& Point, int32 AttackerTeam) const
{
	ASamsaraBattleUnit* Best = nullptr;
	float BestDistance = Battle().GetConfig().BasicAttackPointRadius * 100.f;
	for (ASamsaraBattleUnit* Unit : Battle().GetUnits())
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

void ASamsaraBattleGameMode::BeginSkill()
{
	bSkillStarted = true;
	if (!bHasSkillPoint)
	{
		return;
	}

	// 숨은 적 때문에 이동을 일찍 멈춰 사거리 밖이 되었으면 스킬은 실행하지 않는다 (임시)
	if (FVector::Dist2D(ActingUnit->GetFootLocation(), SkillPoint) > Battle().GetBasicRange(*ActingUnit) + 1.f)
	{
		ActingUnit->ShowPopup(LOCTEXT("Interrupted", "사거리 밖"));
		return;
	}

	ActingUnit->FaceTo(SkillPoint);
	ASamsaraBattleUnit* Target = FindEnemyAt(SkillPoint, ActingUnit->Team);

	// 지원: Target 이 기본공격 사거리 안에 있는 아군들이 먼저 기본공격을 한다
	if (Target && FMath::FRand() < ActingUnit->GetCharacter().SupportChance)
	{
		for (ASamsaraBattleUnit* Ally : Battle().GetUnits())
		{
			if (Ally != ActingUnit && Ally->Team == ActingUnit->Team && Ally->IsAlive()
				&& FVector::Dist2D(Ally->GetFootLocation(), Target->GetFootLocation()) <= Battle().GetBasicRange(*Ally))
			{
				AttackQueue.Add(FAttackStep{ Ally, Target, EAttackKind::Support });
			}
		}
	}
	AttackQueue.Add(FAttackStep{ ActingUnit.Get(), Target, EAttackKind::Main });
}

void ASamsaraBattleGameMode::TickExecution(float DeltaSeconds)
{
	if (ActingUnit->IsMoving())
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
		if (!bHitDone && AttackTime >= AttackLength * ASamsaraBattleUnit::HitTime)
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
		Battle().ViewedUnit = Attacker;
		Battle().ForceNetUpdate();
		AttackLength = FMath::Max(0.3f, Attacker->PlayAttack(Target ? Target->GetFootLocation() : SkillPoint, Step.Kind == EAttackKind::Main));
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
	const bool bCanCounter = FVector::Dist2D(Attacker->GetFootLocation(), Target->GetFootLocation()) <= Battle().GetBasicRange(*Target);
	// 반격에 의한 피격 반응은 일어나지 않는다
	const ESamsaraReaction Reaction = Step.Kind == EAttackKind::Counter
		? ESamsaraReaction::None
		: USamsaraBattleConfig::RollReaction([]() { return FMath::FRand(); }, bCanCounter,
			Target->GetCharacter().EvadeChance, Target->GetCharacter().GuardChance, Target->GetCharacter().CounterChance);

	if (Reaction == ESamsaraReaction::Evade)
	{
		Target->ShowPopup(LOCTEXT("Evade", "회피"));
		UE_LOG(LogTemp, Log, TEXT("[Battle] %s -> %s kind=%d evaded"), *Attacker->GetCharacter().Id.ToString(),
			*Target->GetCharacter().Id.ToString(), static_cast<int32>(Step.Kind));
		return;
	}

	// 치명타와 약점은 공격하는 캐릭터의 확률로 판정한다
	const bool bCritical = FMath::FRand() < Attacker->GetCharacter().CriticalChance;
	const bool bWeakness = FMath::FRand() < Attacker->GetCharacter().WeaknessChance;
	const float Element = USamsaraBattleConfig::GetElementMultiplier(Attacker->GetCharacter().Element, Target->GetCharacter().Element);
	const int32 Damage = Battle().GetConfig().CalcDamage(Attacker->Attack, USamsaraBattleConfig::BasicAttackSkillMultiplier, Target->Defense, Element, bCritical, bWeakness, Reaction == ESamsaraReaction::Guard);
	Target->ApplyDamage(Damage);
	Attacker->MulticastImpact(Target, Reaction == ESamsaraReaction::Guard, bCritical);

	FString Text = FString::Printf(TEXT("-%d"), Damage);
	if (Reaction == ESamsaraReaction::Guard) Text = TEXT("방어 ") + Text;
	if (bWeakness)                           Text = TEXT("약점 ") + Text;
	if (bCritical)                           Text = TEXT("치명타 ") + Text;
	Target->ShowPopup(FText::FromString(Text));

	UE_LOG(LogTemp, Log, TEXT("[Battle] %s -> %s kind=%d reaction=%d crit=%d weak=%d damage=%d hp=%d dist=%.0f range=%.0f"),
		*Attacker->GetCharacter().Id.ToString(), *Target->GetCharacter().Id.ToString(), static_cast<int32>(Step.Kind),
		static_cast<int32>(Reaction), bCritical ? 1 : 0, bWeakness ? 1 : 0, Damage, Target->Health,
		FVector::Dist2D(Attacker->GetFootLocation(), Target->GetFootLocation()), Battle().GetBasicRange(*Target));

	if (Reaction == ESamsaraReaction::Counter && Target->IsAlive())
	{
		AttackQueue.Insert(FAttackStep{ Target, Attacker, EAttackKind::Counter }, 1); // 지금 공격 바로 다음
	}
}

#undef LOCTEXT_NAMESPACE
