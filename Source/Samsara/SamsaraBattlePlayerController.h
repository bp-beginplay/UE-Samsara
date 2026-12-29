// Samsara - 전투 조작과 화면
// 턴 명령은 각자의 화면에서 만들고(선택, 이동 지점, 스킬 지점) 스페이스바를 누르면 서버로 보낸다. 실행과 판정은 서버가 한다.
//
// 턴 조작 (기획서):
//   숫자키로 유닛 지정 -> Q + 좌클릭으로 이동 지점 -> F/E/R/T + 좌클릭으로 스킬 지점 -> 스페이스바로 실행 -> 다음 턴
//   이동 지점을 정했으면 그 지점에서, 아니면 현재 위치에서 스킬 사거리를 잰다.
//   우클릭은 마지막 입력부터 하나씩 취소한다: 스킬 지점 -> 스킬 -> 이동 지점 -> 이동

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "SamsaraBattleTypes.h"
#include "SamsaraDeckTypes.h"
#include "SamsaraBattlePlayerController.generated.h"

class ACameraActor;
class ASamsaraBattleGameState;
class ASamsaraBattleUnit;
class ULineBatchComponent;
class UMaterialInterface;
class UPostProcessComponent;
class USamsaraBattleWidget;

UENUM(BlueprintType)
enum class ESamsaraTargeting : uint8
{
	None,
	Move,   // Q: 이동 지점을 고르는 중
	Skill,  // F/E/R/T: 스킬 지점을 고르는 중
};

/** 한 턴의 명령 */
USTRUCT()
struct FSamsaraTurnOrder
{
	GENERATED_BODY()

	UPROPERTY()
	int32 TurnNumber = 0;

	UPROPERTY()
	int32 UnitNumber = 0;

	UPROPERTY()
	bool bHasMovePoint = false;

	UPROPERTY()
	FVector MovePoint = FVector::ZeroVector;

	UPROPERTY()
	bool bHasSkillPoint = false;

	UPROPERTY()
	FVector SkillPoint = FVector::ZeroVector;
};

UCLASS()
class SAMSARA_API ASamsaraBattlePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ASamsaraBattlePlayerController();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PlayerTick(float DeltaSeconds) override;

	/** 조작하는 팀. 방을 연 플레이어가 0, 접속한 플레이어가 1, 그 밖은 -1 (서버가 정한다) */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Battle")
	int32 Team = INDEX_NONE;

	// --- 턴 조작 ---
	/** 지금 명령할 수 있는지. 혼자 실행하면(매칭이 없는 로비 PvP) 양쪽을 번갈아 조작한다 (임시) */
	UFUNCTION(BlueprintPure, Category = "Battle")
	bool CanCommand() const;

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

	/** 우클릭: 마지막 입력 하나를 취소한다. 취소할 것이 없으면 false */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	bool CancelLast();

	/** 스페이스바 */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	void ExecuteTurn();

	// --- 상태 (UI 표시용) ---
	UFUNCTION(BlueprintPure, Category = "Battle")
	ESamsaraTargeting GetTargeting() const { return Targeting; }

	UFUNCTION(BlueprintPure, Category = "Battle")
	ASamsaraBattleUnit* GetSelectedUnit() const { return SelectedUnit; }

	UFUNCTION(BlueprintPure, Category = "Battle")
	FText GetNotice() const;

	/** 이 화면의 로딩이 끝났는지 (상대는 아직일 수 있다) */
	bool IsBattleReady() const { return bBattleReady; }

	bool HasMovePoint() const { return bHasMovePoint; }
	bool HasSkillPoint() const { return bHasSkillPoint; }

	/** 마우스가 가리키는 바닥 위치. 유닛을 가리키면 그 유닛의 발밑 */
	bool GetPointUnderCursor(FVector& OutPoint) const;

	void ReturnToLobby();

	/** 서버가 명령을 거절한 이유 */
	UFUNCTION(Client, Reliable)
	void ClientShowNotice(const FText& Text);

	/** 덱이 비어 있어 전투를 할 수 없다 */
	UFUNCTION(Client, Reliable)
	void ClientReturnToLobby();

