// Samsara - 로딩화면 게임 모드
// 로비에 필요한 에셋(로비 맵, 캐릭터 모형)을 미리 비동기로 불러오고, 끝나면 게임시작 버튼을 활성화한다.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SamsaraLoadingGameMode.generated.h"

class USamsaraLoadingWidget;
struct FStreamableHandle;

UCLASS()
class SAMSARA_API ASamsaraLoadingGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASamsaraLoadingGameMode();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void StartPreload();
	void UpdateProgress();
	void HandlePreloadFinished();

	UFUNCTION()
	void HandleStartGame();

	UPROPERTY(Transient)
	TObjectPtr<USamsaraLoadingWidget> LoadingWidget;

	TSharedPtr<FStreamableHandle> PreloadHandle;
	FTimerHandle ProgressTimer;
};
