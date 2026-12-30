// The parts of the scripted tour that play with a gamepad. There is no real pad: key events are fed in where the
// window would deliver them, so everything from the viewport down is exercised, but no driver or hardware.
#include "BattleController.h"

#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "PadCursor.h"
#include "SBattleHud.h"
#include "UnrealEngine.h"

using namespace FiveBells;

void ABattleController::TourPress(const FKey& Key)
{
	UGameViewportClient* View = GetWorld()->GetGameViewport();
	for (const EInputEvent Event : { IE_Pressed, IE_Released })
	{
		View->InputKey(FInputKeyEventArgs(View->Viewport, IPlatformInputDeviceMapper::Get().GetDefaultInputDevice(), Key, Event, FPlatformTime::Cycles64()));
	}
}

void ABattleController::TourCheck(const TCHAR* What, bool bOk) const
{
	UE_LOG(LogFiveBells, Display, TEXT("AutoShot check: %s %s"), What, bOk ? TEXT("ok") : TEXT("FAILED"));
}

/** The rest of the tour is played as if with a mouse that points at nothing. */
void ABattleController::TourPutDownPad()
{
	UsePad(false);
	Hovered = FIntPoint(-1, -1);
	RefreshMarks();
}

/** One step at a time, with a pause for the last one to take effect. True when all are done. */
bool ABattleController::RunTour(const TArray<TFunction<void()>>& Steps)
{
	if (Screen == EScreen::Watching && !bSettingsOpen)
	{
		ShotClock = 0.f;
		return false;
	}
	if (ShotClock < 0.4f)
	{
		return false;
	}
	ShotClock = 0.f;
	if (TourAt < Steps.Num())
	{
		Steps[TourAt++]();
		return false;
	}
	TourAt = 0;
	TourPutDownPad();
	return true;
}

bool ABattleController::TourTitle()
{
	return RunTour({
		[this]() { TourCheck(TEXT("title without a save"), Screen == EScreen::Title && !CanContinue()); TourPress(EKeys::Gamepad_Special_Right); },
		[this]() { TourCheck(TEXT("pad opens settings"), bSettingsOpen && bPad); TourPress(EKeys::Gamepad_DPad_Right); },
		[this]() { TourCheck(TEXT("pad changes the speed"), Settings.Speed == 1 && PlaySpeed() == 1.5f); TourPress(EKeys::Gamepad_DPad_Down); },
		[this]() { TourPress(EKeys::Gamepad_LeftStick_Right); },
		[this]() { TourCheck(TEXT("full screen is asked for"), Settings.bFullScreen && GSystemResolution.WindowMode == EWindowMode::WindowedFullscreen); TourPress(EKeys::Gamepad_DPad_Left); },
		[this]() { TourCheck(TEXT("and the window again"), !Settings.bFullScreen && GSystemResolution.WindowMode == EWindowMode::Windowed); TourPress(EKeys::Gamepad_LeftStick_Down); },
		[this]() { TourPress(EKeys::Gamepad_DPad_Left); },
		[this]()
		{
			TourCheck(TEXT("settings are kept in their own file"), Settings.Master == FSettings().Master - 1 && ReadSettings(SettingsPath) == Settings);
			Shot(TEXT("0b_settings"));
		},
		[this]() { TourPress(EKeys::Gamepad_FaceButton_Right); },
		[this]()
		{
			TourCheck(TEXT("pad closes settings"), !bSettingsOpen && Screen == EScreen::Title);
			Settings = FSettings();
			WriteSettings(SettingsPath, Settings);
			TourPress(EKeys::Gamepad_FaceButton_Bottom);
		},
		[this]() { TourCheck(TEXT("pad presses New game"), bAskNewGame); TourPress(EKeys::Gamepad_DPad_Down); },
		[this]() { Shot(TEXT("0c_difficulty")); },
		[this]() { TourPress(EKeys::Gamepad_FaceButton_Right); },
		[this]() { TourCheck(TEXT("pad goes back"), !bAskNewGame && Screen == EScreen::Title); TourPress(EKeys::Gamepad_FaceButton_Bottom); },
		[this]() { TourPress(EKeys::Gamepad_FaceButton_Bottom); },
		[this]() { TourCheck(TEXT("pad starts a Steady game"), Screen == EScreen::Story && Campaign.Difficulty == EDifficulty::Steady && RewindsLeft == 3); },
	});
}

