// Samsara - 위젯 블루프린트로 배치를 고칠 수 있는 UI 위젯의 공통 부모
//
// 화면 배치는 Content/UI/Widgets 의 위젯 블루프린트(WBP_...)에 있다. 디자이너에서 위치, 크기, 색, 글꼴을 바꾸면 된다.
// C++는 블루프린트에 놓인 위젯을 이름으로 찾아 내용을 채우고 버튼을 연결한다. 그래서 이름이 붙은 위젯
// (예: TurnText, StartButton)은 이름을 바꾸거나 지우면 안 된다. 위젯을 감싸거나 다른 패널로 옮기는 것은 괜찮다.
// 블루프린트가 없으면 C++에 적힌 기본 배치로 그린다. 기본 배치는 블루프린트를 처음 만들 때도 쓴다.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "SamsaraUserWidget.generated.h"

/** 각 화면의 위젯 블루프린트 경로 */
namespace SamsaraWidgetPaths
{
	inline const TCHAR* Loading = TEXT("/Game/UI/Widgets/WBP_Loading");
	inline const TCHAR* Lobby = TEXT("/Game/UI/Widgets/WBP_Lobby");
	inline const TCHAR* DeckEdit = TEXT("/Game/UI/Widgets/WBP_DeckEdit");
	inline const TCHAR* Shop = TEXT("/Game/UI/Widgets/WBP_Shop");
	inline const TCHAR* Purchase = TEXT("/Game/UI/Widgets/WBP_Purchase");
	inline const TCHAR* Battle = TEXT("/Game/UI/Widgets/WBP_Battle");
}

UCLASS(Abstract)
class SAMSARA_API USamsaraUserWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 기본 배치를 Tree에 만든다. 위젯 블루프린트를 처음 만들 때 쓴다 */
	void BuildDefaultLayout(UWidgetTree* Tree);

	/** 블루프린트 경로(예: /Game/UI/Widgets/WBP_Battle)의 위젯 클래스. 블루프린트가 없으면 Fallback */
	static UClass* LoadWidgetClass(const TCHAR* BlueprintPath, UClass* Fallback);

	template <typename T>
	static TSubclassOf<T> LoadWidgetClass(const TCHAR* BlueprintPath)
	{
		return LoadWidgetClass(BlueprintPath, T::StaticClass());
	}

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

	/** C++ 기본 배치. 이름이 필요한 위젯은 Make / Named 로 이름을 붙인다. 게임 데이터에 기대지 않는다 */
	virtual void BuildLayout() {}

	/** 블루프린트든 기본 배치든, 놓인 위젯을 이름으로 찾아 멤버에 넣고 버튼을 연결한다. 처음 한 번 */
	virtual void BindLayout() {}

	/** 이름으로 위젯을 찾는다. 없으면 로그를 남기고 nullptr */
	UWidget* FindNamed(FName Name) const;

	template <typename T>
	T* Find(FName Name) const
	{
		return Cast<T>(FindNamed(Name));
	}

	template <typename T>
	T* Make(FName Name, TSubclassOf<T> Class = T::StaticClass())
	{
		return WidgetTree->ConstructWidget<T>(Class, Name);
	}

	/** 이미 만든 위젯에 이름을 붙인다 */
	template <typename T>
	T* Named(T* Widget, FName Name)
	{
		RenameWidget(Widget, Name);
		return Widget;
	}

private:
	static void RenameWidget(UWidget* Widget, FName Name);

	bool bLayoutBound = false;
};
