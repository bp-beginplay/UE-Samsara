// Samsara - 덱 편성 데이터
// 캐릭터/무기/시너지 기준은 기획 확정 전까지 DA_DeckConfig(에디터에서 수정 가능)에 임시 값으로 둔다.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Engine/DataTable.h"
#include "GameFramework/SaveGame.h"
#include "SamsaraDeckTypes.generated.h"

class USkeletalMesh;
class UAnimationAsset;
class UTexture2D;

/** 무기 종류 (기획서) */
UENUM(BlueprintType)
enum class ESamsaraWeaponType : uint8
{
	Blade     UMETA(DisplayName = "도검"),     // 창, 칼 같은 날붙이 무기
	Ranged    UMETA(DisplayName = "원거리"),   // 총, 화살, 수류탄 같은 투사체 무기
	Blunt     UMETA(DisplayName = "둔기"),     // 망치, 봉, 철퇴, 장갑 같이 무게를 실어 공격하는 무기
	Mystic    UMETA(DisplayName = "신기"),     // 오브, 지팡이 같은 마법 무기
	Armor     UMETA(DisplayName = "방어구"),   // 방패 같이 공격을 막는 무기
};

/** 캐릭터 속성 (기획서: 무 / 어둠, 빛 / 불, 물, 바람, 땅) */
UENUM(BlueprintType)
enum class ESamsaraElement : uint8
{
	Undecided UMETA(DisplayName = "미정"),     // 캐릭터별 속성이 기획에서 정해지기 전
	Neutral   UMETA(DisplayName = "무"),
	Dark      UMETA(DisplayName = "어둠"),
	Light     UMETA(DisplayName = "빛"),
	Fire      UMETA(DisplayName = "불"),
	Water     UMETA(DisplayName = "물"),
	Wind      UMETA(DisplayName = "바람"),
	Earth     UMETA(DisplayName = "땅"),
};

/** 캐릭터 스킬 1개 (내용은 기획 확정 후 채운다) */
USTRUCT(BlueprintType)
struct FSamsaraSkillDef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill", meta = (MultiLine = true))
	FText Description;
};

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

	/** 전투 애니메이션: 이동, 기본공격, 쓰러짐 (비어 있으면 대기 자세 유지 / 쓰러질 때는 사라짐) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle")
	TSoftObjectPtr<UAnimationAsset> MoveAnimation;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle")
	TSoftObjectPtr<UAnimationAsset> AttackAnimation;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle")
	TSoftObjectPtr<UAnimationAsset> DeathAnimation;

	/** 이 캐릭터가 장착할 수 있는 무기 종류 (캐릭터마다 하나) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	ESamsaraWeaponType WeaponType = ESamsaraWeaponType::Blade;

	/** 캐릭터 리스트 버튼에 쓰는 이미지 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	TSoftObjectPtr<UTexture2D> Icon;

	/** 구매창에 크게 보여 주는 전체 일러스트 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	TSoftObjectPtr<UTexture2D> Illustration;

	/** 캐릭터 설명 (덱 편성 왼쪽 패널) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character", meta = (MultiLine = true))
	FText Description;

	/** 속성. DT_Characters 표에서 채운다 (덱 설정에서는 편집하지 않는다) */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Character")
	ESamsaraElement Element = ESamsaraElement::Undecided;

	/** 스킬 목록. 비어 있으면 구매창에 임시 칸이 나온다 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	TArray<FSamsaraSkillDef> Skills;

	/** 스탯. DT_Characters 표에서 채운다 (덱 설정에서는 편집하지 않는다) */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Stats")
	int32 Health = 100;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Stats")
	int32 Attack = 10;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Stats")
	int32 Defense = 10;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Stats")
	int32 Speed = 10;

	/** 피격 반응 확률. DT_Characters 표에서 채운다 */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Reaction")
	float EvadeChance = 0.10f;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Reaction")
	float GuardChance = 0.20f;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Reaction")
	float CounterChance = 0.15f;

	/** 전투 보정 확률. DT_Characters 표에서 채운다 */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Modifier")
	float CriticalChance = 0.20f;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Modifier")
	float WeaknessChance = 0.20f;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Modifier")
	float SupportChance = 0.20f;

	/** 덱 칸에 보여 줄 특성(시너지) 아이콘 (임시) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	TSoftObjectPtr<UTexture2D> TraitIcon;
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

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	ESamsaraWeaponType Type = ESamsaraWeaponType::Blade;

	/** 가지고 있는 개수 (임시) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	int32 Count = 1;

	/** 장비 리스트 버튼에 쓰는 이미지 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	TSoftObjectPtr<UTexture2D> Icon;

	/** 무기 설명 (캐릭터 설명 패널의 장착 무기 칸) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (MultiLine = true))
	FText Description;

	/** 장착하면 캐릭터 스탯에 더해지는 값 (임시, 음수면 깎임) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	int32 BonusHealth = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	int32 BonusAttack = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	int32 BonusDefense = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	int32 BonusSpeed = 0;
};

/** 상점 상품 종류 (기획서 BM) */
UENUM(BlueprintType)
enum class ESamsaraShopCategory : uint8
{
	Character  UMETA(DisplayName = "캐릭터"),
	Weapon     UMETA(DisplayName = "무기"),
	Skin       UMETA(DisplayName = "스킨"),
	Accessory  UMETA(DisplayName = "액세서리"),
};

