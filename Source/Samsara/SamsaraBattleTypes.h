// Samsara - 전투 규칙 데이터와 계산
// 기획서에 정해지지 않은 수치는 USamsaraBattleConfig 에 임시 값으로 둔다. 에셋: /Game/Data/DA_BattleConfig

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SamsaraDeckTypes.h"
#include "SamsaraBattleTypes.generated.h"

/** 스킬 칸 (기획서: F 기본공격, E/R 일반스킬, T 궁극기) */
UENUM(BlueprintType)
enum class ESamsaraSkillSlot : uint8
{
	Basic     UMETA(DisplayName = "기본공격"),
	SkillE    UMETA(DisplayName = "일반스킬 1"),
	SkillR    UMETA(DisplayName = "일반스킬 2"),
	Ultimate  UMETA(DisplayName = "궁극기"),
};

/** 피격 반응 (기획서) */
UENUM(BlueprintType)
enum class ESamsaraReaction : uint8
{
	None     UMETA(DisplayName = "없음"),
	Evade    UMETA(DisplayName = "회피"),   // 데미지를 받지 않는다
	Guard    UMETA(DisplayName = "방어"),   // 방어력 2배
	Counter  UMETA(DisplayName = "반격"),   // 데미지를 받은 후 일반공격
};

/** 전투 수치 */
UCLASS(BlueprintType)
class SAMSARA_API USamsaraBattleConfig : public UDataAsset
{
	GENERATED_BODY()

public:
	/** 턴 제한 시간, 초 (임시) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turn")
	float TurnTimeLimit = 30.f;

	/** 선공을 정하는 동전이 도는 시간과, 멈춘 뒤 결과를 보여 주는 시간, 초 (임시) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turn", meta = (ClampMin = 0.1))
	float CoinSpinTime = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turn", meta = (ClampMin = 0))
	float CoinResultTime = 1.5f;

	/** 속도 1당 이동 거리, m (임시) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move")
	float MetersPerSpeed = 1.f;

	/** 유닛의 최대 시야 거리, m (임시) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vision", meta = (ClampMin = 0))
	float VisionRange = 15.f;

	/** 기본공격 사거리, m (임시): 원거리와 신기 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	float RangedAttackRange = 10.f;

	/** 기본공격 사거리, m (임시): 도검, 둔기, 방어구 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	float MeleeAttackRange = 2.f;

	/** 스킬 지점에서 이 거리(m) 안의 가장 가까운 적이 기본공격의 Target 이 된다 (임시) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	float BasicAttackPointRadius = 1.f;

	/** 피격 반응 확률 (임시). 확률이 높은 반응부터 판정한다 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reaction", meta = (ClampMin = 0, ClampMax = 1))
	float EvadeChance = 0.10f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reaction", meta = (ClampMin = 0, ClampMax = 1))
	float GuardChance = 0.20f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reaction", meta = (ClampMin = 0, ClampMax = 1))
	float CounterChance = 0.15f;

	/** 전투 보정 확률 (임시). 서로 독립적으로 판정한다 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Modifier", meta = (ClampMin = 0, ClampMax = 1))
	float CriticalChance = 0.20f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Modifier", meta = (ClampMin = 0, ClampMax = 1))
	float WeaknessChance = 0.20f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Modifier", meta = (ClampMin = 0, ClampMax = 1))
	float SupportChance = 0.20f;

	/** 기획서: 치명타는 최종 데미지 1.5배, 방어는 방어력 2배 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Modifier")
	float CriticalMultiplier = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reaction")
	float GuardDefenseMultiplier = 2.f;

	/** 기본공격 사거리, cm */
	float GetBasicAttackRange(ESamsaraWeaponType WeaponType) const;

	/** 기획서 속성 상성 배율. 속성이 미정이면 1 */
	static float GetElementMultiplier(ESamsaraElement Attacker, ESamsaraElement Target);

	/** 기본공격의 스킬 배율 (기획서: 1) */
	static constexpr float BasicAttackSkillMultiplier = 1.f;

	/**
	 * 데미지 = (공격력 x 스킬 배율 - 방어력) x 속성 배율 x 치명타 배율, 반올림.
	 * 약점이면 방어력 0, 방어 반응이면 방어력 2배. 결과가 0보다 작으면 0
	 */
	int32 CalcDamage(float Attack, float SkillMultiplier, float Defense, float ElementMultiplier, bool bCritical, bool bWeakness, bool bGuard) const;

	/** 확률이 높은 반응부터 차례로 판정한다. Roll 은 0~1 난수를 돌려주는 함수. bCanCounter 가 false 면(공격자가 사거리 밖) 반격은 건너뛴다 */
	ESamsaraReaction RollReaction(TFunctionRef<float()> Roll, bool bCanCounter) const;
};
