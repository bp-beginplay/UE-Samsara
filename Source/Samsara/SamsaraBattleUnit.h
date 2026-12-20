// Samsara - 전투 맵의 유닛 1명
// 서버가 움직이고 판정하며, 이동/애니메이션/글은 모든 화면에서 똑같이 재생한다.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SamsaraDeckTypes.h"
#include "SamsaraBattleUnit.generated.h"

class UCameraComponent;
class UCapsuleComponent;
class USkeletalMeshComponent;
class USpringArmComponent;
class USamsaraVisionComponent;

UCLASS()
class SAMSARA_API ASamsaraBattleUnit : public AActor
{
	GENERATED_BODY()

public:
	ASamsaraBattleUnit();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;

	// --- 서버에서만 부른다 ---

	/** 캐릭터 정의와 장착 무기로 스탯과 모델을 정한다 */
	void Setup(const FSamsaraCharacterDef& InCharacter, const FSamsaraWeaponDef* Weapon, int32 InTeam, int32 InNumber);

	/** 최대 시야 거리, cm */
	void SetSightRange(float Range);

	/** 경로를 따라 걷는다 */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastStartMove(const TArray<FVector>& InPath);

	/** 공격 애니메이션을 재생하고 길이(초)를 돌려준다 */
	float PlayAttack();
	void PlayIdle();

	void ApplyDamage(int32 Damage);

	/** 머리 위에 잠깐 띄우는 글 (데미지, 회피 등) */
	void ShowPopup(const FText& Text) { MulticastPopup(Text); }

	// --- 어디서나 ---
	bool IsMoving() const { return PathIndex < Path.Num(); }
	void FaceTo(const FVector& Location);

	UFUNCTION(BlueprintPure, Category = "Battle")
	bool IsAlive() const { return Health > 0; }

	/** 이 화면에서 보이는지 (벽 뒤의 적은 보이지 않는다) */
	UFUNCTION(BlueprintPure, Category = "Battle")
	bool IsSeen() const;

	const USamsaraVisionComponent* GetVision() const { return Vision; }

	/** 발밑 위치 */
	FVector GetFootLocation() const { return GetActorLocation(); }

	FText GetPopup() const;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Battle")
	int32 Team = 0;

	/** 명령할 때 누르는 숫자키 (1~6) */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Battle")
	int32 Number = 1;

	UPROPERTY(ReplicatedUsing = OnRep_Health, BlueprintReadOnly, Category = "Battle")
	int32 Health = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Battle")
	int32 MaxHealth = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Battle")
	int32 Attack = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Battle")
	int32 Defense = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Battle")
	int32 Speed = 0;

	const FSamsaraCharacterDef& GetCharacter() const { return Character; }

	static constexpr float Radius = 45.f;
	static constexpr float HalfHeight = 95.f;

private:
	UFUNCTION(NetMulticast, Reliable)
	void MulticastPlayAttack(FVector Location, float Yaw);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastPlayIdle();

	UFUNCTION(NetMulticast, Reliable)
	void MulticastPopup(const FText& Text);

	UFUNCTION()
	void OnRep_CharacterId();

	UFUNCTION()
	void OnRep_Health(int32 OldHealth);

	/** Character 로 모델을 입힌다 */
	void ApplyCharacter();
	void PlayDeath();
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

	UPROPERTY(VisibleAnywhere, Category = "Battle")
	TObjectPtr<USamsaraVisionComponent> Vision;

	/** 걷는 속도, cm/s (연출용) */
	UPROPERTY(EditAnywhere, Category = "Battle")
	float WalkSpeed = 500.f;

	UPROPERTY(ReplicatedUsing = OnRep_CharacterId)
	FName CharacterId;

	/** CharacterId 로 DA_DeckConfig 에서 찾은 정의 */
	UPROPERTY(Transient)
	FSamsaraCharacterDef Character;

	TArray<FVector> Path;
	int32 PathIndex = 0;

	FText Popup;
	float PopupUntil = 0.f;
};
