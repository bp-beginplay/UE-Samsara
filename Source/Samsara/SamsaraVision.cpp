#include "SamsaraVision.h"
#include "CanvasItem.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/Canvas.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Net/UnrealNetwork.h"

namespace
{
	constexpr int32 MaskResolution = 1024;
	const FCollisionObjectQueryParams WallQuery(ECC_WorldStatic);
}

// --- 컴포넌트 ---

USamsaraVisionComponent::USamsaraVisionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void USamsaraVisionComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(USamsaraVisionComponent, Team);
	DOREPLIFETIME(USamsaraVisionComponent, SightRange);
}

void USamsaraVisionComponent::BeginPlay()
{
	Super::BeginPlay();
	if (USamsaraVisionSubsystem* Vision = GetWorld()->GetSubsystem<USamsaraVisionSubsystem>())
	{
		Vision->Components.AddUnique(this);
	}
}

void USamsaraVisionComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (USamsaraVisionSubsystem* Vision = GetWorld()->GetSubsystem<USamsaraVisionSubsystem>())
	{
		Vision->Components.Remove(this);
	}
	Super::EndPlay(Reason);
}

FVector USamsaraVisionComponent::GetEyeLocation() const
{
	return GetOwner()->GetActorLocation() + FVector(0.f, 0.f, EyeHeight);
}

void USamsaraVisionComponent::SetSeen(bool bInSeen)
{
	if (bSeen && bInSeen)
	{
		return;
	}
	bSeen = bInSeen;
	// 액터의 SetActorHiddenInGame 은 상대 화면에도 복제되므로 쓰지 않는다
	if (bSeen)
	{
		for (const TWeakObjectPtr<UPrimitiveComponent>& Component : HiddenComponents)
		{
			if (Component.IsValid())
			{
				Component->SetHiddenInGame(false);
			}
		}
		HiddenComponents.Reset();
		return;
	}
	// 숨어 있는 동안 새로 생기는 이펙트도 숨기도록 매번 확인한다.
	// 카메라 모형이나 충돌 캡슐처럼 원래 숨겨진 것은 다시 켜지 않도록, 지금 보이는 것만 숨기고 기억해 둔다
	GetOwner()->ForEachComponent<UPrimitiveComponent>(false, [this](UPrimitiveComponent* Component)
	{
		if (!Component->bHiddenInGame)
		{
			Component->SetHiddenInGame(true);
			HiddenComponents.Add(Component);
		}
	});
}

// --- 시야 계산 ---

bool USamsaraVisionSubsystem::CanTeamSee(int32 Team, const USamsaraVisionComponent* Target) const
{
	if (!Target || Target->Team == INDEX_NONE || Target->Team == Team)
	{
		return true;
	}
	const FVector Center = Target->GetEyeLocation();
	for (const TWeakObjectPtr<USamsaraVisionComponent>& Source : Components)
	{
		if (!Source.IsValid() || Source->Team != Team || !Source->bGivesSight)
		{
			continue;
		}
		const FVector Eye = Source->GetEyeLocation();
		if (FVector::Dist2D(Eye, Center) > Source->SightRange + Target->BodyRadius)
		{
			continue;
		}
		const FVector Side = FVector::CrossProduct((Center - Eye).GetSafeNormal2D(), FVector::UpVector) * Target->BodyRadius;
		for (const FVector& Point : { Center, Center + Side, Center - Side })
		{
			if (!GetWorld()->LineTraceTestByObjectType(Eye, Point, WallQuery))
			{
				return true;
			}
		}
	}
	return false;
}

void USamsaraVisionSubsystem::UpdateView(int32 ViewTeam)
{
	const bool bAll = ViewTeam == INDEX_NONE;
	TArray<FVector4> Eyes;
	TArray<FVector> Bodies;
	for (const TWeakObjectPtr<USamsaraVisionComponent>& Component : Components)
	{
		if (Component.IsValid())
		{
			Component->SetSeen(bAll || CanTeamSee(ViewTeam, Component.Get()));
			if (!bAll && Component->Team == ViewTeam && Component->bGivesSight)
			{
				Eyes.Add(FVector4(Component->GetEyeLocation(), Component->SightRange));
			}
			else if (!bAll && Component->bSeen)
			{
				Bodies.Add(Component->GetEyeLocation());
			}
		}
	}

	if (!Mask)
	{
		Mask = UKismetRenderingLibrary::CreateRenderTarget2D(this, MaskResolution, MaskResolution, RTF_R8, FLinearColor::White);
	}
	else if (bAll == bDrawnAll && Eyes == DrawnEyes && Bodies == DrawnBodies)
	{
		return;
	}
	bDrawnAll = bAll;
	DrawnEyes = Eyes;
	DrawnBodies = Bodies;
	if (bAll)
	{
		UKismetRenderingLibrary::ClearRenderTarget2D(this, Mask, FLinearColor::White);
	}
	else
	{
		DrawMask(Eyes, Bodies);
	}
}

