#include "SamsaraLobbyCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const TCHAR* BodyMeshPath = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
	const TCHAR* HeadMeshPath = TEXT("/Engine/BasicShapes/Sphere.Sphere");
	const TCHAR* ShapeMaterialPath = TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial");
}

ASamsaraLobbyCharacter::ASamsaraLobbyCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> BodyMesh(BodyMeshPath);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> HeadMesh(HeadMeshPath);

	// 기본 도형은 지름/높이 100cm, 원점이 가운데. 키 약 180cm 모형으로 맞춘다.
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(Root);
	Body->SetStaticMesh(BodyMesh.Object);
	Body->SetRelativeLocation(FVector(0.f, 0.f, 65.f));
	Body->SetRelativeScale3D(FVector(0.5f, 0.5f, 1.3f));
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Head = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Head"));
	Head->SetupAttachment(Root);
	Head->SetStaticMesh(HeadMesh.Object);
	Head->SetRelativeLocation(FVector(0.f, 0.f, 155.f));
	Head->SetRelativeScale3D(FVector(0.45f));
	Head->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ASamsaraLobbyCharacter::GetPreloadAssets(TArray<FSoftObjectPath>& OutAssets)
{
	OutAssets.Emplace(BodyMeshPath);
	OutAssets.Emplace(HeadMeshPath);
	OutAssets.Emplace(ShapeMaterialPath);
}

void ASamsaraLobbyCharacter::ApplyDeckCharacter(const FSamsaraDeckCharacter& Character)
{
	DeckCharacter = Character;
#if WITH_EDITOR
	SetActorLabel(Character.DisplayName.ToString());
#endif

	UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(nullptr, ShapeMaterialPath);
	if (!BaseMaterial)
	{
		return;
	}

	// BasicShapeMaterial 의 "Color" 파라미터로 캐릭터를 구분한다.
	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(BaseMaterial, this);
	Material->SetVectorParameterValue(TEXT("Color"), Character.PlaceholderColor);
	Body->SetMaterial(0, Material);
	Head->SetMaterial(0, Material);
}