/** Starts and ends with Sayo selected on their first tile. */
bool ABattleController::TourBattle()
{
	const FIntPoint Home(2, 5);
	const FIntPoint Goal(4, 5);
	return RunTour({
		[this]() { TourPress(EKeys::Gamepad_FaceButton_Right); },
		[this]() { TourCheck(TEXT("pad deselects"), Screen == EScreen::Choosing); TourPress(EKeys::Gamepad_RightShoulder); },
		[this]()
		{
			const FUnit* There = Battle().UnitAt(Hovered);
			TourCheck(TEXT("pad finds the next hero"), There && There->Id != 0 && There->Team == ETeam::Player);
			TourPress(EKeys::Gamepad_LeftShoulder);
		},
		[this, Home]() { TourCheck(TEXT("and the last one"), Hovered == Home); TourPress(EKeys::Gamepad_FaceButton_Bottom); },
		[this]() { TourCheck(TEXT("pad selects"), Screen == EScreen::Selected && Selected == 0); TourPress(EKeys::Gamepad_DPad_Right); },
		[this]() { TourPress(EKeys::Gamepad_LeftStick_Right); },
		[this, Goal]() { TourCheck(TEXT("pad moves the cursor"), Hovered == Goal); },
		[this]() { Shot(TEXT("2b_pad_cursor")); },
		[this]() { TourPress(EKeys::Gamepad_FaceButton_Bottom); },
		[this, Goal]() { TourCheck(TEXT("pad moves a hero"), Battle().Units[0].Pos == Goal && CanUndo()); TourPress(EKeys::Gamepad_FaceButton_Right); },
		[this, Home]() { TourCheck(TEXT("pad undoes it"), Battle().Units[0].Pos == Home && Screen == EScreen::Selected); TourPress(EKeys::Gamepad_FaceButton_Top); },
		[this]() { TourCheck(TEXT("pad reaches the buttons"), IsPadMenu() && Hud->HasPadFocus()); TourPress(EKeys::Gamepad_DPad_Right); },
		[this]() { Shot(TEXT("2c_pad_buttons")); },
		[this]() { TourPress(EKeys::Gamepad_Special_Right); },
		[this]() { TourCheck(TEXT("settings open in battle"), bSettingsOpen); TourPress(EKeys::Gamepad_FaceButton_Left); TourPress(EKeys::SpaceBar); TourPress(EKeys::E); },
		[this]()
		{
			TourCheck(TEXT("and hold the battle still"), bSettingsOpen && Screen == EScreen::Selected && !Battle().Units[0].bActed);
			Shot(TEXT("2d_battle_settings"));
		},
		[this]() { TourPress(EKeys::Escape); },
		[this]() { TourCheck(TEXT("back to the same moment"), !bSettingsOpen && Screen == EScreen::Selected && Selected == 0); },
	});
}

/** Starts with a target chosen and ends with the attack under way. */
bool ABattleController::TourAim()
{
	return RunTour({
		[this]() { TourStance = AimStance; TourPress(EKeys::Gamepad_DPad_Right); },
		[this]() { TourCheck(TEXT("pad changes stance"), AimStance != TourStance); TourPress(EKeys::Gamepad_DPad_Left); },
		[this]() { TourCheck(TEXT("and back"), AimStance == TourStance && Screen == EScreen::Aiming); },
	});
}

/** Spends one action at camp. */
bool ABattleController::TourCamp()
{
	return RunTour({
		[this]() { TourActions = Campaign.Actions; TourPress(EKeys::Gamepad_DPad_Up); },
		[this]() { TourPress(EKeys::Gamepad_DPad_Up); },
		[this]() { TourCheck(TEXT("pad moves through the camp"), Hud->HasPadFocus()); Shot(TEXT("8b_camp_pad")); },
		[this]() { TourPress(EKeys::Gamepad_DPad_Down); },
		[this]() { TourPress(EKeys::Gamepad_DPad_Down); },
		[this]() { TourPress(EKeys::Gamepad_FaceButton_Bottom); },
		[this]() { TourCheck(TEXT("pad spends a camp action"), Screen == EScreen::Camp && Campaign.Actions == TourActions - 1); },
	});
}
