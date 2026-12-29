#include "SamsaraBattleUnit.h"
#include "SamsaraGameInstance.h"
#include "SamsaraUnitAnimInstance.h"
#include "SamsaraVision.h"
#include "Animation/AnimationAsset.h"
#include "Camera/CameraComponent.h"
#include "CascadeFunctionLibrary.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Particles/ParticleSystem.h"
#include "Particles/ParticleSystemComponent.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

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

	VoiceAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("VoiceAudio"));
	VoiceAudio->SetupAttachment(Root);
	VoiceAudio->bAutoActivate = false;
	VoiceAudio->bAllowSpatialization = false; // 탑다운 카메라가 멀리 있어도 똑같이 들리게 한다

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
	DOREPLIFETIME(ASamsaraBattleUnit, WeaponId);
}

void ASamsaraBattleUnit::Setup(const FSamsaraCharacterDef& InCharacter, const FSamsaraWeaponDef* Weapon, int32 InTeam, int32 InNumber)
{
	Character = InCharacter;
	CharacterId = InCharacter.Id;
	Team = InTeam;
	Vision->Team = InTeam;
	Number = InNumber;
	WeaponId = Weapon ? Weapon->Id : NAME_None;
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
	USamsaraUnitAnimInstance::Apply(Mesh, Character);

	const USamsaraBattleEffects& AllEffects = USamsaraBattleEffects::Get();
	if (const FSamsaraCharacterEffects* Found = AllEffects.Characters.Find(CharacterId))
	{
		Effects = *Found;
	}
	// 첫 이동이나 공격 때 화면이 끊기지 않도록 로딩 중에 모두 불러 둔다
	LoadedEffects = { Character.MoveAnimation.LoadSynchronous(), Character.AttackAnimation.LoadSynchronous(), Character.DeathAnimation.LoadSynchronous(),
		const_cast<USamsaraBattleEffects*>(&AllEffects),
		Effects.MoveVoice.LoadSynchronous(), Effects.AttackVoice.LoadSynchronous(), Effects.EffortVoice.LoadSynchronous(),
		Effects.PainVoice.LoadSynchronous(), Effects.HeavyPainVoice.LoadSynchronous(), Effects.GuardVoice.LoadSynchronous(),
		Effects.DeathVoice.LoadSynchronous(), Effects.AttackSound.LoadSynchronous(), Effects.Trail.LoadSynchronous(),
		Effects.Muzzle.LoadSynchronous(), Effects.Projectile.LoadSynchronous(), Effects.Impact.LoadSynchronous() };
}

USamsaraUnitAnimInstance* ASamsaraBattleUnit::GetAnim() const
{
	return Cast<USamsaraUnitAnimInstance>(Mesh->GetAnimInstance());
}

void ASamsaraBattleUnit::SetPose(ESamsaraUnitPose Pose)
{
	if (USamsaraUnitAnimInstance* Anim = GetAnim())
	{
		Anim->SetPose(Pose);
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
		SetPose(ESamsaraUnitPose::Idle);
	}
}

float ASamsaraBattleUnit::PlayAttack(const FVector& AimPoint, bool bSpeak)
{
	MulticastPlayAttack(GetActorLocation(), GetActorRotation().Yaw, AimPoint, bSpeak);
	const UAnimationAsset* Asset = Character.AttackAnimation.LoadSynchronous();
	return Asset ? Asset->GetPlayLength() : 0.8f;
}

void ASamsaraBattleUnit::MulticastPlayAttack_Implementation(FVector Location, float Yaw, FVector AimPoint, bool bSpeak)
{
	// 화면마다 걷는 시간이 조금 다를 수 있으므로 서버 위치에 맞춘다
	Path.Reset();
	PathIndex = 0;
	SetActorLocationAndRotation(Location, FRotator(0.f, Yaw, 0.f));
	SetPose(ESamsaraUnitPose::Idle);
	USamsaraUnitAnimInstance* Anim = GetAnim();
	if (const float Length = Anim ? Anim->PlayAttack() : 0.f; Length > 0.f)
	{
		StopAttackEffects();
		AttackLength = Length;
	}
	AttackTime = 0.f;
	bLaunched = false;
	AttackPoint = AimPoint + FVector(0.f, 0.f, HalfHeight);
	PlayVoice(bSpeak ? Effects.AttackVoice : Effects.EffortVoice);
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
		SetPose(ESamsaraUnitPose::Move);
		PlayVoice(Effects.MoveVoice);
	}
}

