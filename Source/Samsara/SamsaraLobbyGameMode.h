// Samsara - 로비 게임 모드
// 기획서: 로비 맵에 선택한 덱의 캐릭터가 나오고, 덱 편성 / PvP / 게임종료 버튼이 있다.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SamsaraLobbyGameMode.generated.h"

class ASamsaraLobbyCharacter;
class USamsaraLobbyWidget;

UCLASS()
class SAMSARA_API ASamsaraLobbyGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASamsaraLobbyGameMode();

	/** 캐릭터 줄의 가운데 위치 (지면 높이는 아래로 트레이스해서 맞춘다) */
	UPROPERTY(EditAnywhere, Category = "Lobby")
	FVector LineupCenter = FVector(0.f, 0.f, 0.f);

	/** 캐릭터 사이 간격 (cm) */
	UPROPERTY(EditAnywhere, Category = "Lobby")
	float LineupSpacing = 120.f;

	/** 캐릭터 줄을 바라보는 카메라 위치/회전. 버튼이 오른쪽에 있어 캐릭터는 화면 왼쪽에 오도록 둔다. */
	UPROPERTY(EditAnywhere, Category = "Lobby")
	FVector CameraLocation = FVector(-780.f, 120.f, 180.f);

	UPROPERTY(EditAnywhere, Category = "Lobby")
	FRotator CameraRotation = FRotator(-6.f, 0.f, 0.f);

	UPROPERTY(VisibleInstanceOnly, Transient, Category = "Lobby")
	TArray<TObjectPtr<ASamsaraLobbyCharacter>> SpawnedCharacters;

	/** 선택한 덱의 캐릭터를 다시 세운다 */
	void RefreshLineup();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	FDelegateHandle DecksChangedHandle;
	void SetupCameraAndUI();
	float FindGroundZ(const FVector& Location) const;

	UPROPERTY(Transient)
	TObjectPtr<USamsaraLobbyWidget> LobbyWidget;
};
