// Samsara - (에디터 전용) 캐릭터 애니메이션 블루프린트를 만든다
// 에디터의 Python 콘솔에서: unreal.SamsaraAnimBaker.bake_character_anim_blueprint(False)

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "SamsaraAnimBaker.generated.h"

UCLASS()
class SAMSARA_API USamsaraAnimBaker : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * /Game/Animation/ABP_SamsaraCharacter 를 만든다. 이미 있으면 bOverwrite일 때만 새로 만든다.
	 * 그래프: 대기 / 이동 / 쓰러짐 애니메이션 -> Blend Poses by int (PoseIndex) -> DefaultSlot (공격) -> 출력
	 */
	UFUNCTION(BlueprintCallable, Category = "Samsara|Editor")
	static FString BakeCharacterAnimBlueprint(bool bOverwrite);
};
