// Samsara - C++로 만드는 UI 위젯들이 공유하는 간단한 스타일 도우미

#pragma once

#include "CoreMinimal.h"
#include "SamsaraDeckTypes.h"
#include "Templates/SubclassOf.h"

class UButton;
class UTextBlock;
class UWidgetTree;

namespace SamsaraUI
{
	/** 시너지 단계 색 (금 / 은 / 동, 발동 전은 회색) */
	inline FLinearColor TierColor(ESamsaraSynergyTier Tier)
	{
		switch (Tier)
		{
		case ESamsaraSynergyTier::Gold:   return FLinearColor(1.0f, 0.78f, 0.2f);
		case ESamsaraSynergyTier::Silver: return FLinearColor(0.8f, 0.82f, 0.88f);
		case ESamsaraSynergyTier::Bronze: return FLinearColor(0.8f, 0.5f, 0.25f);
		default:                          return FLinearColor(0.3f, 0.3f, 0.33f);
		}
	}

	/** 텍스트 블록 생성 */
	UTextBlock* MakeText(UWidgetTree* Tree, const FText& Text, int32 Size, bool bBold = false,
		const FLinearColor& Color = FLinearColor::White);

	/** 라벨이 붙은 버튼 생성. 라벨 텍스트 블록은 OutLabel 로 돌려준다. */
	UButton* MakeButton(UWidgetTree* Tree, const FText& Label, int32 FontSize, UTextBlock** OutLabel = nullptr,
		TSubclassOf<UButton> ButtonClass = nullptr);
}
