#include "SamsaraBattleGameState.h"
#include "SamsaraBattleUnit.h"
#include "SamsaraVision.h"
#include "Engine/World.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "Net/UnrealNetwork.h"

void ASamsaraBattleGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASamsaraBattleGameState, Phase);
	DOREPLIFETIME(ASamsaraBattleGameState, CurrentTeam);
	DOREPLIFETIME(ASamsaraBattleGameState, TurnNumber);
	DOREPLIFETIME(ASamsaraBattleGameState, Winner);
	DOREPLIFETIME(ASamsaraBattleGameState, TurnEndTime);
	DOREPLIFETIME(ASamsaraBattleGameState, CoinTossTime);
	DOREPLIFETIME(ASamsaraBattleGameState, ViewedUnit);
	DOREPLIFETIME(ASamsaraBattleGameState, Units);
}

void ASamsaraBattleGameState::BeginPlay()
{
	Super::BeginPlay();

	// 에디터에서 맵을 열자마자 플레이하면 내비게이션 메시가 비어 있는 채로 시작되므로 여기서 만든다
	if (UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
	{
		NavSystem->Build();
	}
}

bool ASamsaraBattleGameState::AreUnitsLoaded() const
{
	// 서버는 모든 유닛을 한꺼번에 만든다. 아직 복제되지 않은 유닛은 배열에 빈 칸으로 온다
	return !Units.IsEmpty() && !Units.ContainsByPredicate([](const ASamsaraBattleUnit* Unit)
	{
		return !Unit || Unit->GetCharacter().Id.IsNone();
	});
}

TArray<ASamsaraBattleUnit*> ASamsaraBattleGameState::GetUnits() const
{
	TArray<ASamsaraBattleUnit*> Result;
	for (ASamsaraBattleUnit* Unit : Units)
	{
		if (Unit)
		{
			Result.Add(Unit);
		}
	}
	return Result;
}

float ASamsaraBattleGameState::GetTimeLeft() const
{
	return FMath::Max(0.f, static_cast<float>(TurnEndTime - GetServerWorldTimeSeconds()));
}

ASamsaraBattleUnit* ASamsaraBattleGameState::FindUnit(int32 Team, int32 Number) const
{
	for (ASamsaraBattleUnit* Unit : Units)
	{
		if (Unit && Unit->Team == Team && Unit->Number == Number)
		{
			return Unit;
		}
	}
	return nullptr;
}

const USamsaraBattleConfig& ASamsaraBattleGameState::GetConfig() const
{
	if (!Config)
	{
		Config = ConfigAsset.LoadSynchronous();
		if (!Config)
		{
			Config = GetDefault<USamsaraBattleConfig>();
		}
	}
	return *Config;
}

bool ASamsaraBattleGameState::FindMovePath(const ASamsaraBattleUnit& Unit, const FVector& Point, TArray<FVector>& OutPath, bool& bOutInRange) const
{
	bOutInRange = false;

	// 다른 유닛이 서 있는 자리에는 설 수 없다
	const USamsaraVisionSubsystem* Vision = GetWorld()->GetSubsystem<USamsaraVisionSubsystem>();
	for (const ASamsaraBattleUnit* Other : GetUnits())
	{
		if (Other != &Unit && Other->IsAlive() && FVector::Dist2D(Other->GetFootLocation(), Point) < ASamsaraBattleUnit::Radius * 2.f
			&& Vision->CanTeamSee(Unit.Team, Other->GetVision()))
		{
			return false;
		}
	}

	const UNavigationPath* NavPath = UNavigationSystemV1::FindPathToLocationSynchronously(GetWorld(), Unit.GetFootLocation(), Point);
	if (!NavPath || !NavPath->IsValid() || NavPath->IsPartial() || NavPath->PathPoints.Num() < 2)
	{
		return false;
	}

	OutPath = NavPath->PathPoints;
	// 내비게이션 메시는 바닥에서 조금 떠 있으므로 바닥 높이로 맞춘다
	for (FVector& PathPoint : OutPath)
	{
		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByObjectType(Hit, PathPoint + FVector(0, 0, 50), PathPoint - FVector(0, 0, 200),
			FCollisionObjectQueryParams(ECC_WorldStatic)))
		{
			PathPoint.Z = Hit.ImpactPoint.Z;
		}
	}

	float Length = 0.f;
	for (int32 Index = 1; Index < OutPath.Num(); ++Index)
	{
		Length += FVector::Dist(OutPath[Index - 1], OutPath[Index]);
	}
	bOutInRange = Length <= Unit.Speed * GetConfig().MetersPerSpeed * 100.f;
	return true;
}

