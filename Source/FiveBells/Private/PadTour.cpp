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
		[this]() { TourPress(EKeys::Gamepad_DPad_Down); },
		[this]() { TourPress(EKeys::Gamepad_DPad_Down); },
		[this]() { TourPress(EKeys::Gamepad_DPad_Left); },
		[this]()
		{
			TourCheck(TEXT("settings are kept in their own file"), Settings.Master == FSettings().Master - 1 && ReadSettings(SettingsPath) == Settings);
			Shot(TEXT("0b_settings"));
		},
		[this]() { OpenGuide(); TourPress(EKeys::Gamepad_DPad_Down); },
		[this]() { TourCheck(TEXT("pad turns the pages of the rules"), bGuideOpen && GuidePage == 1); Shot(TEXT("0d_guide1")); },
		[this]() { TourPress(EKeys::Gamepad_DPad_Down); },
		[this]() { TourPress(EKeys::Gamepad_DPad_Down); },
		[this]() { TourPress(EKeys::Gamepad_DPad_Down); },
		[this]() { TourPress(EKeys::Gamepad_DPad_Down); },
		[this]() { TourPress(EKeys::Gamepad_DPad_Down); },
		[this]() { Shot(TEXT("0d_guide6")); },
		[this]() { TourPress(EKeys::Gamepad_FaceButton_Right); },
		[this]() { TourCheck(TEXT("and goes back to the settings"), !bGuideOpen && bSettingsOpen); GuidePage = 0; },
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

/** Starts and ends with Kanae selected on their first tile. */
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
		[this]()
		{
			const FUnit* Foe = Battle().Units.FindByPredicate([](const FUnit& U) { return U.Team == ETeam::Enemy && U.IsActive(); });
			TourCheck(TEXT("there is a foe to look at"), Foe != nullptr);
			PadTo(Foe ? Foe->Pos : Hovered);
		},
		[]() {},
		[this]() { Shot(TEXT("2g_foe_temper")); },
		[this]()
		{
			// A captain about to use an art, for the picture only.
			FUnit* Captain = Chapter.Battle.Units.FindByPredicate([](const FUnit& U) { return U.Team == ETeam::Enemy && U.bLeader; });
			TourCheck(TEXT("the captain has an art"), Captain && Captain->Art.Kind != EArt::None);
			Captain->bArtReady = true;
			PadTo(Captain->Pos);
		},
		[]() {},
		[this]() { Shot(TEXT("2h_captain_ready")); },
		[this]()
		{
			for (FUnit& U : Chapter.Battle.Units) { U.bArtReady = false; }
		},
		[this, Goal]() { PadTo(Goal); },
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
		[this]() { TourCheck(TEXT("pad moves through the camp"), Hud->HasPadFocus()); Shot(TEXT("8b_camp_pad")); },
		[this]() { TourPress(EKeys::Gamepad_FaceButton_Bottom); },
		[this]() { TourCheck(TEXT("pad opens another page of the camp"), CampTab != 0 && Campaign.Actions == TourActions); ShowCampTab(0); },
		[this]() { TourPress(EKeys::Gamepad_FaceButton_Bottom); },
		[this]() { TourCheck(TEXT("pad spends a camp action"), Screen == EScreen::Camp && Campaign.Actions == TourActions - 1); },
	});
}

/** When a stage begins with words, takes a picture once in each chapter and reads on. True while it is busy. */
bool ABattleController::TourStageWords()
{
	if (Screen != EScreen::Story || Battle().Outcome != EOutcome::Ongoing)
	{
		return false;
	}
	if (TourPlace != Battle().Stage)
	{
		TourPlace = Battle().Stage;
		ShotClock = 0.f;
	}
	if (TouredStage != ChapterName)
	{
		if (ShotClock > 1.8f) // the banner has gone
		{
			Shot(*FString::Printf(TEXT("13_%s_stage"), *ChapterName));
			TouredStage = ChapterName;
			ShotClock = 0.f;
		}
	}
	else if (ShotClock > 0.5f)
	{
		TourCheck(TEXT("the second stage has begun"), Battle().Stage == 2 && Battle().Later.IsEmpty());
		TourPlace = 0;
		while (Screen == EScreen::Story) { NextLine(); }
		ShotClock = 0.f;
	}
	return true;
}

