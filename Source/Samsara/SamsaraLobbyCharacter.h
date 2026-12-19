// Samsara - 로비 맵에 서 있는 덱 캐릭터
// 캐릭터 모델이 아직 없으므로 몸통(원기둥) + 머리(구) 플레이스홀더 모형으로 표시한다.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SamsaraGameInstance.h"
#include "SamsaraLobbyCharacter.generated.h"

class UStaticMeshComponent;

UCLASS()
class SAMSARA_API ASamsaraLobbyCharacter : public AActor
{
	GENERATED_BODY()

public:
	ASamsaraLobbyCharacter();

	/** 덱 캐릭터 정보로 모형을 꾸민다 */
	void ApplyDeckCharacter(const FSamsaraDeckCharacter& Character);

	/** 로딩화면에서 미리 불러올 에셋 */
	static void GetPreloadAssets(TArray<FSoftObjectPath>& OutAssets);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Lobby")
	FSamsaraDeckCharacter DeckCharacter;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Lobby")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Lobby")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, Category = "Lobby")
	TObjectPtr<UStaticMeshComponent> Head;
};
