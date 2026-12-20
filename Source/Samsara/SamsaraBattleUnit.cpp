#include "SamsaraBattleUnit.h"
#include "SamsaraGameInstance.h"
#include "SamsaraVision.h"
#include "Animation/AnimationAsset.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/SpringArmComponent.h"
#include "Net/UnrealNetwork.h"

ASamsaraBattleUnit::ASamsaraBattleUnit()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;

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

	Vision = CreateDefaultSubobject<USamsaraVisionComponent>(TEXT("Vision"));
	Vision->BodyRadius = Radius;
}

void ASamsaraBattleUnit::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASamsaraBattleUnit, CharacterId);
	DOREPLIFETIME(ASamsaraBattleUnit, Team);
	DOREPLIFETIME(ASamsaraBattleUnit, Number);
	DOREPLIFETIME(ASamsaraBattleUnit, Health);
	DOREPLIFETIME(ASamsaraBattleUnit, MaxHealth);
	DOREPLIFETIME(ASamsaraBattleUnit, Attack);
	DOREPLIFETIME(ASamsaraBattleUnit, Defense);
	DOREPLIFETIME(ASamsaraBattleUnit, Speed);
}

void ASamsaraBattleUnit::Setup(const FSamsaraCharacterDef& InCharacter, const FSamsaraWeaponDef* Weapon, int32 InTeam, int32 InNumber)
{
	Character = InCharacter;
	CharacterId = InCharacter.Id;
	Team = InTeam;
	Vision->Team = InTeam;
	Number = InNumber;
	MaxHealth = FMath::Max(1, Character.Health + (Weapon ? Weapon->BonusHealth : 0));
	Health = MaxHealth;
	Attack = Character.Attack + (Weapon ? Weapon->BonusAttack : 0);
	Defense = Character.Defense + (Weapon ? Weapon->BonusDefense : 0);
	Speed = Character.Speed + (Weapon ? Weapon->BonusSpeed : 0);
	ApplyCharacter();
}

void ASamsaraBattleUnit::SetSightRange(float Range)
{
	Vision->SightRange = Range;
}

bool ASamsaraBattleUnit::IsSeen() const
{
	return Vision->IsSeen();
}

void ASamsaraBattleUnit::OnRep_CharacterId()
{
	const USamsaraGameInstance* GI = GetGameInstance<USamsaraGameInstance>();
	const USamsaraDeckConfig* DeckConfig = GI ? GI->GetDeckConfig() : nullptr;
	if (const FSamsaraCharacterDef* Def = DeckConfig ? DeckConfig->FindCharacter(CharacterId) : nullptr)
	{
		Character = *Def;
		ApplyCharacter();
	}
}

void ASamsaraBattleUnit::ApplyCharacter()
{
	Mesh->SetSkeletalMeshAsset(Character.Mesh.LoadSynchronous());
	PlayLoop(Character.IdleAnimation);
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
		MulticastPlayIdle();
	}
}

void ASamsaraBattleUnit::MulticastPlayIdle_Implementation()
{
	if (IsAlive())
	{
		PlayLoop(Character.IdleAnimation);
	}
}

float ASamsaraBattleUnit::PlayAttack()
{
	MulticastPlayAttack(GetActorLocation(), GetActorRotation().Yaw);
	const UAnimationAsset* Asset = Character.AttackAnimation.LoadSynchronous();
	return Asset ? Asset->GetPlayLength() : 0.8f;
}

void ASamsaraBattleUnit::MulticastPlayAttack_Implementation(FVector Location, float Yaw)
{
	// 화면마다 걷는 시간이 조금 다를 수 있으므로 서버 위치에 맞춘다
	Path.Reset();
	PathIndex = 0;
	SetActorLocationAndRotation(Location, FRotator(0.f, Yaw, 0.f));
	if (UAnimationAsset* Asset = Character.AttackAnimation.LoadSynchronous())
	{
		Mesh->PlayAnimation(Asset, false);
	}
}

void ASamsaraBattleUnit::FaceTo(const FVector& Location)
{
	const FVector Direction = (Location - GetActorLocation()).GetSafeNormal2D();
	if (!Direction.IsNearlyZero())
	{
		SetActorRotation(FRotator(0.f, Direction.Rotation().Yaw, 0.f));
	}
}

void ASamsaraBattleUnit::MulticastStartMove_Implementation(const TArray<FVector>& InPath)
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
		PlayLoop(Character.IdleAnimation);
	}
}

void ASamsaraBattleUnit::ApplyDamage(int32 Damage)
{
	if (!IsAlive())
	{
		return;
	}
	Health = FMath::Max(0, Health - Damage);
	ForceNetUpdate();
	if (!IsAlive())
	{
		PlayDeath();
	}
}

void ASamsaraBattleUnit::OnRep_Health(int32 OldHealth)
{
	if (OldHealth > 0 && !IsAlive())
	{
		PlayDeath();
	}
}

void ASamsaraBattleUnit::PlayDeath()
{
	Vision->bGivesSight = false;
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

void ASamsaraBattleUnit::MulticastPopup_Implementation(const FText& Text)
{
	Popup = Text;
	PopupUntil = GetWorld()->GetTimeSeconds() + 1.5f;
}

FText ASamsaraBattleUnit::GetPopup() const
{
	return GetWorld()->GetTimeSeconds() < PopupUntil ? Popup : FText::GetEmpty();
}
