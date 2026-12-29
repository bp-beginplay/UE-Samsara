#include "SamsaraButton.h"

USamsaraButton::USamsaraButton()
{
}

TSharedRef<SWidget> USamsaraButton::RebuildWidget()
{
	// 위젯 블루프린트에서 복제된 버튼도 연결되도록 그릴 때 연결한다 (중복 연결은 막힌다)
	OnClicked.AddUniqueDynamic(this, &USamsaraButton::HandleClicked);
	return Super::RebuildWidget();
}

void USamsaraButton::SetHighlighted(bool bHighlighted)
{
	SetBackgroundColor(bHighlighted ? FLinearColor(1.f, 0.75f, 0.25f) : FLinearColor::White);
}

void USamsaraButton::HandleClicked()
{
	OnClickedWithPayload.ExecuteIfBound(Payload);
}
