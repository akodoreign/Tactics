#include "ReleaseCheck.h"

#include "Portraits.h"
#include "AudioDevice.h"
#include "BattleController.h"
#include "Engine/World.h"
#include "HAL/PlatformProperties.h"
#include "HAL/PlatformTime.h"
#include "ISubmixBufferListener.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

#include <atomic>

using namespace FiveBells;

/** Remembers the loudest sample that has gone to the speakers. */
class FPeakListener : public ISubmixBufferListener
{
public:
	std::atomic<float> Peak = 0.f;

	virtual void OnNewSubmixBuffer(const USoundSubmix*, float* Audio, int32 Num, int32, const int32, double) override
	{
		float Loudest = Peak.load();
		for (int32 I = 0; I < Num; ++I)
		{
			Loudest = FMath::Max(Loudest, FMath::Abs(Audio[I]));
		}
		Peak.store(Loudest);
	}

	virtual const FString& GetListenerName() const override
	{
		static const FString Name(TEXT("FiveBellsReleaseCheck"));
		return Name;
	}
};

bool UReleaseCheck::ShouldCreateSubsystem(UObject* Outer) const
{
	FString Path;
	const UWorld* World = Cast<UWorld>(Outer);
	return Super::ShouldCreateSubsystem(Outer) && World && World->IsGameWorld() && FParse::Value(FCommandLine::Get(), TEXT("ReleaseCheck="), Path);
}

void UReleaseCheck::Check(const FString& What, bool bOk) const
{
	FFileHelper::SaveStringToFile(FString::Printf(TEXT("%s %s\n"), bOk ? TEXT("ok    ") : TEXT("FAILED"), *What), *File, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
		&IFileManager::Get(), FILEWRITE_Append);
}

void UReleaseCheck::Next()
{
	++Step;
	Since = FPlatformTime::Seconds();
}

void UReleaseCheck::Shot(const TCHAR* Name) const
{
	FScreenshotRequest::RequestScreenshot(FPaths::GetPath(File) / Name, true, false);
}

void UReleaseCheck::CheckData(const ABattleController& Game)
{
	Check(TEXT("is a packaged game: ") + FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()), FPlatformProperties::RequiresCookedData());
	Check(TEXT("portraits load"), PortraitOf(TEXT("Arai Kanae")) != nullptr);
	const FSlateBrush* Alive = LivingOf(TEXT("Arai Kanae"), {}, FLife());
	Check(TEXT("and come alive"), Alive && Alive != PortraitOf(TEXT("Arai Kanae")));
	Check(TEXT("figures are there"), FPaths::FileExists(FPaths::ProjectContentDir() / TEXT("Data/Figures/sayo.fig")));
	Check(TEXT("campaign data loads ") + Game.LoadError, Game.LoadError.IsEmpty() && Game.Data.Chapters.Num() > 0);
	for (const FString& Name : Game.Data.Road())
	{
		FChapter Chapter;
		FString Error;
		const bool bOk = LoadChapterFile(Name, 1, Chapter, Error);
		Check(Name + TEXT(" loads ") + Error, bOk);
	}
	Check(TEXT("settings are read"), Game.Settings.Master == 1); // Package.ps1 wrote this, to keep the check quiet
}

