#include "SamsaraBattleUnit.h"
#include "Animation/AnimationAsset.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/SpringArmComponent.h"

ASamsaraBattleUnit::ASamsaraBattleUnit()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
	Capsule->SetupAttachment(Root);
	Capsule->InitCapsuleSize(Radius, HalfHeight);
	Capsule->SetRelativeLocation(FVector(0.f, 0.f, HalfHeight));
	Capsule->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Capsule->SetCollisionResponseToAllChannels(ECR_Ignore);
	Capsule->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Capsule->SetCanEverAffectNavigation(false);

	// 파라곤 캐릭터 메시는 +Y 를 바라보므로 액터 정면(+X)에 맞춰 -90도 돌린다.
	Mesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	Mesh->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);

	CameraArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
	CameraArm->SetupAttachment(Root);
	CameraArm->SetRelativeLocation(FVector(0.f, 0.f, 170.f));
	CameraArm->SetRelativeRotation(FRotator(-15.f, 0.f, 0.f));
	CameraArm->TargetArmLength = 420.f;
	CameraArm->SocketOffset = FVector(0.f, 80.f, 0.f);
	CameraArm->bEnableCameraRotationLag = true;
	CameraArm->CameraRotationLagSpeed = 6.f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraArm);
	Camera->SetConstraintAspectRatio(false);
}

void ASamsaraBattleUnit::Setup(const FSamsaraCharacterDef& InCharacter, const FSamsaraWeaponDef* Weapon, int32 InTeam, int32 InNumber)
{
	Character = InCharacter;
	Team = InTeam;
	Number = InNumber;
	MaxHealth = FMath::Max(1, Character.Health + (Weapon ? Weapon->BonusHealth : 0));
	Health = MaxHealth;
	Attack = Character.Attack + (Weapon ? Weapon->BonusAttack : 0);
	Defense = Character.Defense + (Weapon ? Weapon->BonusDefense : 0);
	Speed = Character.Speed + (Weapon ? Weapon->BonusSpeed : 0);

	Mesh->SetSkeletalMeshAsset(Character.Mesh.LoadSynchronous());
	PlayIdle();
}

void ASamsaraBattleUnit::PlayLoop(const TSoftObjectPtr<UAnimationAsset>& Animation)
{
	if (UAnimationAsset* Asset = Animation.LoadSynchronous())
	{
		Mesh->PlayAnimation(Asset, true);
	}
}

void ASamsaraBattleUnit::PlayIdle()
{
	if (IsAlive())
	{
		PlayLoop(Character.IdleAnimation);
	}
}

float ASamsaraBattleUnit::PlayAttack()
{
	if (UAnimationAsset* Asset = Character.AttackAnimation.LoadSynchronous())
	{
		Mesh->PlayAnimation(Asset, false);
		return Asset->GetPlayLength();
	}
	return 0.8f;
}

void ASamsaraBattleUnit::FaceTo(const FVector& Location)
{
	const FVector Direction = (Location - GetActorLocation()).GetSafeNormal2D();
	if (!Direction.IsNearlyZero())
	{
		SetActorRotation(FRotator(0.f, Direction.Rotation().Yaw, 0.f));
	}
}

void ASamsaraBattleUnit::StartMove(const TArray<FVector>& InPath)
{
	Path = InPath;
	PathIndex = 0;
	if (IsMoving())
	{
		PlayLoop(Character.MoveAnimation);
	}
}

void ASamsaraBattleUnit::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!IsMoving())
	{
		return;
	}

	float Remaining = WalkSpeed * DeltaSeconds;
	FVector Location = GetActorLocation();
	while (Remaining > 0.f && IsMoving())
	{
		const FVector Target = Path[PathIndex];
		const float Distance = FVector::Dist(Location, Target);
		if (Distance > 1.f)
		{
			FaceTo(Target);
		}
		if (Distance <= Remaining)
		{
			Location = Target;
			Remaining -= Distance;
			++PathIndex;
		}
		else
		{
			Location += (Target - Location) / Distance * Remaining;
			Remaining = 0.f;
		}
		SetActorLocation(Location);
	}

	if (!IsMoving())
	{
		PlayIdle();
	}
}

void ASamsaraBattleUnit::ApplyDamage(int32 Damage)
{
	if (!IsAlive())
	{
		return;
	}
	Health = FMath::Max(0, Health - Damage);
	if (!IsAlive())
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (UAnimationAsset* Asset = Character.DeathAnimation.LoadSynchronous())
		{
			Mesh->PlayAnimation(Asset, false);
		}
		else
		{
			Mesh->SetVisibility(false); // 쓰러지는 애니메이션이 없는 캐릭터
		}
	}
}

void ASamsaraBattleUnit::ShowPopup(const FText& Text)
{
	Popup = Text;
	PopupUntil = GetWorld()->GetTimeSeconds() + 1.5f;
}

FText ASamsaraBattleUnit::GetPopup() const
{
	return GetWorld()->GetTimeSeconds() < PopupUntil ? Popup : FText::GetEmpty();
}
