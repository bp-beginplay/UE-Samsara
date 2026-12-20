// Samsara - 전투 (인게임)
// 매칭이 아직 없어 한 PC에서 양쪽 턴을 번갈아 조작하는 시험용 방식이다 (임시). 양쪽 모두 로비에서 선택한 덱을 쓴다.
//
// 턴 조작 (기획서):
//   숫자키로 유닛 지정 -> Q + 좌클릭으로 이동 지점 -> F/E/R/T + 좌클릭으로 스킬 지점 -> 스페이스바로 실행 -> 다음 턴
//   이동 지점을 정했으면 그 지점에서, 아니면 현재 위치에서 스킬 사거리를 잰다.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SamsaraBattleTypes.h"
#include "SamsaraBattleGameMode.generated.h"

class ACameraActor;
class ASamsaraBattleUnit;
class ULineBatchComponent;
class USamsaraBattleWidget;

UENUM(BlueprintType)
enum class ESamsaraBattlePhase : uint8
{
	Input,      // 행동 입력
	Executing,  // 이동과 스킬 실행
	Finished,   // 승패 결정
};

UENUM(BlueprintType)
enum class ESamsaraTargeting : uint8
{
	None,
	Move,   // Q: 이동 지점을 고르는 중
	Skill,  // F/E/R/T: 스킬 지점을 고르는 중
};

UCLASS()
class SAMSARA_API ASamsaraBattleGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASamsaraBattleGameMode();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	// --- 턴 조작 ---
	/** 숫자키 1~6 */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	void SelectUnit(int32 Number);

	/** Q */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	void BeginMoveTargeting();

	/** F / E / R / T */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	void BeginSkillTargeting(ESamsaraSkillSlot SkillSlot);

	/** 좌클릭: 고르는 중인 지점을 정한다. 정할 수 없는 지점이면 false */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	bool ConfirmPoint(FVector Point);

	/** 스페이스바 */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	void ExecuteTurn();

	// --- 상태 (UI 표시용) ---
	UFUNCTION(BlueprintPure, Category = "Battle")
	ESamsaraBattlePhase GetPhase() const { return Phase; }

	UFUNCTION(BlueprintPure, Category = "Battle")
	ESamsaraTargeting GetTargeting() const { return Targeting; }

	UFUNCTION(BlueprintPure, Category = "Battle")
	int32 GetCurrentTeam() const { return CurrentTeam; }

	UFUNCTION(BlueprintPure, Category = "Battle")
	int32 GetWinner() const { return Winner; }

	UFUNCTION(BlueprintPure, Category = "Battle")
	float GetTimeLeft() const { return TimeLeft; }

	UFUNCTION(BlueprintPure, Category = "Battle")
	ASamsaraBattleUnit* GetSelectedUnit() const { return SelectedUnit; }

	UFUNCTION(BlueprintPure, Category = "Battle")
	TArray<ASamsaraBattleUnit*> GetUnits() const { return ObjectPtrDecay(Units); }

	UFUNCTION(BlueprintPure, Category = "Battle")
	FText GetNotice() const;

	bool HasMovePoint() const { return bHasMovePoint; }
	bool HasSkillPoint() const { return bHasSkillPoint; }

	void ReturnToLobby();

protected:
	/** 양 팀의 시작 줄이 맵 중앙에서 떨어진 거리와 유닛 간격, cm (임시) */
	UPROPERTY(EditAnywhere, Category = "Battle")
	float StartLineDistance = 1000.f;

	UPROPERTY(EditAnywhere, Category = "Battle")
	float StartSpacing = 250.f;

	/** 기본 카메라 (탑다운 뷰) */
	UPROPERTY(EditAnywhere, Category = "Camera")
	FVector TopDownLocation = FVector(0.f, 1060.f, 2910.f);

	UPROPERTY(EditAnywhere, Category = "Camera")
	FRotator TopDownRotation = FRotator(-70.f, -90.f, 0.f);

	UPROPERTY(EditAnywhere, Category = "Camera")
	float TopDownFOV = 60.f;

	UPROPERTY(EditAnywhere, Category = "Battle")
	TSoftObjectPtr<USamsaraBattleConfig> ConfigAsset = TSoftObjectPtr<USamsaraBattleConfig>(FSoftObjectPath(TEXT("/Game/Data/DA_BattleConfig.DA_BattleConfig")));

private:
	enum class EAttackKind : uint8 { Main, Support, Counter };

	struct FAttackStep
	{
		TWeakObjectPtr<ASamsaraBattleUnit> Attacker;
		TWeakObjectPtr<ASamsaraBattleUnit> Target;
		EAttackKind Kind = EAttackKind::Main;
	};

	void SpawnTeams();
	void StartTurn(int32 Team);
	void EndTurn();
	void ClearOrder();
	void ShowNotice(const FText& Text);
	void CheckVictory();

	/** 이동 지점까지의 최단 경로. 갈 수 없으면 false. bOutInRange 는 속도 한도 안인지 */
	bool FindMovePath(const FVector& Point, TArray<FVector>& OutPath, bool& bOutInRange) const;
	/** 스킬 사거리를 재는 기준 위치 (이동 지점 또는 현재 위치) */
	FVector GetSkillOrigin() const;
	float GetBasicRange(const ASamsaraBattleUnit& Unit) const;
	ASamsaraBattleUnit* FindEnemyAt(const FVector& Point, int32 AttackerTeam) const;

	void BeginSkill();
	void TickExecution(float DeltaSeconds);
	void ResolveAttack(const FAttackStep& Step);
	/** 유닛의 3인칭 카메라로 전환. nullptr 이면 탑다운 카메라 */
	void ViewUnit(ASamsaraBattleUnit* Unit);

	void DrawIndicators();
	void DrawRing(const FVector& Center, float RingRadius, const FLinearColor& Color, float Thickness = 5.f);

	UPROPERTY(Transient)
	TObjectPtr<const USamsaraBattleConfig> Config;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ASamsaraBattleUnit>> Units;

	UPROPERTY(Transient)
	TObjectPtr<ASamsaraBattleUnit> SelectedUnit;

	UPROPERTY(Transient)
	TObjectPtr<ACameraActor> TopDownCamera;

	UPROPERTY(Transient)
	TObjectPtr<ULineBatchComponent> Lines;

	UPROPERTY(Transient)
	TObjectPtr<USamsaraBattleWidget> BattleWidget;

	ESamsaraBattlePhase Phase = ESamsaraBattlePhase::Input;
	ESamsaraTargeting Targeting = ESamsaraTargeting::None;
	int32 CurrentTeam = 0;
	int32 Winner = INDEX_NONE;
	float TimeLeft = 0.f;

	bool bHasMovePoint = false;
	TArray<FVector> MovePath;
	bool bHasSkillPoint = false;
	FVector SkillPoint = FVector::ZeroVector;

	// 실행 상태
	TArray<FAttackStep> AttackQueue;
	bool bSkillStarted = false;
	bool bAttackPlaying = false;
	bool bHitDone = false;
	float AttackTime = 0.f;
	float AttackLength = 0.f;
	float EndDelay = 0.f;

	FText Notice;
	float NoticeUntil = 0.f;
};
