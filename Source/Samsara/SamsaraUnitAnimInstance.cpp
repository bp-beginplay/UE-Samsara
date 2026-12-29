#include "SamsaraUnitAnimInstance.h"
#include "SamsaraDeckTypes.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"

const FName USamsaraUnitAnimInstance::ActionSlot(TEXT("DefaultSlot"));
const TCHAR* USamsaraUnitAnimInstance::BlueprintPath = TEXT("/Game/Animation/ABP_SamsaraCharacter.ABP_SamsaraCharacter_C");

USamsaraUnitAnimInstance* USamsaraUnitAnimInstance::Apply(USkeletalMeshComponent* Mesh, const FSamsaraCharacterDef& Character)
{
	static TSubclassOf<UAnimInstance> BlueprintClass = LoadClass<UAnimInstance>(nullptr, BlueprintPath);
	if (!BlueprintClass)
	{
		UE_LOG(LogTemp, Error, TEXT("[Anim] %s 이 없습니다. 캐릭터가 기본 자세로 보입니다."), BlueprintPath);
		BlueprintClass = StaticClass();
	}
	Mesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	Mesh->SetAnimInstanceClass(BlueprintClass);

	USamsaraUnitAnimInstance* Anim = Cast<USamsaraUnitAnimInstance>(Mesh->GetAnimInstance());
	if (Anim)
	{
		Anim->IdleAnimation = Cast<UAnimSequenceBase>(Character.IdleAnimation.LoadSynchronous());
		Anim->MoveAnimation = Cast<UAnimSequenceBase>(Character.MoveAnimation.LoadSynchronous());
		Anim->AttackAnimation = Cast<UAnimSequenceBase>(Character.AttackAnimation.LoadSynchronous());
		Anim->DeathAnimation = Cast<UAnimSequenceBase>(Character.DeathAnimation.LoadSynchronous());
		Anim->SetPose(ESamsaraUnitPose::Idle);
	}
	return Anim;
}

void USamsaraUnitAnimInstance::SetPose(ESamsaraUnitPose NewPose)
{
	Pose = NewPose;
	PoseIndex = static_cast<int32>(NewPose);
	if (NewPose == ESamsaraUnitPose::Dead)
	{
		StopSlotAnimation(0.1f, ActionSlot);
	}
}

float USamsaraUnitAnimInstance::PlayAttack()
{
	if (!AttackAnimation)
	{
		return 0.f;
	}
	PlaySlotAnimationAsDynamicMontage(AttackAnimation, ActionSlot, 0.05f, 0.15f);
	return AttackAnimation->GetPlayLength();
}
