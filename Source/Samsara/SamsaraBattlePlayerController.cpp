#include "SamsaraBattlePlayerController.h"
#include "SamsaraBattleGameMode.h"
#include "SamsaraBattleUnit.h"
#include "Components/InputComponent.h"
#include "Engine/World.h"

void ASamsaraBattlePlayerController::BeginPlay()
{
	Super::BeginPlay();

	bShowMouseCursor = true;
	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
}

ASamsaraBattleGameMode* ASamsaraBattlePlayerController::GetBattle() const
{
	return GetWorld()->GetAuthGameMode<ASamsaraBattleGameMode>();
}

void ASamsaraBattlePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	auto Bind = [this](const FKey& Key, TFunction<void(ASamsaraBattleGameMode&)> Action)
	{
		FInputKeyBinding Binding(FInputChord(Key), IE_Pressed);
		Binding.KeyDelegate.GetDelegateForManualSet().BindWeakLambda(this, [this, Action]()
		{
			if (ASamsaraBattleGameMode* Battle = GetBattle())
			{
				Action(*Battle);
			}
		});
		InputComponent->KeyBindings.Add(MoveTemp(Binding));
	};

	const FKey Numbers[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Numbers); ++Index)
	{
		Bind(Numbers[Index], [Index](ASamsaraBattleGameMode& Battle) { Battle.SelectUnit(Index + 1); });
	}
	Bind(EKeys::Q, [](ASamsaraBattleGameMode& Battle) { Battle.BeginMoveTargeting(); });
	Bind(EKeys::F, [](ASamsaraBattleGameMode& Battle) { Battle.BeginSkillTargeting(ESamsaraSkillSlot::Basic); });
	Bind(EKeys::E, [](ASamsaraBattleGameMode& Battle) { Battle.BeginSkillTargeting(ESamsaraSkillSlot::SkillE); });
	Bind(EKeys::R, [](ASamsaraBattleGameMode& Battle) { Battle.BeginSkillTargeting(ESamsaraSkillSlot::SkillR); });
	Bind(EKeys::T, [](ASamsaraBattleGameMode& Battle) { Battle.BeginSkillTargeting(ESamsaraSkillSlot::Ultimate); });
	Bind(EKeys::SpaceBar, [](ASamsaraBattleGameMode& Battle) { Battle.ExecuteTurn(); });
	Bind(EKeys::LeftMouseButton, [this](ASamsaraBattleGameMode&) { HandleClick(); });
}

bool ASamsaraBattlePlayerController::GetPointUnderCursor(FVector& OutPoint) const
{
	FHitResult Hit;
	if (!GetHitResultUnderCursor(ECC_Visibility, false, Hit))
	{
		return false;
	}
	const ASamsaraBattleUnit* Unit = Cast<ASamsaraBattleUnit>(Hit.GetActor());
	OutPoint = Unit ? Unit->GetFootLocation() : FVector(Hit.ImpactPoint);
	return true;
}

void ASamsaraBattlePlayerController::HandleClick()
{
	FVector Point;
	ASamsaraBattleGameMode* Battle = GetBattle();
	if (Battle && Battle->GetTargeting() != ESamsaraTargeting::None && GetPointUnderCursor(Point))
	{
		Battle->ConfirmPoint(Point);
	}
}
