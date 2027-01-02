// Playing with a gamepad. On the board a cursor moves from tile to tile; everywhere else it moves from button to button.
#include "BattleController.h"

#include "Components/InputComponent.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "PadCursor.h"
#include "SBattleHud.h"

using namespace FiveBells;

void ABattleController::BindPad()
{
	InputComponent->BindKey(EKeys::Gamepad_FaceButton_Bottom, IE_Pressed, this, &ABattleController::PadPress);
	InputComponent->BindKey(EKeys::Gamepad_FaceButton_Right, IE_Pressed, this, &ABattleController::PadBack);
	InputComponent->BindKey(EKeys::Gamepad_FaceButton_Left, IE_Pressed, this, &ABattleController::WaitHere);
	InputComponent->BindKey(EKeys::Gamepad_FaceButton_Top, IE_Pressed, this, &ABattleController::PadBar);
	InputComponent->BindKey(EKeys::Gamepad_LeftShoulder, IE_Pressed, this, &ABattleController::PadLastHero);
	InputComponent->BindKey(EKeys::Gamepad_RightShoulder, IE_Pressed, this, &ABattleController::PadNextHero);
	InputComponent->BindKey(EKeys::Gamepad_LeftThumbstick, IE_Pressed, this, &ABattleController::TurnRight);
	InputComponent->BindKey(EKeys::Gamepad_RightThumbstick, IE_Pressed, this, &ABattleController::CycleZoom);
	InputComponent->BindKey(EKeys::Gamepad_Special_Left, IE_Pressed, this, &ABattleController::LookAtToll);
	InputComponent->BindKey(EKeys::Gamepad_LeftTrigger, IE_Pressed, this, &ABattleController::LookAtGoal);
	InputComponent->BindKey(EKeys::Gamepad_Special_Right, IE_Pressed, this, &ABattleController::OpenSettings);
	InputComponent->BindKey(EKeys::O, IE_Pressed, this, &ABattleController::OpenSettings);
	InputComponent->BindKey(EKeys::H, IE_Pressed, this, &ABattleController::OpenGuide);
	for (const EInputEvent Event : { IE_Pressed, IE_Repeat })
	{
		for (const FKey& Key : { EKeys::Gamepad_DPad_Up, EKeys::Gamepad_LeftStick_Up })
		{
			InputComponent->BindKey(Key, Event, this, &ABattleController::PadUp);
		}
		for (const FKey& Key : { EKeys::Gamepad_DPad_Down, EKeys::Gamepad_LeftStick_Down })
		{
			InputComponent->BindKey(Key, Event, this, &ABattleController::PadDown);
		}
		for (const FKey& Key : { EKeys::Gamepad_DPad_Left, EKeys::Gamepad_LeftStick_Left })
		{
			InputComponent->BindKey(Key, Event, this, &ABattleController::PadLeft);
		}
		for (const FKey& Key : { EKeys::Gamepad_DPad_Right, EKeys::Gamepad_LeftStick_Right })
		{
			InputComponent->BindKey(Key, Event, this, &ABattleController::PadRight);
		}
	}
}

/** Whatever was pressed last decides whether the mouse or the pad is in charge. */
bool ABattleController::InputKey(const FInputKeyEventArgs& Params)
{
	// A resting stick is never quite at zero, so a small push does not count.
	const bool bPushed = Params.Key.IsAnalog() ? FMath::Abs(Params.AmountDepressed) > 0.5f : Params.Event == IE_Pressed;
	if (bPushed && Params.Key.IsGamepadKey())
	{
		UsePad(true);
	}
	else if (bPushed && !Params.Key.IsAnalog())
	{
		UsePad(false);
	}
	return Super::InputKey(Params);
}

void ABattleController::UsePad(bool bUse)
{
	if (bPad != bUse)
	{
		bPad = bUse;
		bPadBar = false;
		bShowMouseCursor = !bUse;
		GetMousePosition(MouseAt.X, MouseAt.Y);
	}
}

bool ABattleController::IsPadMenu() const
{
	return bPad && !bSettingsOpen && (Screen == EScreen::Title || Screen == EScreen::Camp || Screen == EScreen::Finished || Screen == EScreen::Ending
		|| (bPadBar && (Screen == EScreen::Choosing || Screen == EScreen::Selected)));
}