/** 구매 기간. 캐릭터·무기는 기간제(하루/주간/월간)와 영구제, 스킨·액세서리는 영구제만 */
UENUM(BlueprintType)
enum class ESamsaraRentalPeriod : uint8
{
	Day        UMETA(DisplayName = "하루"),   // 1일
	Week       UMETA(DisplayName = "주간"),   // 7일
	Month      UMETA(DisplayName = "월간"),   // 4주
	Permanent  UMETA(DisplayName = "영구"),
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

/**
 * 캐릭터 스탯 표의 한 줄. 표: /Game/Data/DT_Characters, 줄 이름 = 캐릭터 Id (예: Aurora).
 * 게임은 덱 설정을 불러올 때 이 표에서 캐릭터 스탯과 속성을 채운다. 표에 없는 캐릭터는 기본값(체력 100, 나머지 10, 속성 미정)이다.
 */
USTRUCT(BlueprintType)
struct FSamsaraCharacterStatRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	int32 Health = 100;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	int32 Attack = 10;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	int32 Defense = 10;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	int32 Speed = 10;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	ESamsaraElement Element = ESamsaraElement::Undecided;

	/** 피격 반응 확률 0~1 (임시). 확률이 높은 반응부터 판정한다 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reaction", meta = (ClampMin = 0, ClampMax = 1))
	float EvadeChance = 0.10f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reaction", meta = (ClampMin = 0, ClampMax = 1))
	float GuardChance = 0.20f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reaction", meta = (ClampMin = 0, ClampMax = 1))
	float CounterChance = 0.15f;

	/** 전투 보정 확률 0~1 (임시). 이 캐릭터가 공격할 때 서로 독립적으로 판정한다 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Modifier", meta = (ClampMin = 0, ClampMax = 1))
	float CriticalChance = 0.20f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Modifier", meta = (ClampMin = 0, ClampMax = 1))
	float WeaknessChance = 0.20f;

	/** 이 캐릭터가 공격할 때 사거리 안의 아군이 먼저 기본공격을 할 확률 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Modifier", meta = (ClampMin = 0, ClampMax = 1))
	float SupportChance = 0.20f;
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

	/** 캐릭터 스탯 표 (FSamsaraCharacterStatRow). 캐릭터의 스탯과 속성은 여기서만 편집한다 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck", meta = (RequiredAssetDataTags = "RowStructure=/Script/Samsara.SamsaraCharacterStatRow"))
	TObjectPtr<UDataTable> CharacterStats;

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

	/** 덱 칸의 빼기(X) 버튼 이미지 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSoftObjectPtr<UTexture2D> RemoveIcon;

	// --- 상점 (BM). 재화와 가격은 모두 임시 ---
	/** 처음 실행할 때 가진 골드 (임시) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	int32 StartingGold = 10000;

	/** 캐릭터 가격: 하루 / 주간 / 월간 / 영구 (임시) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	TArray<int32> CharacterPrices = { 100, 500, 1500, 5000 };

	/** 무기 가격: 하루 / 주간 / 월간 / 영구 (임시) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	TArray<int32> WeaponPrices = { 50, 250, 750, 2500 };

	/** 스킨·액세서리는 영구제만 (임시 가격) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	int32 SkinPrice = 3000;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	int32 AccessoryPrice = 1000;

	/** 가격. 팔지 않는 기간이면 -1 */
	int32 GetPrice(ESamsaraShopCategory Category, ESamsaraRentalPeriod Period) const;

	const FSamsaraCharacterDef* FindCharacter(FName Id) const;
	const FSamsaraWeaponDef* FindWeapon(FName Id) const;
	ESamsaraSynergyTier GetTier(int32 Count) const;

	/** 캐릭터가 그 무기를 장착할 수 있는지 */
	static bool CanEquip(const FSamsaraCharacterDef& Character, const FSamsaraWeaponDef& Weapon);
	static FText GetWeaponTypeName(ESamsaraWeaponType Type);

	/** 한 덱 안에서 그 무기를 장착한 칸 수 (ExceptSlot 칸은 빼고 센다) */
	static int32 CountEquipped(const struct FSamsaraDeck& Deck, FName WeaponId, int32 ExceptSlot = INDEX_NONE);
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

/** 상점 저장: 골드와 산 상품의 만료 시각 (영구는 FDateTime::MaxValue) */
UCLASS()
class SAMSARA_API USamsaraShopSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY(SaveGame)
	int32 Gold = 0;

	/** 키: "Character.Aurora", "Weapon.Blade1" 처럼 종류.Id (UTC 기준) */
	UPROPERTY(SaveGame)
	TMap<FName, FDateTime> OwnedUntil;
};
