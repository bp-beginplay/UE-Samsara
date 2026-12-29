#include "SamsaraLoadingGameMode.h"
#include "SamsaraGameInstance.h"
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
		LoadingWidget = CreateWidget<USamsaraLoadingWidget>(PC, USamsaraUserWidget::LoadWidgetClass<USamsaraLoadingWidget>(SamsaraWidgetPaths::Loading));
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
	if (PreloadHandle.IsValid() && !PreloadHandle->HasLoadCompleted())
	{
		PreloadHandle->CancelHandle();
	}
	PreloadHandle.Reset();
	Super::EndPlay(EndPlayReason);
}

void ASamsaraLoadingGameMode::StartPreload()
{
	TArray<FSoftObjectPath> Assets;

	if (const USamsaraGameInstance* GI = GetGameInstance<USamsaraGameInstance>())
	{
		// 로비 맵
		const FString PackageName = GI->LobbyMap;
		Assets.Emplace(PackageName + TEXT(".") + FPackageName::GetShortName(PackageName));

		// 캐릭터 메시와 대기 애니메이션 (로비와 덱 편성에서 사용)
		if (const USamsaraDeckConfig* Config = GI->GetDeckConfig())
		{
			for (const FSamsaraCharacterDef& Def : Config->Characters)
			{
				if (!Def.Mesh.IsNull())          Assets.Add(Def.Mesh.ToSoftObjectPath());
				if (!Def.IdleAnimation.IsNull()) Assets.Add(Def.IdleAnimation.ToSoftObjectPath());
				if (!Def.Icon.IsNull())          Assets.Add(Def.Icon.ToSoftObjectPath());
			}
			for (const FSamsaraWeaponDef& Def : Config->Weapons)
			{
				if (!Def.Icon.IsNull()) Assets.Add(Def.Icon.ToSoftObjectPath());
			}
		}
	}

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
	if (USamsaraGameInstance* GI = GetGameInstance<USamsaraGameInstance>())
	{
		GI->PreloadedAssets = PreloadHandle; // 로비로 넘어가도 언로드되지 않게
	}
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
