#include "SamsaraLoadingGameMode.h"
#include "SamsaraGameInstance.h"
#include "SamsaraLobbyCharacter.h"
#include "SamsaraLoadingWidget.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

ASamsaraLoadingGameMode::ASamsaraLoadingGameMode()
{
	DefaultPawnClass = nullptr; // 로딩화면에는 조작할 폰이 없다
}

void ASamsaraLoadingGameMode::BeginPlay()
{
	Super::BeginPlay();

	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (PC)
	{
		LoadingWidget = CreateWidget<USamsaraLoadingWidget>(PC, USamsaraLoadingWidget::StaticClass());
		LoadingWidget->OnStartGameClicked.AddDynamic(this, &ASamsaraLoadingGameMode::HandleStartGame);
		LoadingWidget->AddToViewport();

		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(LoadingWidget->TakeWidget());
		PC->SetInputMode(InputMode);
		PC->bShowMouseCursor = true;
	}

	StartPreload();
}

void ASamsaraLoadingGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(ProgressTimer);
	if (PreloadHandle.IsValid())
	{
		PreloadHandle->CancelHandle();
		PreloadHandle.Reset();
	}
	Super::EndPlay(EndPlayReason);
}

void ASamsaraLoadingGameMode::StartPreload()
{
	TArray<FSoftObjectPath> Assets;

	// 로비 맵
	if (const USamsaraGameInstance* GI = GetGameInstance<USamsaraGameInstance>())
	{
		const FString PackageName = GI->LobbyMap;
		Assets.Emplace(PackageName + TEXT(".") + FPackageName::GetShortName(PackageName));
	}

	// 로비에 세울 캐릭터 모형
	ASamsaraLobbyCharacter::GetPreloadAssets(Assets);

	PreloadHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(
		Assets, FStreamableDelegate::CreateUObject(this, &ASamsaraLoadingGameMode::HandlePreloadFinished));

	if (!PreloadHandle.IsValid() || PreloadHandle->HasLoadCompleted())
	{
		HandlePreloadFinished();
		return;
	}

	GetWorldTimerManager().SetTimer(ProgressTimer, this, &ASamsaraLoadingGameMode::UpdateProgress, 0.1f, true);
}

void ASamsaraLoadingGameMode::UpdateProgress()
{
	if (LoadingWidget && PreloadHandle.IsValid())
	{
		LoadingWidget->SetProgress(PreloadHandle->GetProgress());
	}
}

void ASamsaraLoadingGameMode::HandlePreloadFinished()
{
	GetWorldTimerManager().ClearTimer(ProgressTimer);
	if (LoadingWidget)
	{
		LoadingWidget->SetReady(true);
	}
}

void ASamsaraLoadingGameMode::HandleStartGame()
{
	if (USamsaraGameInstance* GI = GetGameInstance<USamsaraGameInstance>())
	{
		GI->OpenLobby();
	}
}
