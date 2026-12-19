#include "SamsaraLobbyCharacter.h"
#include "Animation/AnimationAsset.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"

ASamsaraLobbyCharacter::ASamsaraLobbyCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	// 파라곤 캐릭터 메시는 +Y 를 바라보므로 액터 정면(+X)에 맞춰 -90도 돌린다.
	Mesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	Mesh->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
}

void ASamsaraLobbyCharacter::ApplyCharacter(const FSamsaraCharacterDef& Character)
{
#if WITH_EDITOR
	SetActorLabel(Character.DisplayName.ToString());
#endif

	Mesh->SetSkeletalMeshAsset(Character.Mesh.LoadSynchronous());
	if (UAnimationAsset* Idle = Character.IdleAnimation.LoadSynchronous())
	{
		Mesh->PlayAnimation(Idle, true);
	}
}
