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

float ASamsaraBattleGameState::GetBasicRange(const ASamsaraBattleUnit& Unit) const
{
	return GetConfig().GetBasicAttackRange(Unit.GetCharacter().WeaponType);
}
