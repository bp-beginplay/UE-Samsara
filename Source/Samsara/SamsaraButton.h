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

	int32 Payload = INDEX_NONE;
	FSamsaraButtonClicked OnClickedWithPayload;
	/** 마우스를 올렸을 때 / 내렸을 때 (Payload 전달) */
	FSamsaraButtonClicked OnHoveredWithPayload;
	FSamsaraButtonClicked OnUnhoveredWithPayload;

	/** 선택 상태 표시 (배경색) */
	void SetHighlighted(bool bHighlighted);

private:
	UFUNCTION()
	void HandleClicked();
	UFUNCTION()
	void HandleHovered();
	UFUNCTION()
	void HandleUnhovered();
};
