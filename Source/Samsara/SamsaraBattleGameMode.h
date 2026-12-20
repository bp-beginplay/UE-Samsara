// Samsara - 전투 규칙 (서버에서만 실행)
// 리슨 서버: 방을 연 플레이어가 팀 0, 접속한 플레이어가 팀 1 이고 각자 로비에서 선택한 덱을 쓴다.
// 매칭이 아직 없어 로비에서 혼자 시작하면 한 PC에서 양쪽 턴을 번갈아 조작한다 (임시).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SamsaraBattlePlayerController.h"
#include "SamsaraBattleGameMode.generated.h"

class ASamsaraBattleGameState;
class ASamsaraBattleUnit;

UCLASS()
class SAMSARA_API ASamsaraBattleGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASamsaraBattleGameMode();
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;
	virtual void Tick(float DeltaSeconds) override;

	void SubmitDeck(ASamsaraBattlePlayerController& Player, const TArray<FSamsaraDeckSlot>& DeckSlots);
	/** 이 플레이어의 화면이 전투를 시작할 준비가 되었다 */
	void SetPlayerReady(const ASamsaraBattlePlayerController& Player);
	void SubmitOrder(ASamsaraBattlePlayerController& Player, const FSamsaraTurnOrder& Order);

protected:
	/** 양 팀의 시작 줄이 맵 중앙에서 떨어진 거리와 유닛 간격, cm (임시) */
	UPROPERTY(EditAnywhere, Category = "Battle")
	float StartLineDistance = 1000.f;

	UPROPERTY(EditAnywhere, Category = "Battle")
	float StartSpacing = 250.f;

private:
	enum class EAttackKind : uint8 { Main, Support, Counter };

	struct FAttackStep
	{
		TWeakObjectPtr<ASamsaraBattleUnit> Attacker;
		TWeakObjectPtr<ASamsaraBattleUnit> Target;
		EAttackKind Kind = EAttackKind::Main;
	};

	ASamsaraBattleGameState& Battle() const;
	/** 양쪽 덱이 모이면 유닛을 만들고, 양쪽 화면이 모두 준비되면 동전을 던진다 */
	void TryStartBattle();
	void SpawnTeam(int32 Team, const TArray<FSamsaraDeckSlot>& Members);
	void StartTurn(int32 Team);
	void EndTurn();
	/** Winner 가 INDEX_NONE 이면 승패 없이 끝낸다 */
	void Finish(int32 Winner);

	/** 안 보이던 적이 이동 지점에 서 있으면 그 앞에서 멈추도록 경로를 줄인다 (임시) */
	void StopBeforeHiddenEnemy(const ASamsaraBattleUnit& Unit, TArray<FVector>& Path) const;
	ASamsaraBattleUnit* FindEnemyAt(const FVector& Point, int32 AttackerTeam) const;
	void BeginSkill();
	void TickExecution(float DeltaSeconds);
	void ResolveAttack(const FAttackStep& Step);

	TWeakObjectPtr<ASamsaraBattlePlayerController> Players[2];
	TArray<FSamsaraDeckSlot> Decks[2];
	bool bReady[2] = { false, false };

	// 실행 상태
	UPROPERTY(Transient)
	TObjectPtr<ASamsaraBattleUnit> ActingUnit;

	bool bHasSkillPoint = false;
	FVector SkillPoint = FVector::ZeroVector;
	TArray<FAttackStep> AttackQueue;
	bool bSkillStarted = false;
	bool bAttackPlaying = false;
	bool bHitDone = false;
	float AttackTime = 0.f;
	float AttackLength = 0.f;
	float EndDelay = 0.f;
};
