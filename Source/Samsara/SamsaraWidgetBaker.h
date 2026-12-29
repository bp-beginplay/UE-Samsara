// Samsara - (에디터 전용) C++ 기본 배치를 그대로 담은 위젯 블루프린트를 만든다
// 에디터의 Python 콘솔에서: unreal.SamsaraWidgetBaker.bake_all(False)

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "SamsaraWidgetBaker.generated.h"

class USamsaraUserWidget;

UCLASS()
class SAMSARA_API USamsaraWidgetBaker : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** 위젯 블루프린트 하나를 만든다. 이미 있으면 bOverwrite일 때만 새로 만든다. 결과를 문장으로 돌려준다 */
	UFUNCTION(BlueprintCallable, Category = "Samsara|Editor")
	static FString BakeWidget(TSubclassOf<USamsaraUserWidget> WidgetClass, const FString& BlueprintPath, bool bOverwrite);

	/** Samsara의 화면을 모두 Content/UI/Widgets 에 만든다 */
	UFUNCTION(BlueprintCallable, Category = "Samsara|Editor")
	static FString BakeAll(bool bOverwrite);
};
