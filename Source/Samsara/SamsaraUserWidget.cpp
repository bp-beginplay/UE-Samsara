#include "SamsaraUserWidget.h"
#include "Components/Widget.h"

DEFINE_LOG_CATEGORY_STATIC(LogSamsaraUI, Log, All);

void USamsaraUserWidget::BuildDefaultLayout(UWidgetTree* Tree)
{
	WidgetTree = Tree;
	BuildLayout();
}

UClass* USamsaraUserWidget::LoadWidgetClass(const TCHAR* BlueprintPath, UClass* Fallback)
{
	// /Game/UI/Widgets/WBP_Battle -> /Game/UI/Widgets/WBP_Battle.WBP_Battle_C
	const FString Path = BlueprintPath;
	const FString ClassPath = FString::Printf(TEXT("%s.%s_C"), *Path, *FPackageName::GetShortName(Path));
	if (UClass* Class = LoadClass<UUserWidget>(nullptr, *ClassPath, nullptr, LOAD_NoWarn | LOAD_Quiet))
	{
		if (!Fallback || Class->IsChildOf(Fallback))
		{
			return Class;
		}
		UE_LOG(LogSamsaraUI, Warning, TEXT("%s 의 부모가 %s 가 아니라 C++ 기본 배치를 씁니다."), *Path, *Fallback->GetName());
	}
	return Fallback;
}

TSharedRef<SWidget> USamsaraUserWidget::RebuildWidget()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}
	if (!WidgetTree->RootWidget)
	{
		// 위젯 블루프린트가 없거나 비어 있으면 C++ 기본 배치
		BuildLayout();
	}
	if (!bLayoutBound)
	{
		bLayoutBound = true;
		BindLayout();
	}
	return Super::RebuildWidget();
}

UWidget* USamsaraUserWidget::FindNamed(FName Name) const
{
	UWidget* Widget = WidgetTree ? WidgetTree->FindWidget(Name) : nullptr;
	if (!Widget)
	{
		UE_LOG(LogSamsaraUI, Error, TEXT("%s: '%s' 위젯이 없습니다. 위젯 블루프린트에서 이름을 바꾸거나 지웠는지 확인하세요."), *GetClass()->GetName(), *Name.ToString());
	}
	return Widget;
}

void USamsaraUserWidget::RenameWidget(UWidget* Widget, FName Name)
{
	if (Widget && Widget->GetFName() != Name)
	{
		Widget->Rename(*Name.ToString(), nullptr, REN_DontCreateRedirectors | REN_NonTransactional);
	}
}
