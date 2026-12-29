// Samsara - 캐릭터 애니메이션 블루프린트의 부모 클래스
// 애니메이션 블루프린트: /Game/Animation/ABP_SamsaraCharacter (스켈레톤에 묶이지 않은 템플릿이라 모든 캐릭터가 함께 쓴다)
// 재생할 애니메이션은 캐릭터마다 DA_DeckConfig 의 값으로 채운다. 그래프의 흐름은 ABP 에서 편집한다.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "SamsaraUnitAnimInstance.generated.h"

struct FSamsaraCharacterDef;
class USkeletalMeshComponent;

/** 기본 자세. ABP 의 Blend Poses by int 가 이 순서로 고른다 */
UENUM(BlueprintType)
enum class ESamsaraUnitPose : uint8
{
	Idle  UMETA(DisplayName = "대기"),
	Move  UMETA(DisplayName = "이동"),
	Dead  UMETA(DisplayName = "쓰러짐"),
};

UCLASS()
class SAMSARA_API USamsaraUnitAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	/** 공격처럼 한 번 재생하는 애니메이션이 지나가는 슬롯 */
	static const FName ActionSlot;

	/** 애니메이션 블루프린트 경로 */
	static const TCHAR* BlueprintPath;

	/** Mesh 에 애니메이션 블루프린트를 입히고 캐릭터의 애니메이션을 채운다. 메시를 먼저 입힌 뒤 부른다 */
	static USamsaraUnitAnimInstance* Apply(USkeletalMeshComponent* Mesh, const FSamsaraCharacterDef& Character);

	void SetPose(ESamsaraUnitPose NewPose);

	/** 공격 애니메이션을 처음부터 한 번 재생한다. 재생 길이를 돌려준다 (없으면 0) */
	float PlayAttack();

	UPROPERTY(BlueprintReadOnly, Category = "Samsara")
	TObjectPtr<UAnimSequenceBase> IdleAnimation;

	UPROPERTY(BlueprintReadOnly, Category = "Samsara")
	TObjectPtr<UAnimSequenceBase> MoveAnimation;

	UPROPERTY(BlueprintReadOnly, Category = "Samsara")
	TObjectPtr<UAnimSequenceBase> AttackAnimation;

	UPROPERTY(BlueprintReadOnly, Category = "Samsara")
	TObjectPtr<UAnimSequenceBase> DeathAnimation;

	UPROPERTY(BlueprintReadOnly, Category = "Samsara")
	ESamsaraUnitPose Pose = ESamsaraUnitPose::Idle;

	/** Pose 를 숫자로: 0 대기, 1 이동, 2 쓰러짐 */
	UPROPERTY(BlueprintReadOnly, Category = "Samsara")
	int32 PoseIndex = 0;
};
