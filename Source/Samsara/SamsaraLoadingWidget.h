// Samsara - 로딩화면 UI
// 기획서: 게임을 시작할 준비가 끝나면 게임시작 버튼이 활성화되고, 누르면 로비로 이동한다.

#pragma once

#include "CoreMinimal.h"
#include "SamsaraUserWidget.h"
#include "SamsaraLoadingWidget.generated.h"

class UButton;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSamsaraStartGameClicked);

UCLASS()
class SAMSARA_API USamsaraLoadingWidget : public USamsaraUserWidget
{
	GENERATED_BODY()

public:
	/** 준비 완료 여부. true 가 되면 게임시작 버튼이 활성화된다. */
	UFUNCTION(BlueprintCallable, Category = "Loading")
	void SetReady(bool bInReady);

	/** 준비 진행률 0~1 */
	UFUNCTION(BlueprintCallable, Category = "Loading")
	void SetProgress(float Progress);

	UPROPERTY(BlueprintAssignable, Category = "Loading")
	FSamsaraStartGameClicked OnStartGameClicked;

protected:
	virtual void BuildLayout() override;
	virtual void BindLayout() override;

private:

	UFUNCTION()
	void HandleStartClicked();

	UPROPERTY(Transient)
	TObjectPtr<UButton> StartButton;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StatusText;

	bool bReady = false;
};
