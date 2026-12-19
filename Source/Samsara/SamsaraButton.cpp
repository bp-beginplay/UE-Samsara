#include "SamsaraButton.h"

USamsaraButton::USamsaraButton()
{
	OnClicked.AddDynamic(this, &USamsaraButton::HandleClicked);
}

void USamsaraButton::SetHighlighted(bool bHighlighted)
{
	SetBackgroundColor(bHighlighted ? FLinearColor(1.f, 0.75f, 0.25f) : FLinearColor::White);
}

void USamsaraButton::HandleClicked()
{
	OnClickedWithPayload.ExecuteIfBound(Payload);
}
