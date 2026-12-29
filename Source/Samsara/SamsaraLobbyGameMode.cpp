#include "SamsaraLobbyGameMode.h"
#include "SamsaraGameInstance.h"
#include "SamsaraLobbyCharacter.h"
#include "SamsaraLobbyWidget.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

ASamsaraLobbyGameMode::ASamsaraLobbyGameMode()
{
	DefaultPawnClass = nullptr; // 로비는 고정 카메라 + UI 조작
}

void ASamsaraLobbyGameMode::BeginPlay()
{
	Super::BeginPlay();

	RefreshLineup();
	SetupCameraAndUI();

	if (USamsaraGameInstance* GI = GetGameInstance<USamsaraGameInstance>())
	{
		DecksChangedHandle = GI->OnDecksChanged.AddUObject(this, &ASamsaraLobbyGameMode::RefreshLineup);
	}
}

void ASamsaraLobbyGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (USamsaraGameInstance* GI = GetGameInstance<USamsaraGameInstance>())
	{
		GI->OnDecksChanged.Remove(DecksChangedHandle);
	}
	Super::EndPlay(EndPlayReason);
}

float ASamsaraLobbyGameMode::FindGroundZ(const FVector& Location) const
{
	FHitResult Hit;
	const FVector Start = Location + FVector(0.f, 0.f, 2000.f);
	const FVector End = Location - FVector(0.f, 0.f, 2000.f);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility))
	{
		return Hit.ImpactPoint.Z;
	}
	return Location.Z;
}

void ASamsaraLobbyGameMode::RefreshLineup()
{
	for (ASamsaraLobbyCharacter* Old : SpawnedCharacters)
	{
		if (Old)
		{
			Old->Destroy();
		}
	}
	SpawnedCharacters.Reset();

	const USamsaraGameInstance* GI = GetGameInstance<USamsaraGameInstance>();
	const USamsaraDeckConfig* Config = GI ? GI->GetDeckConfig() : nullptr;
	const FSamsaraDeck* Deck = GI ? GI->GetSelectedDeck() : nullptr;
	if (!Config || !Deck)
	{
		return;
	}

	// 빈 칸은 건너뛰고 편성된 캐릭터만 한 줄로 세운다
	TArray<const FSamsaraCharacterDef*> Members;
	for (const FSamsaraDeckSlot& DeckSlot : Deck->Slots)
	{
		if (const FSamsaraCharacterDef* Def = Config->FindCharacter(DeckSlot.CharacterId))
		{
			Members.Add(Def);
		}
	}

	const int32 Count = FMath::Min(Members.Num(), USamsaraGameInstance::MaxDeckSize);
	const float FirstOffset = -0.5f * LineupSpacing * (Count - 1);

	for (int32 Index = 0; Index < Count; ++Index)
	{
		FVector Location = LineupCenter + FVector(0.f, FirstOffset + LineupSpacing * Index, 0.f);
		Location.Z = FindGroundZ(Location);

		// 카메라(-X 방향)를 바라보게 세운다
		const FRotator Facing(0.f, 180.f, 0.f);

		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ASamsaraLobbyCharacter* Character = GetWorld()->SpawnActor<ASamsaraLobbyCharacter>(Location, Facing, Params))
		{
			Character->ApplyCharacter(*Members[Index]);
			SpawnedCharacters.Add(Character);
		}
	}
}

void ASamsaraLobbyGameMode::SetupCameraAndUI()
{
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ACameraActor* Camera = GetWorld()->SpawnActor<ACameraActor>(CameraLocation, CameraRotation, Params))
	{
		Camera->GetCameraComponent()->SetConstraintAspectRatio(false);
		PC->SetViewTarget(Camera);
	}

	LobbyWidget = CreateWidget<USamsaraLobbyWidget>(PC, USamsaraUserWidget::LoadWidgetClass<USamsaraLobbyWidget>(SamsaraWidgetPaths::Lobby));
	LobbyWidget->AddToViewport();

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(LobbyWidget->TakeWidget());
	PC->SetInputMode(InputMode);
	PC->bShowMouseCursor = true;
}
