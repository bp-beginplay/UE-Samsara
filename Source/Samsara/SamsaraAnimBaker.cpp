#include "SamsaraAnimBaker.h"
#include "SamsaraUnitAnimInstance.h"

#if WITH_EDITOR
#include "AnimGraphNode_BlendListByInt.h"
#include "AnimGraphNode_Root.h"
#include "AnimGraphNode_SequencePlayer.h"
#include "AnimGraphNode_Slot.h"
#include "Animation/AnimBlueprint.h"
#include "Animation/AnimBlueprintGeneratedClass.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphSchema.h"
#include "EdGraphSchema_K2.h"
#include "K2Node_VariableGet.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

namespace
{
	UEdGraphPin* FindPinChecked(UEdGraphNode* Node, const TCHAR* Name, TArray<FString>& Errors)
	{
		UEdGraphPin* Pin = Node ? Node->FindPin(Name) : nullptr;
		if (!Pin)
		{
			Errors.Add(FString::Printf(TEXT("%s 에 %s 핀이 없습니다"), Node ? *Node->GetName() : TEXT("(없음)"), Name));
		}
		return Pin;
	}

	void Link(UEdGraphPin* From, UEdGraphPin* To, TArray<FString>& Errors)
	{
		if (From && To && !From->GetSchema()->TryCreateConnection(From, To))
		{
			Errors.Add(FString::Printf(TEXT("%s -> %s 연결 실패"), *From->PinName.ToString(), *To->PinName.ToString()));
		}
	}

	/** 클래스 변수를 읽는 노드 */
	UK2Node_VariableGet* AddVariable(UEdGraph* Graph, FName Variable, int32 X, int32 Y)
	{
		FGraphNodeCreator<UK2Node_VariableGet> Creator(*Graph);
		UK2Node_VariableGet* Node = Creator.CreateNode();
		Node->VariableReference.SetSelfMember(Variable);
		Node->NodePosX = X;
		Node->NodePosY = Y;
		Creator.Finalize();
		return Node;
	}

	/** Sequence 를 변수로 받는 애니메이션 재생 노드 */
	UAnimGraphNode_SequencePlayer* AddPlayer(UEdGraph* Graph, FName Variable, bool bLoop, int32 Y, TArray<FString>& Errors)
	{
		FGraphNodeCreator<UAnimGraphNode_SequencePlayer> Creator(*Graph);
		UAnimGraphNode_SequencePlayer* Player = Creator.CreateNode();
		Player->Node.SetLoopAnimation(bLoop);
		Player->NodePosX = -400;
		Player->NodePosY = Y;
		Creator.Finalize();

		for (FOptionalPinFromProperty& Option : Player->ShowPinForProperties)
		{
			if (Option.PropertyName == TEXT("Sequence"))
			{
				Option.bShowPin = true;
			}
		}
		Player->ReconstructNode();

		UK2Node_VariableGet* Get = AddVariable(Graph, Variable, -700, Y + 40);
		Link(Get->FindPin(Variable), FindPinChecked(Player, TEXT("Sequence"), Errors), Errors);
		return Player;
	}
}
#endif

