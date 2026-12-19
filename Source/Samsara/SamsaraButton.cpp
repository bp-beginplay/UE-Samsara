#include "SamsaraButton.h"

USamsaraButton::USamsaraButton()
{
	OnClicked.AddDynamic(this, &USamsaraButton::HandleClicked);
	OnHovered.AddDynamic(this, &USamsaraButton::HandleHovered);
	OnUnhovered.AddDynamic(this, &USamsaraButton::HandleUnhovered);
}

void USamsaraButton::SetHighlighted(bool bHighlighted)
{
	SetBackgroundColor(bHighlighted ? FLinearColor(1.f, 0.75f, 0.25f) : FLinearColor::White);
}

void USamsaraButton::HandleClicked()
{
	OnClickedWithPayload.ExecuteIfBound(Payload);
}

void USamsaraButton::HandleHovered()
{
	OnHoveredWithPayload.ExecuteIfBound(Payload);
}

void USamsaraButton::HandleUnhovered()
{
	OnUnhoveredWithPayload.ExecuteIfBound(Payload);
}
