// Samsara - 시야 (fog of war)
// 벽(WorldStatic) 뒤와 최대 시야 거리 밖은 보이지 않는다. 같은 팀의 시야 컴포넌트는 시야를 공유한다.
// 유닛이 아닌 오브젝트도 USamsaraVisionComponent 를 붙이고 Team 을 정하면 시야를 주고, 상대에게는 벽 뒤에서 숨겨진다.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Subsystems/WorldSubsystem.h"
#include "SamsaraVision.generated.h"

class UTextureRenderTarget2D;

UCLASS(ClassGroup = "Samsara", meta = (BlueprintSpawnableComponent))
class SAMSARA_API USamsaraVisionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USamsaraVisionComponent();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** 편. 정해지지 않았으면(-1) 시야를 주지도 않고 숨겨지지도 않는다 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "Vision")
	int32 Team = INDEX_NONE;

	/** 같은 편에게 시야를 주는지 (쓰러진 유닛은 주지 않는다) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vision")
	bool bGivesSight = true;

	/** 최대 시야 거리, cm */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "Vision")
	float SightRange = 1500.f;

	/** 시야를 재는 높이, cm. 이보다 낮은 벽은 시야를 막지 않는다 (임시) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vision")
	float EyeHeight = 150.f;

	/** 몸의 반지름, cm. 몸의 일부만 보여도 보이는 것으로 친다 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vision")
	float BodyRadius = 45.f;

	/** 이 화면에서 지금 보이는지 */
	UFUNCTION(BlueprintPure, Category = "Vision")
	bool IsSeen() const { return bSeen; }

	FVector GetEyeLocation() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	friend class USamsaraVisionSubsystem;

	/** 화면마다 다르므로 복제되지 않는 방식으로 숨긴다 */
	void SetSeen(bool bInSeen);
	bool bSeen = true;

	/** 안 보이게 하려고 숨긴 컴포넌트. 다시 보일 때 이것만 켠다 */
	TArray<TWeakObjectPtr<UPrimitiveComponent>> HiddenComponents;
};

UCLASS()
class SAMSARA_API USamsaraVisionSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** 시야 그림이 덮는 정사각형의 한 변, cm. 맵 중앙 기준이며 이 밖은 가리지 않는다 */
	static constexpr float MaskWorldSize = 4096.f;

	/** Team 의 시야 안에 Target 이 조금이라도 보이는지 */
	UFUNCTION(BlueprintPure, Category = "Vision")
	bool CanTeamSee(int32 Team, const USamsaraVisionComponent* Target) const;

	/** 이 화면을 ViewTeam 의 시야로 맞춘다: 안 보이는 것을 숨기고 시야 그림을 다시 그린다. ViewTeam 이 -1 이면 모두 보인다 */
	void UpdateView(int32 ViewTeam);

	/** 보이는 바닥은 흰색, 안 보이는 바닥은 검은색 */
	UTextureRenderTarget2D* GetMask() const { return Mask; }

private:
	friend class USamsaraVisionComponent;

	/** Bodies: 보이는 상대의 위치. 몸의 일부만 보여도 어둡게 그려지지 않도록 그 자리를 밝힌다 */
	void DrawMask(const TArray<FVector4>& Eyes, const TArray<FVector>& Bodies);
	void AddSightTriangles(const FVector& Eye, float Range, TArray<FVector2D>& OutVertices) const;

	TArray<TWeakObjectPtr<USamsaraVisionComponent>> Components;

	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> Mask;

	/** 마지막으로 그린 시야 위치(XYZ)와 거리(W). 그대로면 다시 그리지 않는다 */
	TArray<FVector4> DrawnEyes;
	TArray<FVector> DrawnBodies;
	bool bDrawnAll = false;
};
