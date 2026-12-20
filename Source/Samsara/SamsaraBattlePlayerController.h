// Samsara - 전투 입력: 숫자키 1~6, Q, F/E/R/T, 좌클릭, 스페이스바

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "SamsaraBattlePlayerController.generated.h"

class ASamsaraBattleGameMode;

UCLASS()
class SAMSARA_API ASamsaraBattlePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	/** 마우스가 가리키는 바닥 위치. 유닛을 가리키면 그 유닛의 발밑 */
	bool GetPointUnderCursor(FVector& OutPoint) const;

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

private:
	ASamsaraBattleGameMode* GetBattle() const;
	void HandleClick();
};
