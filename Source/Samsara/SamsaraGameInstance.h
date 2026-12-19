// Samsara - 게임 전체에서 유지되는 상태 (선택한 덱 등)

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "SamsaraGameInstance.generated.h"

/** 덱에 편성된 캐릭터 1명. 캐릭터 데이터가 기획되기 전까지는 플레이스홀더로 쓴다. */
USTRUCT(BlueprintType)
struct FSamsaraDeckCharacter
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deck")
	FText DisplayName;

	/** 로비에서 플레이스홀더 모형을 구분하기 위한 색 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deck")
	FLinearColor PlaceholderColor = FLinearColor::White;
};

UCLASS()
class SAMSARA_API USamsaraGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	/** 기획서: 플레이어당 최대 6명 */
	static constexpr int32 MaxDeckSize = 6;

	virtual void Init() override;

	/** 로비 맵에 표시되는, 현재 선택한 덱 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deck")
	TArray<FSamsaraDeckCharacter> SelectedDeck;

	/** 로비 맵 경로. 전용 로비 맵이 생기면 여기만 바꾸면 된다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flow")
	FString LobbyMap = TEXT("/Game/Maps/L_Lobby");

	/** 로딩화면에서 로비로 이동 */
	UFUNCTION(BlueprintCallable, Category = "Flow")
	void OpenLobby();
};