void ABattleController::PadMove(FIntPoint Direction)
{
	if (IsPadMenu())
	{
		Hud->MovePad(Direction.X + Direction.Y);
	}
	else if (Screen == EScreen::Aiming)
	{
		PickStance(static_cast<EStance>((static_cast<int32>(AimStance) + 3 + Direction.X + Direction.Y) % 3));
	}
	else if (Stage && (Screen == EScreen::Choosing || Screen == EScreen::Selected))
	{
		PadTo(Battle().Grid.Contains(Hovered) ? StepTile(Battle().Grid, Hovered, Stage->OnBoard(Direction)) : PadStart());
	}
}

void ABattleController::PadTo(FIntPoint Tile)
{
	Hovered = Tile;
	Stage->FocusOn(Tile);
	RefreshMarks();
}

/** Where the cursor appears: the selected hero, or the first who can still act. */
FIntPoint ABattleController::PadStart() const
{
	const int32 Unit = Selected != INDEX_NONE ? Selected : NextReadyHero(Battle(), FIntPoint(-1, -1), 1);
	return Unit != INDEX_NONE ? Battle().Units[Unit].Pos : FIntPoint(Battle().Grid.Width / 2, Battle().Grid.Height / 2);
}

void ABattleController::PadHero(int32 Direction)
{
	if (Screen == EScreen::Choosing || (Screen == EScreen::Selected && !CanUndo()))
	{
		const int32 Unit = NextReadyHero(Battle(), Hovered, Direction);
		if (Unit != INDEX_NONE)
		{
			bPadBar = false;
			PadTo(Battle().Units[Unit].Pos);
		}
	}
}

void ABattleController::PadPress()
{
	if (IsPadMenu())
	{
		bPadBar = false;
		Hud->PressPad();
	}
	else if (Screen == EScreen::Story || Screen == EScreen::Aiming)
	{
		Confirm();
	}
	else
	{
		Click();
	}
}

void ABattleController::PadBack()
{
	if (bPadBar)
	{
		bPadBar = false;
	}
	else if (bAuto)
	{
		ToggleAuto();
	}
	else
	{
		Cancel();
	}
}

/** Puts the pad on the row of buttons below the board, or back on the board. */
void ABattleController::PadBar()
{
	bPadBar = !bPadBar && (Screen == EScreen::Choosing || Screen == EScreen::Selected);
}

void ABattleController::PadTick(float DeltaSeconds)
{
	if (!bPad || bSettingsOpen)
	{
		return;
	}
	FVector2D Mouse;
	if (GetMousePosition(Mouse.X, Mouse.Y) && FVector2D::Distance(Mouse, MouseAt) > 6.f)
	{
		UsePad(false);
		return;
	}
	if (!IsBattle())
	{
		return;
	}
	const FVector2D Stick(GetInputAnalogKeyState(EKeys::Gamepad_RightX), GetInputAnalogKeyState(EKeys::Gamepad_RightY));
	if (Stick.Size() > 0.2f)
	{
		Stage->PanCamera(Stick, DeltaSeconds);
	}
	if ((Screen == EScreen::Choosing || Screen == EScreen::Selected) && !bAuto && !Battle().Grid.Contains(Hovered))
	{
		PadTo(PadStart());
	}
}

FString ABattleController::Hint(const FString& Text) const
{
	int32 Open = INDEX_NONE;
	if (!bPad || !Text.EndsWith(TEXT(")")) || !Text.FindLastChar(TEXT('('), Open))
	{
		return Text;
	}
	const FString Key = Text.Mid(Open + 1, Text.Len() - Open - 2);
	// In a menu A presses whichever button is ringed, so no single one can claim it.
	const TCHAR* Button = Key == TEXT("Enter") && Screen == EScreen::Aiming ? TEXT(" (A)") : Key == TEXT("Esc") ? TEXT(" (B)") : Key == TEXT("Space") ? TEXT(" (X)") : TEXT("");
	return Text.Left(Open).TrimEnd() + Button;
}
