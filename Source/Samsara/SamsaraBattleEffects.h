// Samsara - 전투 사운드와 이펙트 데이터
// 비워 둔 칸은 재생하지 않으므로, 에셋이 생기면 에디터에서 넣기만 하면 된다. 에셋: /Game/Data/DA_BattleEffects

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SamsaraBattleEffects.generated.h"

class UParticleSystem;
class USoundBase;

/** 캐릭터 1명의 사운드와 이펙트 */
USTRUCT(BlueprintType)
struct FSamsaraCharacterEffects
{
	GENERATED_BODY()

	// --- 목소리 ---
	/** 이동을 시작할 때의 대사 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voice")
	TSoftObjectPtr<USoundBase> MoveVoice;

	/** 자기 턴에 공격할 때의 대사 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voice")
	TSoftObjectPtr<USoundBase> AttackVoice;

	/** 지원과 반격으로 공격할 때의 기합 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voice")
	TSoftObjectPtr<USoundBase> EffortVoice;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voice")
	TSoftObjectPtr<USoundBase> PainVoice;

	/** 치명타를 맞았을 때 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voice")
	TSoftObjectPtr<USoundBase> HeavyPainVoice;

	/** 방어했을 때 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voice")
	TSoftObjectPtr<USoundBase> GuardVoice;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voice")
	TSoftObjectPtr<USoundBase> DeathVoice;

	// --- 공격 ---
	/** 무기를 휘두르거나 쏘는 소리 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	TSoftObjectPtr<USoundBase> AttackSound;

	/** 무기 궤적. 두 소켓 사이를 잇는다 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	TSoftObjectPtr<UParticleSystem> Trail;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	FName TrailStartSocket;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	FName TrailEndSocket;

	/** 발사 이펙트와 발사체가 나오는 소켓 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	FName MuzzleSocket;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	TSoftObjectPtr<UParticleSystem> Muzzle;

	/** 원거리 공격의 발사체 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	TSoftObjectPtr<UParticleSystem> Projectile;

	/** 이 캐릭터의 공격에 맞은 적에게 생기는 이펙트 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	TSoftObjectPtr<UParticleSystem> Impact;

	// --- 이동 ---
	/** 떠다니는 캐릭터는 끈다 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move")
	bool bFootsteps = true;
};

UCLASS(BlueprintType)
class SAMSARA_API USamsaraBattleEffects : public UDataAsset
{
	GENERATED_BODY()

public:
	/** DA_BattleEffects. 없으면 빈 기본값 */
	static const USamsaraBattleEffects& Get();

	/** 발이 땅에 닿을 때마다 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move")
	TObjectPtr<USoundBase> FootstepSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move")
	TObjectPtr<UParticleSystem> FootstepEffect;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move", meta = (ClampMin = 0))
	float FootstepVolume = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move", meta = (ClampMin = 0))
	float FootstepEffectScale = 1.5f;

	/** 걸음마다 옷이 스치는 소리 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move")
	TObjectPtr<USoundBase> ClothSound;

	/** 공격에 맞는 소리 (목소리와 따로) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	TObjectPtr<USoundBase> HitSound;

	/** 키는 DA_DeckConfig 의 캐릭터 Id */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	TMap<FName, FSamsaraCharacterEffects> Characters;
};
