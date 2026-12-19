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

	SpawnDeckCharacters();
	SetupCameraAndUI();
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

void ASamsaraLobbyGameMode::SpawnDeckCharacters()
{
	const USamsaraGameInstance* GI = GetGameInstance<USamsaraGameInstance>();
	if (!GI)
	{
		return;
	}

	const int32 Count = FMath::Min(GI->SelectedDeck.Num(), USamsaraGameInstance::MaxDeckSize);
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
			Character->ApplyDeckCharacter(GI->SelectedDeck[Index]);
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

	LobbyWidget = CreateWidget<USamsaraLobbyWidget>(PC, USamsaraLobbyWidget::StaticClass());
	LobbyWidget->AddToViewport();

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(LobbyWidget->TakeWidget());
	PC->SetInputMode(InputMode);
	PC->bShowMouseCursor = true;
}