void ASamsaraBattleGameState::BuildMoveArea(const ASamsaraBattleUnit* Unit, TArray<FVector>& OutTriangles, TArray<FVector>& OutEdges) const
{
	constexpr float CellSize = 25.f;
	constexpr int32 RefineSteps = 5;

	UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	const ANavigationData* NavData = NavSystem ? NavSystem->GetDefaultNavDataInstance() : nullptr;
	if (!NavData || !Unit)
	{
		return;
	}

	const FVector Start = Unit->GetFootLocation();
	const float Limit = Unit->Speed * GetConfig().MetersPerSpeed * 100.f;

	// FindMovePath 와 같은 규칙: 보이는 다른 유닛의 자리에는 설 수 없다
	TArray<FVector> Occupied;
	const USamsaraVisionSubsystem* Vision = GetWorld()->GetSubsystem<USamsaraVisionSubsystem>();
	for (const ASamsaraBattleUnit* Other : GetUnits())
	{
		if (Other != Unit && Other->IsAlive() && Vision->CanTeamSee(Unit->Team, Other->GetVision()))
		{
			Occupied.Add(Other->GetFootLocation());
		}
	}

	auto CanStand = [&](const FVector& Point)
	{
		if (FVector::Dist2D(Start, Point) > Limit
			|| Occupied.ContainsByPredicate([&Point](const FVector& Other) { return FVector::Dist2D(Other, Point) < ASamsaraBattleUnit::Radius * 2.f; }))
		{
			return false;
		}
		FNavLocation OnNav;
		if (!NavSystem->ProjectPointToNavigation(Point, OnNav, FVector(1.0, 1.0, 200.0), NavData))
		{
			return false;
		}
		// 직선으로 갈 수 있으면 경로를 찾지 않아도 된다
		FVector Blocked;
		if (!UNavigationSystemV1::NavigationRaycast(GetWorld(), Start, OnNav.Location, Blocked))
		{
			return true;
		}
		const FPathFindingQuery Query(this, *NavData, Start, OnNav.Location);
		const FPathFindingResult Result = NavSystem->FindPathSync(Query);
		return Result.IsSuccessful() && !Result.IsPartial() && Result.Path->GetLength() <= Limit;
	};

	const int32 Half = FMath::CeilToInt(Limit / CellSize) + 1;
	const int32 Count = Half * 2 + 1;
	auto ToPoint = [&](int32 X, int32 Y) { return Start + FVector((X - Half) * CellSize, (Y - Half) * CellSize, 0.0); };
	TArray<bool> Grid;
	Grid.SetNumUninitialized(Count * Count);
	for (int32 Y = 0; Y < Count; ++Y)
	{
		for (int32 X = 0; X < Count; ++X)
		{
			Grid[Y * Count + X] = CanStand(ToPoint(X, Y));
		}
	}

	// 격자 칸마다 설 수 있는 부분만 잘라 낸다. 경계는 이분 탐색으로 정확히 찾는다
	for (int32 Y = 0; Y + 1 < Count; ++Y)
	{
		for (int32 X = 0; X + 1 < Count; ++X)
		{
			const FIntPoint Corners[] = { { X, Y }, { X + 1, Y }, { X + 1, Y + 1 }, { X, Y + 1 } };
			TArray<FVector, TInlineAllocator<8>> Polygon;
			TArray<FVector, TInlineAllocator<4>> Crossings;
			for (int32 Index = 0; Index < 4; ++Index)
			{
				const FIntPoint& A = Corners[Index];
				const FIntPoint& B = Corners[(Index + 1) % 4];
				const bool bA = Grid[A.Y * Count + A.X];
				const bool bB = Grid[B.Y * Count + B.X];
				if (bA)
				{
					Polygon.Add(ToPoint(A.X, A.Y));
				}
				if (bA != bB)
				{
					FVector Inside = bA ? ToPoint(A.X, A.Y) : ToPoint(B.X, B.Y);
					FVector Outside = bA ? ToPoint(B.X, B.Y) : ToPoint(A.X, A.Y);
					for (int32 Step = 0; Step < RefineSteps; ++Step)
					{
						const FVector Middle = (Inside + Outside) * 0.5;
						(CanStand(Middle) ? Inside : Outside) = Middle;
					}
					Polygon.Add(Inside);
					Crossings.Add(Inside);
				}
			}
			for (int32 Index = 1; Index + 1 < Polygon.Num(); ++Index)
			{
				OutTriangles.Append({ Polygon[0], Polygon[Index], Polygon[Index + 1] });
			}
			for (int32 Index = 0; Index + 1 < Crossings.Num(); Index += 2)
			{
				OutEdges.Append({ Crossings[Index], Crossings[Index + 1] });
			}
		}
	}
}

float ASamsaraBattleGameState::GetBasicRange(const ASamsaraBattleUnit& Unit) const
{
	return GetConfig().GetBasicAttackRange(Unit.GetCharacter().WeaponType);
}