/** Starts on the result of the last battle, won, and rings the bell. */
bool ABattleController::TourRing()
{
	return RunTour({
		[this]() { TourPress(EKeys::Gamepad_DPad_Right); },
		[this]() { TourPress(EKeys::Gamepad_DPad_Left); },
		[this]() { TourCheck(TEXT("the last battle offers the bell"), Screen == EScreen::Finished && IsLastBattle() && Hud->HasPadFocus()); Shot(TEXT("15_ring_the_bell")); },
		[this]() { TourPress(EKeys::Gamepad_FaceButton_Bottom); },
		[this]() { TourCheck(TEXT("pad rings the bell"), Screen == EScreen::Story && bAtEnding && Campaign.HasEnded(Data)); },
	});
}

/** From the closing scene through every page to the title, then from the finished save to the closing scene again. */
bool ABattleController::TourEnding()
{
	return RunTour({
		[this]() { TourPlace = Story.Num(); TourPress(EKeys::Escape); },
		[this]() { TourCheck(TEXT("settings open in the closing scene"), bSettingsOpen); TourPress(EKeys::SpaceBar); TourPress(EKeys::Gamepad_FaceButton_Left); },
		[this]() { TourCheck(TEXT("and hold the scene still"), bSettingsOpen && Story.Num() == TourPlace); TourPress(EKeys::Escape); },
		[this]() { TourCheck(TEXT("back to the same line"), !bSettingsOpen && Screen == EScreen::Story && bAtEnding && Story.Num() == TourPlace && BellRings == 0); TourPress(EKeys::Gamepad_FaceButton_Bottom); },
		[this]()
		{
			TourCheck(TEXT("pad reads on"), Story.Num() == TourPlace - 1);
			TourCheck(TEXT("the new bell rings, over the warm piece"), BellRings == 1 && PieceNow() == EMusic::Camp);
			while (Story.Num() > 1) { NextLine(); }
			TourPress(EKeys::Gamepad_FaceButton_Bottom);
		},
		[this]()
		{
			TourPlace = Pages.Num();
			TourCheck(TEXT("and only once"), BellRings == 1 && PieceNow() == EMusic::Camp);
			TourCheck(TEXT("ending pages"), Screen == EScreen::Ending && Pages.Num() >= 3 && Hud->HasPadFocus());
			Shot(TEXT("17_ending_metals"));
		},
		[this]() { TourPress(EKeys::Escape); },
		[this]() { TourCheck(TEXT("settings open over a page"), bSettingsOpen); TourPress(EKeys::Escape); },
		[this]() { TourPress(EKeys::Gamepad_Special_Right); },
		[this]() { TourCheck(TEXT("from the pad too"), bSettingsOpen && bPad); TourPress(EKeys::Gamepad_DPad_Down); },
		[this]() { TourPress(EKeys::Gamepad_FaceButton_Right); },
		[this]() { TourCheck(TEXT("back to the same page"), !bSettingsOpen && Screen == EScreen::Ending && Pages.Num() == TourPlace); TourPress(EKeys::Gamepad_FaceButton_Bottom); },
		[this]() { TourCheck(TEXT("pad turns the page"), Screen == EScreen::Ending && Pages.Num() == TourPlace - 1); Shot(TEXT("18_ending_heroes")); },
		[this]()
		{
			while (Pages.Num() > 1 && Pages[0].Heading != TEXT("Together")) { NextPage(); }
			TourCheck(TEXT("somebody grew close on the way"), Pages[0].Heading == TEXT("Together") && Pages[0].Lines.Num() > 0);
		},
		[this]() { Shot(TEXT("19_ending_together")); },
		[this]()
		{
			TourSave = CampaignToJson(Campaign);
			GatherEveryone();
			PlayEnding(Data.Ending);
			while (Screen == EScreen::Story) { NextLine(); }
			TourCheck(TEXT("a place for everyone at the end"), Roster.Num() == 23 && Stage->Figures.Num() == Roster.Num());
		},
		[]() {},
		[this]() { Shot(TEXT("20_ending_everyone")); },
		[this]()
		{
			bool bNewer = false;
			CampaignFromJson(TourSave, Campaign, bNewer);
			PlayEnding(Data.Ending);
			while (Screen == EScreen::Story) { NextLine(); }
			TourCheck(TEXT("back to the page"), Screen == EScreen::Ending);
		},
		[this]()
		{
			while (Pages.Num() > 1) { NextPage(); }
			TourSave = CampaignToJson(Campaign);
			TourPress(EKeys::Gamepad_FaceButton_Bottom);
		},
		[this]() { TourCheck(TEXT("the last page leads to the title"), Screen == EScreen::Title && CanContinue() && Hud->HasPadFocus()); TourPress(EKeys::Gamepad_FaceButton_Bottom); },
		[this]() { TourCheck(TEXT("Continue tells the ending again"), Screen == EScreen::Story && bAtEnding && CampaignToJson(Campaign) == TourSave); },
	});
}
