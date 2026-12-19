// Samsara - 로비 맵에 서 있는 덱 캐릭터 (캐릭터 메시 + 대기 애니메이션)

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SamsaraDeckTypes.h"
#include "SamsaraLobbyCharacter.generated.h"

class USkeletalMeshComponent;

UCLASS()
class SAMSARA_API ASamsaraLobbyCharacter : public AActor
{
	GENERATED_BODY()

public:
	ASamsaraLobbyCharacter();

	/** 캐릭터 정의로 메시와 대기 애니메이션을 지정한다 */
	void ApplyCharacter(const FSamsaraCharacterDef& Character);

protected:
	UPROPERTY(VisibleAnywhere, Category = "Lobby")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Lobby")
	TObjectPtr<USkeletalMeshComponent> Mesh;
};
