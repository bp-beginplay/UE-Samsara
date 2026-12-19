#include "SamsaraUIStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/TextBlock.h"

namespace SamsaraUI
{
	UTextBlock* MakeText(UWidgetTree* Tree, const FText& Text, int32 Size, bool bBold, const FLinearColor& Color)
	{
		UTextBlock* Block = Tree->ConstructWidget<UTextBlock>();
		Block->SetText(Text);

		// UMG 기본 폰트(Roboto + 한글 대체 글꼴)를 그대로 두고 크기와 굵기만 바꾼다.
		FSlateFontInfo FontInfo = Block->GetFont();
		FontInfo.Size = Size;
		FontInfo.TypefaceFontName = bBold ? FName(TEXT("Bold")) : FName(TEXT("Regular"));
		Block->SetFont(FontInfo);

		Block->SetColorAndOpacity(FSlateColor(Color));
		Block->SetJustification(ETextJustify::Center);
		return Block;
	}

	UButton* MakeButton(UWidgetTree* Tree, const FText& Label, int32 FontSize, UTextBlock** OutLabel, TSubclassOf<UButton> ButtonClass)
	{
		UButton* Button = Tree->ConstructWidget<UButton>(ButtonClass ? ButtonClass : TSubclassOf<UButton>(UButton::StaticClass()));

		UTextBlock* LabelBlock = MakeText(Tree, Label, FontSize, true, FLinearColor(0.05f, 0.05f, 0.07f));
		if (UButtonSlot* ButtonSlot = Cast<UButtonSlot>(Button->AddChild(LabelBlock)))
		{
			ButtonSlot->SetPadding(FMargin(24.f, 10.f));
			ButtonSlot->SetHorizontalAlignment(HAlign_Center);
			ButtonSlot->SetVerticalAlignment(VAlign_Center);
		}

		if (OutLabel)
		{
			*OutLabel = LabelBlock;
		}
		return Button;
	}
}
