// Samsara - 눌렸을 때 자기 번호(Payload)를 알려주는 버튼. 목록 UI용.

#pragma once

#include "CoreMinimal.h"
#include "Components/Button.h"
#include "SamsaraButton.generated.h"

DECLARE_DELEGATE_OneParam(FSamsaraButtonClicked, int32 /*Payload*/);

UCLASS()
class SAMSARA_API USamsaraButton : public UButton
{
	GENERATED_BODY()

public:
	USamsaraButton();

	/** 눌렸을 때 알려 주는 번호 (위젯 블루프린트에서도 보이고 저장된다) */
	UPROPERTY(EditAnywhere, Category = "Samsara")
	int32 Payload = INDEX_NONE;
	FSamsaraButtonClicked OnClickedWithPayload;

	/** 선택 상태 표시 (배경색) */
	void SetHighlighted(bool bHighlighted);

	/** 마우스로만 누르게 한다. 누른 뒤에도 키 입력이 게임으로 간다. 화면에 그려지기 전에 불러야 한다 */
	void DisableKeyboardFocus() { InitIsFocusable(false); }

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UFUNCTION()
	void HandleClicked();
};
