#include "SamsaraWidgetBaker.h"
#include "SamsaraUserWidget.h"
#include "SamsaraBattleWidget.h"
#include "SamsaraDeckEditWidget.h"
#include "SamsaraLoadingWidget.h"
#include "SamsaraLobbyWidget.h"
#include "SamsaraPurchaseWidget.h"
#include "SamsaraShopWidget.h"

#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Blueprint/WidgetTree.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "WidgetBlueprint.h"
#endif

FString USamsaraWidgetBaker::BakeWidget(TSubclassOf<USamsaraUserWidget> WidgetClass, const FString& BlueprintPath, bool bOverwrite)
{
#if WITH_EDITOR
	if (!WidgetClass)
	{
		return TEXT("위젯 클래스가 없습니다.");
	}
	const FString AssetName = FPackageName::GetShortName(BlueprintPath);
	UPackage* Package = CreatePackage(*BlueprintPath);
	Package->FullyLoad();
	UWidgetBlueprint* Blueprint = FindObject<UWidgetBlueprint>(Package, *AssetName);
	if (Blueprint && !bOverwrite)
	{
		return FString::Printf(TEXT("%s: 이미 있어 그대로 둡니다."), *BlueprintPath);
	}
	if (!Blueprint)
	{
		Blueprint = Cast<UWidgetBlueprint>(FKismetEditorUtilities::CreateBlueprint(WidgetClass, Package, FName(*AssetName), BPTYPE_Normal,
			UWidgetBlueprint::StaticClass(), UWidgetBlueprintGeneratedClass::StaticClass()));
		if (!Blueprint)
		{
			return FString::Printf(TEXT("%s: 블루프린트를 만들지 못했습니다."), *BlueprintPath);
		}
		FAssetRegistryModule::AssetCreated(Blueprint);
	}
	else
	{
		// 덮어쓰기: 기존 위젯을 치워 같은 이름으로 다시 만들 수 있게 한다
		TArray<UWidget*> Old;
		Blueprint->WidgetTree->GetAllWidgets(Old);
		for (UWidget* Widget : Old)
		{
			Widget->Rename(nullptr, GetTransientPackage(), REN_DontCreateRedirectors | REN_NonTransactional);
		}
		Blueprint->WidgetTree->RootWidget = nullptr;
		Blueprint->WidgetVariableNameToGuidMap.Reset();
	}

	// C++ 기본 배치를 블루프린트의 위젯 트리에 그대로 만든다
	USamsaraUserWidget* Builder = NewObject<USamsaraUserWidget>(GetTransientPackage(), WidgetClass.Get());
	Builder->BuildDefaultLayout(Blueprint->WidgetTree);
	Builder->MarkAsGarbage();

	TArray<UWidget*> Widgets;
	Blueprint->WidgetTree->GetAllWidgets(Widgets);
	for (UWidget* Widget : Widgets)
	{
		// C++ 멤버와 이름이 같아도 부딪히지 않게 변수로 만들지 않는다 (C++는 이름으로 찾는다)
		Widget->bIsVariable = false;
		Widget->SetFlags(RF_Transactional);
		Blueprint->OnVariableAdded(Widget->GetFName());
	}

	FKismetEditorUtilities::CompileBlueprint(Blueprint);
	Package->MarkPackageDirty();

	FSavePackageArgs SaveArgs;
	SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
	const FString FileName = FPackageName::LongPackageNameToFilename(BlueprintPath, FPackageName::GetAssetPackageExtension());
	const bool bSaved = UPackage::SavePackage(Package, Blueprint, *FileName, SaveArgs);
	return FString::Printf(TEXT("%s: 위젯 %d개로 %s"), *BlueprintPath, Widgets.Num(), bSaved ? TEXT("저장했습니다.") : TEXT("만들었지만 저장하지 못했습니다."));
#else
	return TEXT("에디터에서만 만들 수 있습니다.");
#endif
}

FString USamsaraWidgetBaker::BakeAll(bool bOverwrite)
{
	TArray<FString> Results;
	// 구매창은 상점과 덱 편성 안에 들어가므로 먼저 만든다
	Results.Add(BakeWidget(USamsaraPurchaseWidget::StaticClass(), SamsaraWidgetPaths::Purchase, bOverwrite));
	Results.Add(BakeWidget(USamsaraLoadingWidget::StaticClass(), SamsaraWidgetPaths::Loading, bOverwrite));
	Results.Add(BakeWidget(USamsaraLobbyWidget::StaticClass(), SamsaraWidgetPaths::Lobby, bOverwrite));
	Results.Add(BakeWidget(USamsaraDeckEditWidget::StaticClass(), SamsaraWidgetPaths::DeckEdit, bOverwrite));
	Results.Add(BakeWidget(USamsaraShopWidget::StaticClass(), SamsaraWidgetPaths::Shop, bOverwrite));
	Results.Add(BakeWidget(USamsaraBattleWidget::StaticClass(), SamsaraWidgetPaths::Battle, bOverwrite));
	return FString::Join(Results, TEXT("\n"));
}