void USamsaraVisionSubsystem::AddSightTriangles(const FVector& Eye, float Range, TArray<FVector2D>& OutVertices) const
{
	constexpr int32 Rays = 360;
	constexpr int32 RefineSteps = 6;
	constexpr float EdgeGap = 50.f;

	struct FRay
	{
		double Angle;
		float Distance;
	};
	TSet<const UPrimitiveComponent*> Walls;
	auto Cast = [&](double Angle)
	{
		const FVector End = Eye + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * Range;
		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByObjectType(Hit, Eye, End, WallQuery))
		{
			Walls.Add(Hit.GetComponent());
			return FRay{ Angle, Hit.Distance };
		}
		return FRay{ Angle, Range };
	};
	auto AddTriangle = [&](const FRay& A, const FRay& B)
	{
		OutVertices.Add(FVector2D(Eye));
		for (const FRay& Ray : { A, B })
		{
			OutVertices.Add(FVector2D(Eye) + FVector2D(FMath::Cos(Ray.Angle), FMath::Sin(Ray.Angle)) * Ray.Distance);
		}
	};

	FRay Previous = Cast(0.0);
	for (int32 Index = 1; Index <= Rays; ++Index)
	{
		const FRay Next = Cast(UE_DOUBLE_TWO_PI * Index / Rays);
		// 벽 모서리에서는 거리가 갑자기 바뀐다. 모서리 각도를 이분 탐색으로 찾아 경계를 또렷하게 한다
		FRay Near = Previous;
		FRay Far = Next;
		if (FMath::Abs(Near.Distance - Far.Distance) > EdgeGap)
		{
			for (int32 Step = 0; Step < RefineSteps; ++Step)
			{
				const FRay Middle = Cast((Near.Angle + Far.Angle) * 0.5);
				(FMath::Abs(Middle.Distance - Near.Distance) < FMath::Abs(Middle.Distance - Far.Distance) ? Near : Far) = Middle;
			}
			const float Closer = FMath::Min(Near.Distance, Far.Distance);
			AddTriangle(Previous, Near);
			AddTriangle(FRay{ Near.Angle, Closer }, FRay{ Far.Angle, Closer });
			AddTriangle(Far, Next);
		}
		else
		{
			AddTriangle(Previous, Next);
		}
		Previous = Next;
	}

	// 보이는 벽은 윗면까지 밝게 둔다
	for (const UPrimitiveComponent* Wall : Walls)
	{
		if (!Wall)
		{
			continue;
		}
		const FTransform& Transform = Wall->GetComponentTransform();
		// 옆면도 벽과 함께 밝아지도록 조금 넓힌다
		const FVector Margin = FVector(5.0) / Transform.GetScale3D().GetAbs().ComponentMax(FVector(UE_KINDA_SMALL_NUMBER));
		const FBox Box = Wall->CalcBounds(FTransform::Identity).GetBox().ExpandBy(Margin);
		const FVector2D A(Transform.TransformPosition(FVector(Box.Min.X, Box.Min.Y, 0.0)));
		const FVector2D B(Transform.TransformPosition(FVector(Box.Max.X, Box.Min.Y, 0.0)));
		const FVector2D C(Transform.TransformPosition(FVector(Box.Max.X, Box.Max.Y, 0.0)));
		const FVector2D D(Transform.TransformPosition(FVector(Box.Min.X, Box.Max.Y, 0.0)));
		OutVertices.Append({ A, B, C, A, C, D });
	}
}

void USamsaraVisionSubsystem::DrawMask(const TArray<FVector4>& Eyes, const TArray<FVector>& Bodies)
{
	TArray<FVector2D> Vertices;
	for (const FVector4& Eye : Eyes)
	{
		AddSightTriangles(FVector(Eye), Eye.W, Vertices);
	}
	for (const FVector& Body : Bodies)
	{
		constexpr int32 Segments = 16;
		constexpr double BodyDrawRadius = 70.0;
		for (int32 Index = 0; Index < Segments; ++Index)
		{
			const double A = UE_DOUBLE_TWO_PI * Index / Segments;
			const double B = UE_DOUBLE_TWO_PI * (Index + 1) / Segments;
			const FVector2D Center(Body);
			Vertices.Append({ Center, Center + FVector2D(FMath::Cos(A), FMath::Sin(A)) * BodyDrawRadius,
				Center + FVector2D(FMath::Cos(B), FMath::Sin(B)) * BodyDrawRadius });
		}
	}

	UKismetRenderingLibrary::ClearRenderTarget2D(this, Mask, FLinearColor::Black);
	if (Vertices.IsEmpty())
	{
		return;
	}

	TArray<FCanvasUVTri> Triangles;
	Triangles.Reserve(Vertices.Num() / 3);
	auto ToPixel = [](const FVector2D& World) { return (World / MaskWorldSize + FVector2D(0.5)) * MaskResolution; };
	for (int32 Index = 0; Index + 2 < Vertices.Num(); Index += 3)
	{
		FCanvasUVTri& Triangle = Triangles.AddDefaulted_GetRef();
		Triangle.V0_Pos = ToPixel(Vertices[Index]);
		Triangle.V1_Pos = ToPixel(Vertices[Index + 1]);
		Triangle.V2_Pos = ToPixel(Vertices[Index + 2]);
		Triangle.V0_Color = Triangle.V1_Color = Triangle.V2_Color = FLinearColor::White;
	}

	UCanvas* Canvas = nullptr;
	FVector2D Size;
	FDrawToRenderTargetContext Context;
	UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this, Mask, Canvas, Size, Context);
	if (Canvas)
	{
		FCanvasTriangleItem Item(Triangles, GWhiteTexture);
		Canvas->DrawItem(Item);
	}
	UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this, Context);
}
