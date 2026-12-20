// Samsara - 전투 맵의 유닛 1명

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SamsaraDeckTypes.h"
#include "SamsaraBattleUnit.generated.h"

class UCameraComponent;
class UCapsuleComponent;
class USkeletalMeshComponent;
class USpringArmComponent;

UCLASS()
class SAMSARA_API ASamsaraBattleUnit : public AActor
{
	GENERATED_BODY()

public:
	ASamsaraBattleUnit();
	virtual void Tick(float DeltaSeconds) override;

	/** 캐릭터 정의와 장착 무기로 스탯과 모델을 정한다 */
	void Setup(const FSamsaraCharacterDef& InCharacter, const FSamsaraWeaponDef* Weapon, int32 InTeam, int32 InNumber);

	/** 경로를 따라 걷는다 */
	void StartMove(const TArray<FVector>& InPath);
	bool IsMoving() const { return PathIndex < Path.Num(); }

	/** 공격 애니메이션을 재생하고 길이(초)를 돌려준다 */
	float PlayAttack();
	void PlayIdle();
	void FaceTo(const FVector& Location);

	void ApplyDamage(int32 Damage);

	UFUNCTION(BlueprintPure, Category = "Battle")
	bool IsAlive() const { return Health > 0; }

	/** 발밑 위치 */
	FVector GetFootLocation() const { return GetActorLocation(); }

	/** 머리 위에 잠깐 띄우는 글 (데미지, 회피 등) */
	void ShowPopup(const FText& Text);
	FText GetPopup() const;

	UPROPERTY(BlueprintReadOnly, Category = "Battle")
	int32 Team = 0;

	/** 명령할 때 누르는 숫자키 (1~6) */
	UPROPERTY(BlueprintReadOnly, Category = "Battle")
	int32 Number = 1;

	UPROPERTY(BlueprintReadOnly, Category = "Battle")
	int32 Health = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Battle")
	int32 MaxHealth = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Battle")
	int32 Attack = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Battle")
	int32 Defense = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Battle")
	int32 Speed = 0;

	const FSamsaraCharacterDef& GetCharacter() const { return Character; }

	static constexpr float Radius = 45.f;
	static constexpr float HalfHeight = 95.f;

private:
	void PlayLoop(const TSoftObjectPtr<UAnimationAsset>& Animation);

	UPROPERTY(VisibleAnywhere, Category = "Battle")
	TObjectPtr<USceneComponent> Root;

	/** 마우스로 유닛을 집기 위한 충돌 */
	UPROPERTY(VisibleAnywhere, Category = "Battle")
	TObjectPtr<UCapsuleComponent> Capsule;

	UPROPERTY(VisibleAnywhere, Category = "Battle")
	TObjectPtr<USkeletalMeshComponent> Mesh;

	/** 행동을 실행할 때 쓰는 3인칭 카메라 */
	UPROPERTY(VisibleAnywhere, Category = "Battle")
	TObjectPtr<USpringArmComponent> CameraArm;

	UPROPERTY(VisibleAnywhere, Category = "Battle")
	TObjectPtr<UCameraComponent> Camera;

	/** 걷는 속도, cm/s (연출용) */
	UPROPERTY(EditAnywhere, Category = "Battle")
	float WalkSpeed = 500.f;

	UPROPERTY(Transient)
	FSamsaraCharacterDef Character;

	TArray<FVector> Path;
	int32 PathIndex = 0;

	FText Popup;
	float PopupUntil = 0.f;
};
