// Samsara - 전투 UI: 현재 턴과 남은 시간, 유닛별 번호/이름/체력, 조작 안내, 결과

#pragma once

#include "CoreMinimal.h"
#include "SamsaraUserWidget.h"
#include "SamsaraBattleWidget.generated.h"

class ASamsaraBattleGameState;
class ASamsaraBattlePlayerController;
class ASamsaraBattleUnit;
class UBorder;
class UButton;
class UImage;
class USamsaraButton;
class UUniformGridPanel;
class UCanvasPanel;
class UProgressBar;
class UTextBlock;
class UVerticalBox;

/** 좌측 하단의 유닛 선택 버튼 */
USTRUCT()
struct FSamsaraUnitButton
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<ASamsaraBattleUnit> Unit;

	UPROPERTY()
	TObjectPtr<USamsaraButton> Button;

	/** 조종 중이면 금색 테두리 */
	UPROPERTY()
	TObjectPtr<UBorder> Frame;

	UPROPERTY()
	TObjectPtr<UProgressBar> HealthBar;

	UPROPERTY()
	TObjectPtr<UTextBlock> Name;
};

/** 우측 하단의 행동 버튼. 누르면 같은 키를 누른 것과 같다 */
UENUM()
enum class ESamsaraActionButton : uint8
{
	SkillE,
	SkillR,
	Ultimate,
	Basic,
	Move,
	Execute,
	Cancel,
};

USTRUCT()
struct FSamsaraActionButton
{
	GENERATED_BODY()

	ESamsaraActionButton Action = ESamsaraActionButton::Basic;

	UPROPERTY()
	TObjectPtr<USamsaraButton> Button;

	/** 고르는 중이면 금색 테두리 */
	UPROPERTY()
	TObjectPtr<UBorder> Frame;
};

/** 한 팀의 시너지 창 */
USTRUCT()
struct FSamsaraSynergyView
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UBorder> Panel;

	UPROPERTY()
	TObjectPtr<UVerticalBox> List;

	/** 창에 마지막으로 센 유닛들 */
	UPROPERTY()
	TArray<TObjectPtr<ASamsaraBattleUnit>> Units;
};

/** 유닛 머리 위 표시 */
USTRUCT()
struct FSamsaraUnitLabel
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<ASamsaraBattleUnit> Unit;

	UPROPERTY()
	TObjectPtr<UVerticalBox> Box;

	UPROPERTY()
	TObjectPtr<UTextBlock> Popup;

	UPROPERTY()
	TObjectPtr<UProgressBar> HealthBar;

	UPROPERTY()
	TObjectPtr<UTextBlock> HealthText;
};

UCLASS()
class SAMSARA_API USamsaraBattleWidget : public USamsaraUserWidget
{
	GENERATED_BODY()

protected:
	virtual void BuildLayout() override;
	virtual void BindLayout() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	/** 위젯 블루프린트에서 꼭 필요한 위젯을 모두 찾았는지 */
	bool bLayoutReady = false;

	/** 아직 표시가 없는 유닛의 표시를 만든다 (유닛은 하나씩 복제되어 온다) */
	void BuildUnitLabels(const ASamsaraBattleGameState& Battle);
	UTextBlock* AddText(const FVector2D& Anchor, int32 Size, const FLinearColor& Color, const TCHAR* Name);

	UFUNCTION()
	void HandleLobbyClicked();

	/** 내 팀 유닛의 선택 버튼. 유닛이 복제되어 오거나 (혼자 조작할 때) 팀이 바뀌면 다시 만든다 */
	void UpdateUnitButtons(const ASamsaraBattleGameState& Battle, const ASamsaraBattlePlayerController& Player);
	void HandleUnitButtonClicked(int32 Number);

	void BuildActionButtons();
	void UpdateActionButtons(const ASamsaraBattleGameState& Battle, const ASamsaraBattlePlayerController& Player);
	void HandleActionButtonClicked(int32 Action);

	UPROPERTY(Transient)
	TObjectPtr<UBorder> ActionButtonPanel;

	UPROPERTY(Transient)
	TArray<FSamsaraActionButton> ActionButtons;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> UnitButtonPanel;

	UPROPERTY(Transient)
	TObjectPtr<UUniformGridPanel> UnitButtonGrid;

	UPROPERTY(Transient)
	TArray<FSamsaraUnitButton> UnitButtons;

	void BuildCover();
	/** 로딩과 동전 던지기 동안 화면 전체를 가린다 */
	void UpdateCover(const ASamsaraBattleGameState* Battle, const ASamsaraBattlePlayerController* Player);

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Cover;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CoverTitle;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CoverText;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Coin;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CoinText;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> Root;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TurnText;

	/** 팀의 특성별 인원 수와 시너지 단계. 좌측 중앙은 우리 팀, 우측 중앙은 상대 팀 */
	void BuildSynergy(const TCHAR* PanelName, const TCHAR* ListName, const FText& Title, bool bLeft);
	/** 유닛이 복제되어 오거나 (혼자 조작할 때) 팀이 바뀌면 다시 채운다 */
	void UpdateSynergy(FSamsaraSynergyView& View, const ASamsaraBattleGameState& Battle, int32 Team);

	UPROPERTY(Transient)
	FSamsaraSynergyView MySynergy;

	UPROPERTY(Transient)
	FSamsaraSynergyView EnemySynergy;

	/** 중앙 하단: 조종 중인 유닛의 얼굴, 체력, 스탯 */
	void BuildUnitInfo();
	void UpdateUnitInfo(const ASamsaraBattleUnit* Unit);

	UPROPERTY(Transient)
	TObjectPtr<UBorder> UnitInfoPanel;

	UPROPERTY(Transient)
	TObjectPtr<UImage> UnitInfoFace;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> UnitInfoName;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> UnitInfoHealthBar;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> UnitInfoHealthText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> UnitInfoStats;

	UPROPERTY(Transient)
	TObjectPtr<UImage> UnitInfoWeapon;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> UnitInfoNoWeapon;

	/** 얼굴 이미지를 마지막으로 넣은 유닛 */
	UPROPERTY(Transient)
	TObjectPtr<const ASamsaraBattleUnit> UnitInfoShown;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NoticeText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ResultText;

	UPROPERTY(Transient)
	TObjectPtr<UButton> LobbyButton;

	UPROPERTY(Transient)
	TArray<FSamsaraUnitLabel> Labels;
};