FString USamsaraAnimBaker::BakeCharacterAnimBlueprint(bool bOverwrite)
{
#if WITH_EDITOR
	const FString Path = TEXT("/Game/Animation/ABP_SamsaraCharacter");
	const FString AssetName = FPackageName::GetShortName(Path);
	UPackage* Package = CreatePackage(*Path);
	Package->FullyLoad();
	if (UAnimBlueprint* Existing = FindObject<UAnimBlueprint>(Package, *AssetName))
	{
		if (!bOverwrite)
		{
			return Path + TEXT(": 이미 있어 그대로 둡니다.");
		}
		Existing->Rename(nullptr, GetTransientPackage(), REN_DontCreateRedirectors | REN_NonTransactional);
	}

	UAnimBlueprint* Blueprint = Cast<UAnimBlueprint>(FKismetEditorUtilities::CreateBlueprint(USamsaraUnitAnimInstance::StaticClass(), Package, FName(*AssetName),
		BPTYPE_Normal, UAnimBlueprint::StaticClass(), UAnimBlueprintGeneratedClass::StaticClass()));
	if (!Blueprint)
	{
		return Path + TEXT(": 만들지 못했습니다.");
	}
	// 템플릿: 스켈레톤에 묶이지 않아 스켈레톤이 다른 모든 캐릭터가 함께 쓴다
	Blueprint->bIsTemplate = true;
	Blueprint->TargetSkeleton = nullptr;

	UEdGraph* AnimGraph = nullptr;
	for (UEdGraph* Graph : Blueprint->FunctionGraphs)
	{
		if (Graph && Graph->GetFName() == UEdGraphSchema_K2::GN_AnimGraph)
		{
			AnimGraph = Graph;
		}
	}
	UAnimGraphNode_Root* Root = nullptr;
	if (AnimGraph)
	{
		for (UEdGraphNode* Node : AnimGraph->Nodes)
		{
			Root = Root ? Root : Cast<UAnimGraphNode_Root>(Node);
		}
	}
	if (!Root)
	{
		return Path + TEXT(": AnimGraph 를 찾지 못했습니다.");
	}

	TArray<FString> Errors;
	UAnimGraphNode_SequencePlayer* Idle = AddPlayer(AnimGraph, GET_MEMBER_NAME_CHECKED(USamsaraUnitAnimInstance, IdleAnimation), true, -300, Errors);
	UAnimGraphNode_SequencePlayer* Move = AddPlayer(AnimGraph, GET_MEMBER_NAME_CHECKED(USamsaraUnitAnimInstance, MoveAnimation), true, -50, Errors);
	UAnimGraphNode_SequencePlayer* Dead = AddPlayer(AnimGraph, GET_MEMBER_NAME_CHECKED(USamsaraUnitAnimInstance, DeathAnimation), false, 200, Errors);

	// 0 대기, 1 이동, 2 쓰러짐. 다시 고르면 처음부터 재생한다 (쓰러짐이 매번 처음부터 나오게)
	FGraphNodeCreator<UAnimGraphNode_BlendListByInt> BlendCreator(*AnimGraph);
	UAnimGraphNode_BlendListByInt* Blend = BlendCreator.CreateNode();
	Blend->NodePosX = -50;
	Blend->NodePosY = -50;
	BlendCreator.Finalize();
	while (!Blend->FindPin(TEXT("BlendPose_2")))
	{
		Blend->AddPinToBlendList();
	}
	if (FByteProperty* Mode = CastField<FByteProperty>(FAnimNode_BlendListBase::StaticStruct()->FindPropertyByName(TEXT("ChildUpateMode"))))
	{
		Mode->SetPropertyValue_InContainer(&Blend->Node, static_cast<uint8>(EBlendListChildUpdateMode::ResetChildOnActivate));
	}
	else if (FEnumProperty* EnumMode = CastField<FEnumProperty>(FAnimNode_BlendListBase::StaticStruct()->FindPropertyByName(TEXT("ChildUpateMode"))))
	{
		EnumMode->GetUnderlyingProperty()->SetIntPropertyValue(EnumMode->ContainerPtrToValuePtr<void>(&Blend->Node), static_cast<int64>(EBlendListChildUpdateMode::ResetChildOnActivate));
	}
	else
	{
		Errors.Add(TEXT("ChildUpateMode 를 찾지 못했습니다"));
	}

	Link(FindPinChecked(Idle, TEXT("Pose"), Errors), FindPinChecked(Blend, TEXT("BlendPose_0"), Errors), Errors);
	Link(FindPinChecked(Move, TEXT("Pose"), Errors), FindPinChecked(Blend, TEXT("BlendPose_1"), Errors), Errors);
	Link(FindPinChecked(Dead, TEXT("Pose"), Errors), FindPinChecked(Blend, TEXT("BlendPose_2"), Errors), Errors);
	const FName PoseIndex = GET_MEMBER_NAME_CHECKED(USamsaraUnitAnimInstance, PoseIndex);
	Link(AddVariable(AnimGraph, PoseIndex, -400, -420)->FindPin(PoseIndex), FindPinChecked(Blend, TEXT("ActiveChildIndex"), Errors), Errors);

	// 공격은 C++ 이 이 슬롯으로 한 번 재생한다
	FGraphNodeCreator<UAnimGraphNode_Slot> SlotCreator(*AnimGraph);
	UAnimGraphNode_Slot* Slot = SlotCreator.CreateNode();
	Slot->Node.SlotName = USamsaraUnitAnimInstance::ActionSlot;
	Slot->NodePosX = 250;
	Slot->NodePosY = -50;
	SlotCreator.Finalize();

	Link(FindPinChecked(Blend, TEXT("Pose"), Errors), FindPinChecked(Slot, TEXT("Source"), Errors), Errors);
	Link(FindPinChecked(Slot, TEXT("Pose"), Errors), FindPinChecked(Root, TEXT("Result"), Errors), Errors);
	Root->NodePosX = 550;
	Root->NodePosY = -50;

	FKismetEditorUtilities::CompileBlueprint(Blueprint);
	FAssetRegistryModule::AssetCreated(Blueprint);
	Package->MarkPackageDirty();

	FSavePackageArgs SaveArgs;
	SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
	const FString FileName = FPackageName::LongPackageNameToFilename(Path, FPackageName::GetAssetPackageExtension());
	const bool bSaved = UPackage::SavePackage(Package, Blueprint, *FileName, SaveArgs);
	const bool bCompiled = Blueprint->Status != BS_Error;
	return FString::Printf(TEXT("%s: %s, %s%s%s"), *Path, bCompiled ? TEXT("컴파일 성공") : TEXT("컴파일 오류"),
		bSaved ? TEXT("저장했습니다.") : TEXT("저장하지 못했습니다."), Errors.Num() ? TEXT(" 문제: ") : TEXT(""), *FString::Join(Errors, TEXT(", ")));
#else
	return TEXT("에디터에서만 만들 수 있습니다.");
#endif
}
