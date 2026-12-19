#include "SamsaraGameInstance.h"
#include "Kismet/GameplayStatics.h"

void USamsaraGameInstance::Init()
{
	Super::Init();

	// 덱 편성 기능이 아직 없으므로, 최대 인원(6명)의 플레이스홀더 덱을 기본 선택 덱으로 둔다.
	if (SelectedDeck.IsEmpty())
	{
		const FLinearColor Colors[MaxDeckSize] = {
			FLinearColor(0.85f, 0.25f, 0.25f),
			FLinearColor(0.25f, 0.55f, 0.90f),
			FLinearColor(0.30f, 0.75f, 0.40f),
			FLinearColor(0.90f, 0.75f, 0.25f),
			FLinearColor(0.65f, 0.40f, 0.85f),
			FLinearColor(0.85f, 0.85f, 0.85f),
		};

		for (int32 Index = 0; Index < MaxDeckSize; ++Index)
		{
			FSamsaraDeckCharacter& Character = SelectedDeck.AddDefaulted_GetRef();
			Character.DisplayName = FText::Format(NSLOCTEXT("Samsara", "PlaceholderCharacter", "캐릭터 {0}"), Index + 1);
			Character.PlaceholderColor = Colors[Index];
		}
	}
}

void USamsaraGameInstance::OpenLobby()
{
	// 로비 맵의 World Settings 에 SamsaraLobbyGameMode 가 지정되어 있다.
	UGameplayStatics::OpenLevel(this, FName(*LobbyMap));
}