void UReleaseCheck::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld& World = GetWorldRef();
	ABattleController* Game = Cast<ABattleController>(World.GetFirstPlayerController());
	if (!Game || Step < 0)
	{
		return;
	}
	const FString SavePath = FPaths::ProjectSavedDir() / TEXT("SaveGames/Campaign.json");
	const double Waited = FPlatformTime::Seconds() - Since;
	switch (Step)
	{
	case 0:
	{
		FParse::Value(FCommandLine::Get(), TEXT("ReleaseCheck="), File);
		FString UserDir;
		if (!FParse::Value(FCommandLine::Get(), TEXT("UserDir="), UserDir))
		{
			Check(TEXT("needs -UserDir, to stay away from the player's saves"), false);
			Step = -1;
			Game->QuitGame();
			return;
		}
		FApp::SetUnfocusedVolumeMultiplier(1.f); // there is no window to have the focus
		if (FAudioDevice* Audio = World.GetAudioDeviceRaw())
		{
			Listener = MakeShared<FPeakListener, ESPMode::ThreadSafe>();
			Audio->RegisterSubmixBufferListener(Listener.ToSharedRef(), Audio->GetMainSubmixObject());
		}
		Check(TEXT("has a sound device"), Listener.IsValid());
		Next();
		break;
	}
	case 1: // let the scene settle and the music be made
		if (Waited < 8.0)
		{
			break;
		}
		CheckData(*Game);
		if (Game->CanContinue())
		{
			Check(TEXT("the save outlives the game"), Game->Campaign.Completed.Num() == 1);
			Check(TEXT("so do the settings"), Game->Settings.Speed == 1);
			Game->ContinueGame();
			Check(TEXT("and goes on at camp"), Game->Screen == EScreen::Camp);
			Step = 3;
			Next();
			break;
		}
		Shot(TEXT("title.png"));
		Next();
		break;
	case 20: // every battle there is, one after the other, until somebody has won it
		if (Game->Screen == EScreen::Story)
		{
			Game->NextLine();
		}
		else if (Game->Screen == EScreen::Choosing && !Game->IsAuto())
		{
			Game->ToggleAuto();
		}
		else if (Game->Screen == EScreen::Finished || Waited > 150.0 || !bBattleSeen)
		{
			if (bBattleSeen)
			{
				const bool bEnded = Game->Screen == EScreen::Finished;
				Check(FString::Printf(TEXT("%s plays to an end: %s in round %d, %.0f s"), *Ways[Way], !bEnded ? TEXT("none") : Game->Battle().Outcome == EOutcome::Victory ? TEXT("won") : TEXT("lost"), Game->Battle().Round, Waited), bEnded);
				++Way;
			}
			bBattleSeen = true;
			if (!Ways.IsValidIndex(Way))
			{
				Check(FString::Printf(TEXT("%d battles played"), Ways.Num()), Ways.Num() >= 24);
				UGameplayStatics::SetGlobalTimeDilation(&World, 1.f);
				Step = 5;
				Since = FPlatformTime::Seconds();
				break;
			}
			Check(Ways[Way] + TEXT(" opens"), Game->StartChapter(Ways[Way]));
			Since = FPlatformTime::Seconds();
		}
		break;
	case 2:
		if (Waited < 1.0)
		{
			break;
		}
		if (FParse::Param(FCommandLine::Get(), TEXT("EveryBattle")))
		{
			Ways = Game->Data.Road();
			UGameplayStatics::SetGlobalTimeDilation(&World, 20.f);
			Step = 20;
			break;
		}
		Game->NewGame();
		Game->StartNewGame(EDifficulty::Steady);
		Check(TEXT("a new game starts"), Game->Screen == EScreen::Story);
		UGameplayStatics::SetGlobalTimeDilation(&World, 10.f);
		Next();
		break;
	case 3: // play the first chapter through
		if (Game->Screen == EScreen::Story)
		{
			Game->NextLine();
		}
		else if (Game->Screen == EScreen::Choosing && !Game->IsAuto())
		{
			if (!bBattleSeen)
			{
				bBattleSeen = true;
				Check(TEXT("the battle is on"), Game->IsBattle() && Game->Battle().Units.Num() > 0);
				Shot(TEXT("battle_opens.png")); // is everything there from the first moment?
				BattleSince = FPlatformTime::Seconds();
				break;
			}
			if (FPlatformTime::Seconds() - BattleSince < 4.0)
			{
				break;
			}
			if (!bBattleShot)
			{
				bBattleShot = true;
				Game->ToggleDanger(); // to see the marked tiles too
				Shot(TEXT("battle.png"));
				BattleSince = FPlatformTime::Seconds() - 3.0;
				break;
			}
			if (Game->bDanger)
			{
				Game->ToggleDanger();
			}
			Game->ToggleAuto();
		}
		else if (Game->Screen == EScreen::Finished && Game->Battle().Outcome == EOutcome::Defeat && Tries++ < 8)
		{
			Game->Retry();
		}
		else if (Game->Screen == EScreen::Finished || Waited > 200.0)
		{
			Game->MakeCamp();
			Check(TEXT("chapter 1 can be won"), Game->Screen == EScreen::Camp);
			FCampaign Saved;
			FString Error;
			Check(TEXT("it is saved in ") + FPaths::ConvertRelativePathToFull(SavePath) + TEXT(" ") + Error, ReadSave(SavePath, Saved, Error) == ELoad::Loaded && Saved.Completed.Num() == 1);
			Game->StepSetting(ESetting::Speed, 1);
			Check(TEXT("settings are saved"), ReadSettings(FPaths::ProjectSavedDir() / TEXT("Settings.json")) == Game->Settings && Game->Settings.Speed == 1);
			UGameplayStatics::SetGlobalTimeDilation(&World, 1.f);
			Next();
		}
		break;
	case 4:
		if (Waited > 4.0)
		{
			Shot(TEXT("camp.png"));
			const float Peak = Listener ? Listener->Peak.load() : 0.f;
			Check(FString::Printf(TEXT("sound reaches the output, loudest sample %.4f"), Peak), Peak > 0.0005f);
			Next();
		}
		break;
	default:
		if (Waited > 1.5)
		{
			if (Listener)
			{
				if (FAudioDevice* Audio = World.GetAudioDeviceRaw())
				{
					Audio->UnregisterSubmixBufferListener(Listener.ToSharedRef(), Audio->GetMainSubmixObject());
				}
				Listener.Reset();
			}
			Check(TEXT("done"), true);
			Step = -1;
			Game->QuitGame();
		}
		break;
	}
}