void ASamsaraBattleUnit::BecomeViewTarget(APlayerController* PC)
{
	Super::BecomeViewTarget(PC);
	// 전환 직후 유닛이 이동 방향으로 돌 때 카메라가 뒤늦게 돌아오지 않도록 잠시 바로 따라가게 한다
	CameraSnapTime = 0.25f;
	CameraArm->bEnableCameraRotationLag = false;
}

void ASamsaraBattleUnit::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (CameraSnapTime > 0.f)
	{
		CameraSnapTime -= DeltaSeconds;
		CameraArm->bEnableCameraRotationLag = CameraSnapTime <= 0.f;
	}
	TickAttackEffects(DeltaSeconds);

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
	TickFootsteps();

	if (!IsMoving())
	{
		SetPose(ESamsaraUnitPose::Idle);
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
	StopAttackEffects();
	PlayVoice(Effects.DeathVoice);
	Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (!Character.DeathAnimation.IsNull())
	{
		SetPose(ESamsaraUnitPose::Dead);
	}
	else
	{
		Mesh->SetVisibility(false); // 쓰러지는 애니메이션이 없는 캐릭터
	}
}

// --- 사운드와 이펙트 ---

void ASamsaraBattleUnit::PlayVoice(const TSoftObjectPtr<USoundBase>& Voice)
{
	USoundBase* Sound = Voice.Get();
	if (Sound && IsSeen())
	{
		VoiceAudio->SetSound(Sound);
		VoiceAudio->Play();
	}
}

void ASamsaraBattleUnit::PlaySound(USoundBase* Sound, float Volume) const
{
	if (Sound && IsSeen())
	{
		UGameplayStatics::PlaySound2D(this, Sound, Volume, FMath::FRandRange(0.92f, 1.08f)); // 반복이 덜 티 나게 음높이를 조금 바꾼다
	}
}

FVector ASamsaraBattleUnit::GetSocketOrChest(FName Socket) const
{
	return Mesh->DoesSocketExist(Socket) ? Mesh->GetSocketLocation(Socket) : GetActorLocation() + FVector(0.f, 0.f, HalfHeight);
}

void ASamsaraBattleUnit::TickAttackEffects(float DeltaSeconds)
{
	if (AttackLength <= 0.f)
	{
		return;
	}
	AttackTime += DeltaSeconds;
	const float Ratio = AttackTime / AttackLength;

	if (!bLaunched && Ratio >= LaunchTime)
	{
		bLaunched = true;
		PlaySound(Effects.AttackSound.Get());
		if (IsSeen())
		{
			if (UParticleSystem* Muzzle = Effects.Muzzle.Get())
			{
				UCascadeFunctionLibrary::SpawnEmitterAttached(Muzzle, Mesh, Effects.MuzzleSocket);
			}
			if (UParticleSystem* Trail = Effects.Trail.Get())
			{
				TrailEffect = UCascadeFunctionLibrary::SpawnEmitterAttached(Trail, Mesh, NAME_None, FVector::ZeroVector, FRotator::ZeroRotator,
					EAttachLocation::KeepRelativeOffset, false);
				if (TrailEffect)
				{
					TrailEffect->BeginTrails(Effects.TrailStartSocket, Effects.TrailEndSocket, ETrailWidthMode_FromCentre, 1.f);
				}
			}
			if (UParticleSystem* Projectile = Effects.Projectile.Get())
			{
				ProjectileStart = GetSocketOrChest(Effects.MuzzleSocket);
				ProjectileEffect = UCascadeFunctionLibrary::SpawnEmitterAtLocation(this, Projectile, ProjectileStart,
					(AttackPoint - ProjectileStart).Rotation(), false);
			}
		}
	}

	if (ProjectileEffect)
	{
		const float Flight = (Ratio - LaunchTime) / (HitTime - LaunchTime);
		ProjectileEffect->SetWorldLocation(FMath::Lerp(ProjectileStart, AttackPoint, FMath::Clamp(Flight, 0.f, 1.f)));
	}
	if (Ratio >= HitTime && ProjectileEffect)
	{
		ProjectileEffect->DestroyComponent(); // 발사체는 저절로 사라지지 않으므로 맞는 순간 없앤다
		ProjectileEffect = nullptr;
	}
	if (Ratio >= 0.6f)
	{
		StopAttackEffects();
	}
}