protected:
	virtual void SetupInputComponent() override;

	/** 턴이 바뀌었고 아직 첫 유닛을 자동으로 고르지 않았다 */
	bool bAutoSelectPending = false;

	/** 기본 카메라 (탑다운 뷰) */
	UPROPERTY(EditAnywhere, Category = "Camera")
	FVector TopDownLocation = FVector(0.f, 1060.f, 2910.f);

	UPROPERTY(EditAnywhere, Category = "Camera")
	FRotator TopDownRotation = FRotator(-70.f, -90.f, 0.f);

	UPROPERTY(EditAnywhere, Category = "Camera")
	float TopDownFOV = 60.f;

	/** 안 보이는 바닥을 어둡게 하는 포스트 프로세스 재질 */
	UPROPERTY(EditAnywhere, Category = "Vision")
	TSoftObjectPtr<UMaterialInterface> FogMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Materials/M_FogOfWar.M_FogOfWar")));

private:
	/** 로비에서 선택한 덱을 서버에 보낸다 */
	UFUNCTION(Server, Reliable)
	void ServerSubmitDeck(const TArray<FSamsaraDeckSlot>& DeckSlots);

	/** 이 화면의 로딩이 끝났다고 서버에 알린다 */
	UFUNCTION(Server, Reliable)
	void ServerBattleReady();

	UFUNCTION(Server, Reliable)
	void ServerExecuteTurn(const FSamsaraTurnOrder& Order);

	ASamsaraBattleGameState* GetBattle() const;
	void SetupLocal();
	void HandleClick();
	void ClearOrder();
	void ShowNotice(const FText& Text);
	/** 스킬 사거리를 재는 기준 위치 (이동 지점 또는 현재 위치) */
	FVector GetSkillOrigin() const;

	/** 유닛을 모두 불러오고 화면이 끊기지 않게 되면 준비된 것으로 본다 */
	void UpdateLoading(const ASamsaraBattleGameState& Battle, float DeltaSeconds);
	void UpdateVision(const ASamsaraBattleGameState& Battle);
	void UpdateView(const ASamsaraBattleGameState& Battle);
	void DrawIndicators(const ASamsaraBattleGameState& Battle);
	/** 고른 유닛이 이동할 수 있는 범위. 이동 지점을 고르는 동안만 보인다 */
	void ShowMoveArea();
	void DrawRing(const FVector& Center, float RingRadius, const FLinearColor& Color, float Thickness = 5.f);

	UPROPERTY(Transient)
	TObjectPtr<ACameraActor> TopDownCamera;

	UPROPERTY(Transient)
	TObjectPtr<ULineBatchComponent> Lines;

	/** 이동 가능 범위. 매 프레임 다시 계산하지 않도록 Lines 와 따로 둔다 */
	UPROPERTY(Transient)
	TObjectPtr<ULineBatchComponent> MoveArea;

	UPROPERTY(Transient)
	TObjectPtr<UPostProcessComponent> Fog;

	UPROPERTY(Transient)
	TObjectPtr<USamsaraBattleWidget> BattleWidget;

	UPROPERTY(Transient)
	TObjectPtr<ASamsaraBattleUnit> SelectedUnit;

	bool bBattleReady = false;
	float LoadedTime = 0.f;
	float SmoothTime = 0.f;

	ESamsaraTargeting Targeting = ESamsaraTargeting::None;
	int32 OrderTurn = 0;
	bool bHasMovePoint = false;
	TArray<FVector> MovePath;
	bool bHasSkillPoint = false;
	FVector SkillPoint = FVector::ZeroVector;

	FText Notice;
	float NoticeUntil = 0.f;
};
