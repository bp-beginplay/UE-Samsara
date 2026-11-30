// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Data/Input/DA_BaseInput.h"
#include "DA_ArhatInput.generated.h"

class AController;

/** 아라한(캐릭터)을 조종할 때 쓰는 입력 매핑과 입력 액션. */
UCLASS()
class SAMSARA_API UDA_ArhatInput : public UDA_BaseInput
{
	GENERATED_BODY()

	// 커스텀 함수
public:
	/** 컨트롤러의 로컬 플레이어에 매핑 컨텍스트를 추가한다. */
	void AddMapping(const AController* Controller) const;
	/** 컨트롤러의 로컬 플레이어에서 매핑 컨텍스트를 뺀다. */
	void RemoveMapping(const AController* Controller) const;

	// 변수
private:
	/** 아라한 조종 키를 입력 액션에 연결한 매핑 컨텍스트. (IMC_Arhat) */
	UPROPERTY(EditDefaultsOnly, Category = "Mapping")
	UInputMappingContext* IMC_Arhat;
	/** 매핑 컨텍스트 우선순위. 같은 키를 쓰는 다른 매핑보다 높으면 이쪽이 먼저 받는다. */
	UPROPERTY(EditDefaultsOnly, Category = "Mapping")
	int32 ArhatPriority;

	/** 마우스 이동 : 카메라 이동 */
	UPROPERTY(EditDefaultsOnly, Category = "Action")
	UInputAction* IA_ArhatWASD;
	/** S : 목적지 고르기 시작 */
	UPROPERTY(EditDefaultsOnly, Category = "Action")
	UInputAction* IA_ArhatF;
	/** 좌클릭 : 목적지 확정 */
	UPROPERTY(EditDefaultsOnly, Category = "Action")
	UInputAction* IA_ArhatLMB;
	/** A : 공격 사거리 표시 */
	UPROPERTY(EditDefaultsOnly, Category = "Action")
	UInputAction* IA_ArhatQ;
	UPROPERTY(EditDefaultsOnly, Category = "Action")
	UInputAction* IA_ArhatE;
	UPROPERTY(EditDefaultsOnly, Category = "Action")
	UInputAction* IA_ArhatR;
	UPROPERTY(EditDefaultsOnly, Category = "Action")
	UInputAction* IA_ArhatT;
	/** 스페이스 : 이동 시작 */
	UPROPERTY(EditDefaultsOnly, Category = "Action")
	UInputAction* IA_ArhatSB;

	// Get/Set 함수
public:
	const UInputAction* GetIA_ArhatWASD() const { return IA_ArhatWASD; }
	const UInputAction* GetIA_ArhatF() const { return IA_ArhatF; }
	const UInputAction* GetIA_ArhatLMB() const { return IA_ArhatLMB; }
	const UInputAction* GetIA_ArhatSB() const { return IA_ArhatSB; }
	const UInputAction* GetIA_ArhatQ() const { return IA_ArhatQ; }
};
