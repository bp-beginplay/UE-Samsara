// Samsara - 덱 편성 데이터
// 캐릭터/무기/시너지 기준은 기획 확정 전까지 DA_DeckConfig(에디터에서 수정 가능)에 임시 값으로 둔다.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameFramework/SaveGame.h"
#include "SamsaraDeckTypes.generated.h"

class USkeletalMesh;
class UAnimationAsset;

/** 편성 가능한 캐릭터 1종 */
USTRUCT(BlueprintType)
struct FSamsaraCharacterDef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	FText DisplayName;

	/** 기획서: 캐릭터마다 특성 1개(임시) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	FText Trait;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	TSoftObjectPtr<USkeletalMesh> Mesh;

	/** 로비에서 재생할 대기 애니메이션 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	TSoftObjectPtr<UAnimationAsset> IdleAnimation;
};

/** 장착 가능한 무기 1종 */
USTRUCT(BlueprintType)
struct FSamsaraWeaponDef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FText DisplayName;
};

/** 시너지 단계 (롤토체스처럼 동, 은, 금) */
UENUM(BlueprintType)
enum class ESamsaraSynergyTier : uint8
{
	None,
	Bronze,
	Silver,
	Gold,
};

/** 덱 편성 기준 데이터. 에셋: /Game/Data/DA_DeckConfig */
UCLASS(BlueprintType)
class SAMSARA_API USamsaraDeckConfig : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck")
	TArray<FSamsaraCharacterDef> Characters;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck")
	TArray<FSamsaraWeaponDef> Weapons;

	/** 같은 특성 캐릭터가 이 수 이상이면 동 / 은 / 금 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Synergy")
	int32 BronzeCount = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Synergy")
	int32 SilverCount = 4;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Synergy")
	int32 GoldCount = 6;

	/** 한 덱에 같은 캐릭터를 여러 번 넣을 수 있는지 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck")
	bool bAllowDuplicateCharacters = false;

	const FSamsaraCharacterDef* FindCharacter(FName Id) const;
	const FSamsaraWeaponDef* FindWeapon(FName Id) const;
	ESamsaraSynergyTier GetTier(int32 Count) const;
};

/** 덱의 한 칸: 캐릭터 + 장착 무기 */
USTRUCT(BlueprintType)
struct FSamsaraDeckSlot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Deck")
	FName CharacterId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Deck")
	FName WeaponId;

	bool IsEmpty() const { return CharacterId.IsNone(); }
};

USTRUCT(BlueprintType)
struct FSamsaraDeck
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Deck")
	FText Name;

	/** 항상 MaxDeckSize(6) 칸 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Deck")
	TArray<FSamsaraDeckSlot> Slots;
};

/** 덱 목록 저장 */
UCLASS()
class SAMSARA_API USamsaraDeckSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY(SaveGame)
	TArray<FSamsaraDeck> Decks;

	UPROPERTY(SaveGame)
	int32 SelectedDeckIndex = 0;
};
