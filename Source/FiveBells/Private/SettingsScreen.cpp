// The settings screen's side of the controller: opening, changing, keeping and applying what the player prefers.
#include "BattleController.h"

#include "GameSound.h"

#include "Components/InputComponent.h"
#include "Engine/Engine.h"
#include "Engine/UserInterfaceSettings.h"
#include "HAL/IConsoleManager.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/InputSettings.h"
#include "InputCoreTypes.h"
#include "UnrealEngine.h"

using namespace FiveBells;

void ABattleController::LoadSettings()
{
	Settings = ReadSettings(SettingsPath);
	ApplyWindow();
	ApplyLooks();
}

void ABattleController::OpenSettings()
{
	if (bSettingsOpen)
	{
		return;
	}
	bSettingsOpen = true;
	bPadBar = false;
	SettingsRow = 0;
	bAskLeave = false;
	SettingsNote.Reset();
	// Alt+Enter and F11 change the window too.
	Settings.bFullScreen = GSystemResolution.WindowMode != EWindowMode::Windowed;

	// This sits on top of the game's own keys and stops every one of them.
	SettingsInput = NewObject<UInputComponent>(this, UInputSettings::GetDefaultInputComponentClass());
	SettingsInput->bBlockInput = true;
	for (const FKey& Key : { EKeys::Escape, EKeys::O, EKeys::H, EKeys::Gamepad_FaceButton_Right, EKeys::Gamepad_Special_Right })
	{
		SettingsInput->BindKey(Key, IE_Pressed, this, &ABattleController::CloseSettings);
	}
	for (const FKey& Key : { EKeys::Enter, EKeys::Gamepad_FaceButton_Bottom })
	{
		SettingsInput->BindKey(Key, IE_Pressed, this, &ABattleController::PressSetting);
	}
	for (const EInputEvent Event : { IE_Pressed, IE_Repeat })
	{
		for (const FKey& Key : { EKeys::Up, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_LeftStick_Up })
		{
			SettingsInput->BindKey(Key, Event, this, &ABattleController::SettingUp);
		}
		for (const FKey& Key : { EKeys::Down, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_LeftStick_Down })
		{
			SettingsInput->BindKey(Key, Event, this, &ABattleController::SettingDown);
		}
		for (const FKey& Key : { EKeys::Left, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_LeftStick_Left })
		{
			SettingsInput->BindKey(Key, Event, this, &ABattleController::SettingLess);
		}
		for (const FKey& Key : { EKeys::Right, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_LeftStick_Right })
		{
			SettingsInput->BindKey(Key, Event, this, &ABattleController::SettingMore);
		}
	}
	PushInputComponent(SettingsInput);
}

void ABattleController::OpenGuide()
{
	bGuideAlone = !bSettingsOpen;
	OpenSettings();
	if (Guide.IsEmpty())
	{
		Guide = GuidePages();
	}
	bGuideOpen = true;
}

void ABattleController::ShowGuidePage(int32 Page)
{
	GuidePage = Guide.IsEmpty() ? 0 : (Page + Guide.Num()) % Guide.Num();
	UGameSound::Play(this, ESound::Page);
}

void ABattleController::CloseSettings()
{
	if (bGuideOpen)
	{
		bGuideOpen = false;
		if (!bGuideAlone)
		{
			return; // back to the settings
		}
	}
	if (bSettingsOpen)
	{
		bSettingsOpen = false;
		PopInputComponent(SettingsInput);
		SettingsInput = nullptr;
	}
}

void ABattleController::MoveSettingsRow(int32 Step)
{
	if (bGuideOpen)
	{
		ShowGuidePage(GuidePage + Step);
		return;
	}
	bAskLeave = false;
	const int32 Rows = static_cast<int32>(ESetting::Num) + (IsBattle() ? 3 : 2); // then Done, the rules, and Leave battle if there is one
	SettingsRow = (SettingsRow + Step + Rows) % Rows;
}

void ABattleController::StepSetting(ESetting Which, int32 Direction)
{
	SettingsRow = static_cast<int32>(Which);
	if (Which < ESetting::Num && Settings.Step(Which, Direction))
	{
		SettingsChanged();
		HearSetting(Which);
	}
}

void ABattleController::PressSetting()
{
	if (bGuideOpen)
	{
		ShowGuidePage(GuidePage + 1);
		return;
	}
	const ESetting Which = static_cast<ESetting>(SettingsRow);
	if (SettingsRow == static_cast<int32>(ESetting::Num) + 1)
	{
		OpenGuide();
		return;
	}
	if (Which > ESetting::Num)
	{
		LeaveBattle();
		return;
	}
	if (Which == ESetting::Num)
	{
		CloseSettings();
		return;
	}
	Settings.Cycle(Which);
	SettingsChanged();
	HearSetting(Which);
}

void ABattleController::SettingsChanged()
{
	SettingsNote = WriteSettings(SettingsPath, Settings) ? FString() : FString(TEXT("These could not be saved and will last until you quit."));
	ApplyWindow();
	ApplyLooks();
}

void ABattleController::ApplyLooks()
{
	// -LightGraphics and -TextSize=2 are for measuring and for pictures. They change nothing that is saved.
	const bool bLight = Settings.Graphics == 0 || FParse::Param(FCommandLine::Get(), TEXT("LightGraphics"));
	FSettings Shown = Settings;
	FParse::Value(FCommandLine::Get(), TEXT("TextSize="), Shown.Text);
	GetMutableDefault<UUserInterfaceSettings>()->ApplicationScale = Shown.TextScale();
	// Light leaves out bounced light, reflections, blur and the finest shadows, and draws fewer pixels. Full is what the engine had chosen.
	static TMap<FString, FString> Full;
	const TPair<const TCHAR*, int32> Lighter[] = { { TEXT("r.DynamicGlobalIlluminationMethod"), 0 }, { TEXT("r.ReflectionMethod"), 0 }, { TEXT("r.Shadow.Virtual.Enable"), 0 }, { TEXT("r.Shadow.MaxResolution"), 1024 },
		{ TEXT("r.DepthOfFieldQuality"), 0 }, { TEXT("r.VolumetricFog"), 0 }, { TEXT("r.ScreenPercentage"), 75 } };
	for (const TPair<const TCHAR*, int32>& One : Lighter)
	{
		IConsoleVariable* Found = IConsoleManager::Get().FindConsoleVariable(One.Key);
		if (Found && bLight && !Full.Contains(One.Key))
		{
			Full.Add(One.Key, Found->GetString());
			Found->Set(One.Value, ECVF_SetByCode);
		}
		else if (Found && !bLight && Full.Contains(One.Key))
		{
			Found->Set(*Full.FindAndRemoveChecked(One.Key), ECVF_SetByCode);
		}
	}
}

void ABattleController::ApplyWindow()
{
	const bool bFull = GSystemResolution.WindowMode != EWindowMode::Windowed;
	if (GIsEditor || bFull == Settings.bFullScreen)
	{
		return;
	}
	if (!Settings.bFullScreen)
	{
		FSystemResolution::RequestResolutionChange(WindowSize.X, WindowSize.Y, EWindowMode::Windowed);
		return;
	}
	const UGameUserSettings* Screen_ = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	const FIntPoint Desktop = Screen_ ? Screen_->GetDesktopResolution() : FIntPoint::ZeroValue;
	if (Desktop.GetMin() > 0)
	{
		WindowSize = FIntPoint(GSystemResolution.ResX, GSystemResolution.ResY);
		FSystemResolution::RequestResolutionChange(Desktop.X, Desktop.Y, EWindowMode::WindowedFullscreen);
	}
}
