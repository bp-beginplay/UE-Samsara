// Samsara - 전투 상태 (서버가 정하고 모든 플레이어에게 복제된다)

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "SamsaraBattleTypes.h"
#include "SamsaraBattleGameState.generated.h"

class ASamsaraBattleUnit;

UENUM(BlueprintType)
enum class ESamsaraBattlePhase : uint8
{
	Waiting,    // 로딩: 상대 접속과 양쪽의 준비를 기다린다
	CoinToss,   // 동전을 던져 선공을 정한다 (결과는 CurrentTeam)
	Input,      // 행동 입력
	Executing,  // 이동과 스킬 실행
	Finished,   // 승패 결정 (Winner 가 -1 이면 상대의 연결이 끊긴 것)
};

UCLASS()
class SAMSARA_API ASamsaraBattleGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Battle")
	ESamsaraBattlePhase Phase = ESamsaraBattlePhase::Waiting;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Battle")
	int32 CurrentTeam = 0;

	/** 턴이 바뀔 때마다 1씩 늘어난다 */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Battle")
	int32 TurnNumber = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Battle")
	int32 Winner = INDEX_NONE;

	/** 입력 제한 시간이 끝나는 서버 시각 */
	UPROPERTY(Replicated)
	double TurnEndTime = 0.0;

	/** 동전을 던진 서버 시각 */
	UPROPERTY(Replicated)
	double CoinTossTime = 0.0;

	/** 실행 중 3인칭으로 보여 줄 유닛. 없으면 탑다운 뷰 */
	UPROPERTY(Replicated)
	TObjectPtr<ASamsaraBattleUnit> ViewedUnit;

	UPROPERTY(Replicated)
	TArray<TObjectPtr<ASamsaraBattleUnit>> Units;

	/** 아직 복제되지 않은 유닛은 빠진다 */
	UFUNCTION(BlueprintPure, Category = "Battle")
	TArray<ASamsaraBattleUnit*> GetUnits() const;

	UFUNCTION(BlueprintPure, Category = "Battle")
	float GetTimeLeft() const;

	/** 이 화면에 모든 유닛이 복제되어 모델까지 불러왔는지 */
	bool AreUnitsLoaded() const;

	ASamsaraBattleUnit* FindUnit(int32 Team, int32 Number) const;

	const USamsaraBattleConfig& GetConfig() const;

	/** 이동 지점까지의 최단 경로. 갈 수 없으면 false. bOutInRange 는 속도 한도 안인지.
	 *  벽 뒤에 숨은 적이 서 있는 자리는 알 수 없으므로 막지 않는다 (서버가 실행할 때 그 앞에서 멈춘다) */
	bool FindMovePath(const ASamsaraBattleUnit& Unit, const FVector& Point, TArray<FVector>& OutPath, bool& bOutInRange) const;

	/** 유닛이 이번 턴에 설 수 있는 바닥. OutTriangles 는 점 3개가 삼각형 하나, OutEdges 는 점 2개가 경계선 하나 */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	void BuildMoveArea(const ASamsaraBattleUnit* Unit, TArray<FVector>& OutTriangles, TArray<FVector>& OutEdges) const;
	float GetBasicRange(const ASamsaraBattleUnit& Unit) const;

protected:
	UPROPERTY(EditAnywhere, Category = "Battle")
	TSoftObjectPtr<USamsaraBattleConfig> ConfigAsset = TSoftObjectPtr<USamsaraBattleConfig>(FSoftObjectPath(TEXT("/Game/Data/DA_BattleConfig.DA_BattleConfig")));

private:
	UPROPERTY(Transient)
	mutable TObjectPtr<const USamsaraBattleConfig> Config;
};
