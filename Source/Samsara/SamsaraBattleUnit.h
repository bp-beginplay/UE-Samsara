// Samsara - 전투 맵의 유닛 1명
// 서버가 움직이고 판정하며, 이동/애니메이션/글은 모든 화면에서 똑같이 재생한다.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SamsaraBattleEffects.h"
#include "SamsaraDeckTypes.h"
#include "SamsaraBattleUnit.generated.h"

class UAudioComponent;
class UCameraComponent;
class UCapsuleComponent;
class UParticleSystemComponent;
class USkeletalMeshComponent;
class USpringArmComponent;
class USamsaraVisionComponent;
enum class ESamsaraUnitPose : uint8;

UCLASS()
class SAMSARA_API ASamsaraBattleUnit : public AActor
{
	GENERATED_BODY()

public:
	ASamsaraBattleUnit();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void BecomeViewTarget(APlayerController* PC) override;

	// --- 서버에서만 부른다 ---

	/** 캐릭터 정의와 장착 무기로 스탯과 모델을 정한다 */
	void Setup(const FSamsaraCharacterDef& InCharacter, const FSamsaraWeaponDef* Weapon, int32 InTeam, int32 InNumber);

	/** 최대 시야 거리, cm */
	void SetSightRange(float Range);

	/** 경로를 따라 걷는다 */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastStartMove(const TArray<FVector>& InPath);

	/** AimPoint(발밑 높이)로 공격하는 모습을 재생하고 길이(초)를 돌려준다. bSpeak 면 기합 대신 대사를 한다 */
	float PlayAttack(const FVector& AimPoint, bool bSpeak);

	/** 이 유닛의 공격이 Target 에 맞은 순간의 이펙트와 소리 */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastImpact(ASamsaraBattleUnit* Target, bool bGuard, bool bCritical);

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

	/** 장착 무기 (없으면 None) */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Battle")
	FName WeaponId;

	const FSamsaraCharacterDef& GetCharacter() const { return Character; }

	static constexpr float Radius = 45.f;
	static constexpr float HalfHeight = 95.f;

	/** 공격 애니메이션에서 쏘는 순간과 맞는 순간 (길이에 대한 비율) */
	static constexpr float LaunchTime = 0.1f;
	static constexpr float HitTime = 0.4f;

private:
	UFUNCTION(NetMulticast, Reliable)
	void MulticastPlayAttack(FVector Location, float Yaw, FVector AimPoint, bool bSpeak);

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
	/** 애니메이션 블루프린트(ABP_SamsaraCharacter)에 대기 / 이동 / 쓰러짐 자세를 알린다 */
	void SetPose(ESamsaraUnitPose Pose);
	class USamsaraUnitAnimInstance* GetAnim() const;

	// --- 사운드와 이펙트. 이 화면에서 안 보이는 유닛의 것은 재생하지 않는다 ---
	void PlayVoice(const TSoftObjectPtr<USoundBase>& Voice);
	void PlaySound(USoundBase* Sound, float Volume = 1.f) const;
	void PlayHit(const FSamsaraCharacterEffects& Attacker, const FVector& From, bool bGuard, bool bCritical);
	void TickAttackEffects(float DeltaSeconds);
	void TickFootsteps();
	void StopAttackEffects();
	FVector GetSocketOrChest(FName Socket) const;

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

	/** 화면이 이 유닛으로 막 바뀐 뒤 카메라가 회전을 바로 따라가는 남은 시간, 초 */
	float CameraSnapTime = 0.f;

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

	/** CharacterId 로 DA_BattleEffects 에서 찾은 사운드와 이펙트 */
	UPROPERTY(Transient)
	FSamsaraCharacterEffects Effects;

	/** 재생할 때 멈칫하지 않도록 미리 읽어 둔 에셋 */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UObject>> LoadedEffects;

	/** 한 유닛은 한 번에 한마디만 한다 */
	UPROPERTY(VisibleAnywhere, Category = "Battle")
	TObjectPtr<UAudioComponent> VoiceAudio;

	UPROPERTY(Transient)
	TObjectPtr<UParticleSystemComponent> TrailEffect;

	UPROPERTY(Transient)
	TObjectPtr<UParticleSystemComponent> ProjectileEffect;

	/** 재생 중인 공격. AttackLength 가 0 이면 없음 */
	float AttackTime = 0.f;
	float AttackLength = 0.f;
	bool bLaunched = false;
	FVector AttackPoint = FVector::ZeroVector;
	FVector ProjectileStart = FVector::ZeroVector;

	/** 발마다 마지막 걸음 뒤로 가장 높았던 높이와 직전 높이 */
	float FootPeak[2] = {};
	float FootHeight[2] = {};

	TArray<FVector> Path;
	int32 PathIndex = 0;

	FText Popup;
	float PopupUntil = 0.f;
};