void ASamsaraBattleUnit::StopAttackEffects()
{
	if (TrailEffect)
	{
		TrailEffect->EndTrails();
		TrailEffect->bAutoDestroy = true;
		TrailEffect->DeactivateSystem();
		TrailEffect = nullptr;
	}
	if (ProjectileEffect)
	{
		ProjectileEffect->DestroyComponent();
		ProjectileEffect = nullptr;
	}
	AttackLength = 0.f;
}

void ASamsaraBattleUnit::MulticastImpact_Implementation(ASamsaraBattleUnit* Target, bool bGuard, bool bCritical)
{
	if (Target)
	{
		Target->PlayHit(Effects, GetActorLocation(), bGuard, bCritical);
	}
}

void ASamsaraBattleUnit::PlayHit(const FSamsaraCharacterEffects& Attacker, const FVector& From, bool bGuard, bool bCritical)
{
	if (!IsSeen())
	{
		return;
	}
	if (UParticleSystem* Impact = Attacker.Impact.Get())
	{
		const FVector Toward = (From - GetActorLocation()).GetSafeNormal2D();
		const FVector Location = GetActorLocation() + FVector(0.f, 0.f, HalfHeight * 1.2f) + Toward * Radius * 0.5f;
		UCascadeFunctionLibrary::SpawnEmitterAtLocation(this, Impact, Location, Toward.Rotation());
	}
	PlaySound(USamsaraBattleEffects::Get().HitSound);
	if (IsAlive()) // 쓰러졌으면 쓰러지는 목소리가 나온다
	{
		PlayVoice(bGuard ? Effects.GuardVoice : bCritical ? Effects.HeavyPainVoice : Effects.PainVoice);
	}
}

void ASamsaraBattleUnit::TickFootsteps()
{
	if (!Effects.bFootsteps)
	{
		return;
	}

	// 애니메이션에 발자국 표시가 없어서, 들렸던 발이 내려오다 멈추는 순간을 찾는다
	constexpr float MinDrop = 6.f;
	static const FName Feet[] = { TEXT("foot_l"), TEXT("foot_r") };
	for (int32 Foot = 0; Foot < 2; ++Foot)
	{
		const FVector Location = Mesh->GetBoneLocation(Feet[Foot]);
		const float Height = Location.Z - GetActorLocation().Z;
		const bool bStopped = Height >= FootHeight[Foot] - 0.2f;
		FootPeak[Foot] = FMath::Max(FootPeak[Foot], Height);
		FootHeight[Foot] = Height;
		if (!bStopped || FootPeak[Foot] - Height < MinDrop)
		{
			continue;
		}
		FootPeak[Foot] = Height;

		const USamsaraBattleEffects& Common = USamsaraBattleEffects::Get();
		PlaySound(Common.FootstepSound, Common.FootstepVolume);
		PlaySound(Common.ClothSound);
		if (Common.FootstepEffect && IsSeen())
		{
			const FVector Ground(Location.X, Location.Y, GetActorLocation().Z + 2.f);
			TWeakObjectPtr<UParticleSystemComponent> Dust = UCascadeFunctionLibrary::SpawnEmitterAtLocation(this, Common.FootstepEffect, Ground,
				GetActorRotation(), FVector(Common.FootstepEffectScale));
			// 계속 나오는 이펙트라도 걸음마다 잠깐만 나오게 한다
			FTimerHandle Timer;
			GetWorldTimerManager().SetTimer(Timer, FTimerDelegate::CreateLambda([Dust]()
			{
				if (Dust.IsValid())
				{
					Dust->DeactivateSystem();
				}
			}), 0.2f, false);
		}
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
