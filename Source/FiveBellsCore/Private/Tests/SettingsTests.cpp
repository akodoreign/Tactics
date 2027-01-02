#include "Campaign.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PadCursor.h"
#include "Settings.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace FiveBells;

#define FB_FINISH_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, "FiveBells." Name, EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

FB_FINISH_TEST(FSettingsTest, "Settings.Values")
bool FSettingsTest::RunTest(const FString&)
{
	FSettings S;
	TestEqual(TEXT("Normal speed"), S.PlaySpeed(), 1.f);
	TestFalse(TEXT("Nothing is slower than normal"), S.Step(ESetting::Speed, -1));
	TestTrue(TEXT("Faster"), S.Step(ESetting::Speed, 1) && S.Step(ESetting::Speed, 1));
	TestEqual(TEXT("Fast is double"), S.PlaySpeed(), 2.f);
	TestFalse(TEXT("There is an end"), S.Step(ESetting::Speed, 1));
	S.Cycle(ESetting::Speed);
	TestEqual(TEXT("Cycling comes round again"), S.Speed, 0);
	S.Cycle(ESetting::Window);
	TestTrue(TEXT("Full screen"), S.bFullScreen);
	S.Cycle(ESetting::Window);
	TestFalse(TEXT("and back"), S.bFullScreen);

	S.Master = 5;
	S.Music = 10;
	S.Effects = 4;
	TestEqual(TEXT("Master counts for music"), S.MusicGain(), 0.5f);
	TestEqual(TEXT("and for effects"), S.EffectsGain(), 0.2f);
	S.Master = 0;
	TestEqual(TEXT("Silence is silent"), S.MusicGain() + S.EffectsGain(), 0.f);
	TestEqual(TEXT("and says so"), S.ValueText(ESetting::Master), FString(TEXT("Off")));
	for (int32 I = 0; I < static_cast<int32>(ESetting::Num); ++I)
	{
		const FSettings Before = S;
		S.Cycle(static_cast<ESetting>(I));
		TestFalse(FString(SettingName(static_cast<ESetting>(I))) + TEXT(" can be changed"), S == Before);
	}
	return true;
}

FB_FINISH_TEST(FSettingsFileTest, "Settings.File")
bool FSettingsFileTest::RunTest(const FString&)
{
	const FString Dir = FPaths::AutomationTransientDir() / TEXT("FiveBellsSettings");
	const FString Path = Dir / TEXT("Settings.json");
	IFileManager::Get().DeleteDirectory(*Dir, false, true);
	TestTrue(TEXT("No file means defaults"), ReadSettings(Path) == FSettings());

	FSettings S;
	S.Speed = 2;
	S.bFullScreen = true;
	S.Graphics = 0;
	S.Text = 2;
	S.Master = 1;
	S.Music = 0;
	S.Effects = 10;
	S.bLessons = false;
	TestTrue(TEXT("Write"), WriteSettings(Path, S) && WriteSettings(Path, S));
	TestTrue(TEXT("Read back"), ReadSettings(Path) == S);
	TestFalse(TEXT("No half-written file stays"), IFileManager::Get().FileExists(*(Path + TEXT(".tmp"))));
	FFileHelper::SaveStringToFile(SettingsToJson(S).Left(20), *Path);
	TestTrue(TEXT("A damaged file means defaults"), ReadSettings(Path) == FSettings());

	const FSettings Partly = SettingsFromJson(TEXT("{\"speed\":7,\"master_volume\":2.5,\"music_volume\":\"3\",\"effects_volume\":4,\"full_screen\":1}"));
	FSettings Expected;
	Expected.Effects = 4;
	TestTrue(TEXT("Only good values are taken"), Partly == Expected);
	IFileManager::Get().DeleteDirectory(*Dir, false, true);
	return true;
}

FB_FINISH_TEST(FPadCursorTest, "Pad.Cursor")
bool FPadCursorTest::RunTest(const FString&)
{
	FBattle B;
	B.Grid.Width = 4;
	B.Grid.Height = 3;
	B.Grid.Tiles.Init(ETerrain::Plain, 12);
	TestEqual(TEXT("One step"), StepTile(B.Grid, FIntPoint(1, 1), FIntPoint(1, 0)), FIntPoint(2, 1));
	TestEqual(TEXT("The corner holds"), StepTile(B.Grid, FIntPoint(3, 2), FIntPoint(1, 1)), FIntPoint(3, 2));
	TestEqual(TEXT("From off the board, back onto it"), StepTile(B.Grid, FIntPoint(-1, -1), FIntPoint(-1, 0)), FIntPoint(0, 0));

	TestEqual(TEXT("An empty field has no heroes"), NextReadyHero(B, FIntPoint(0, 0), 1), static_cast<int32>(INDEX_NONE));
	for (int32 I = 0; I < 4; ++I)
	{
		FUnit& U = B.Units.AddDefaulted_GetRef();
		U.Id = I;
		U.Pos = FIntPoint(I, 0);
		U.Team = I == 1 ? ETeam::Enemy : ETeam::Player;
	}
	TestEqual(TEXT("The first hero, from an empty tile"), NextReadyHero(B, FIntPoint(0, 2), 1), 0);
	TestEqual(TEXT("or the last"), NextReadyHero(B, FIntPoint(0, 2), -1), 3);
	TestEqual(TEXT("Enemies are passed over"), NextReadyHero(B, FIntPoint(0, 0), 1), 2);
	TestEqual(TEXT("Round the end"), NextReadyHero(B, FIntPoint(3, 0), 1), 0);
	TestEqual(TEXT("and the other way"), NextReadyHero(B, FIntPoint(0, 0), -1), 3);
	B.Units[2].bAlly = true;
	TestEqual(TEXT("Allies move by themselves, so they are passed over"), NextReadyHero(B, FIntPoint(0, 0), 1), 3);
	B.Units[2].bAlly = false;
	B.Units[2].bActed = true;
	B.Units[3].bRetreated = true;
	TestEqual(TEXT("Only the ready count, even if it is the same one"), NextReadyHero(B, FIntPoint(0, 0), 1), 0);
	B.Units[0].bActed = true;
	TestEqual(TEXT("Nobody is ready"), NextReadyHero(B, FIntPoint(0, 0), 1), static_cast<int32>(INDEX_NONE));
	return true;
}

FB_FINISH_TEST(FPadChoiceTest, "Pad.Choices")
bool FPadChoiceTest::RunTest(const FString&)
{
	const TArray<bool> Usable = { false, true, false, true, false };
	TestEqual(TEXT("Down skips the disabled"), StepChoice(Usable, 1, 1), 3);
	TestEqual(TEXT("and goes round"), StepChoice(Usable, 3, 1), 1);
	TestEqual(TEXT("Up too"), StepChoice(Usable, 1, -1), 3);
	TestEqual(TEXT("Staying put"), StepChoice(Usable, 3, 0), 3);
	TestEqual(TEXT("The next one down, when a button goes dead"), StepChoice(Usable, 2, 0), 3);
	TestEqual(TEXT("or the last one up"), StepChoice(Usable, 9, 0), 3);
	TestEqual(TEXT("No buttons"), StepChoice({}, 0, 1), static_cast<int32>(INDEX_NONE));
	TestEqual(TEXT("None usable"), StepChoice({ false, false }, 0, 0), static_cast<int32>(INDEX_NONE));
	return true;
}

FB_FINISH_TEST(FDifficultyTest, "Campaign.Difficulty")
bool FDifficultyTest::RunTest(const FString&)
{
	const auto Load = [this](EDifficulty Difficulty, int32 Seed)
	{
		FChapter Ch;
		FString Error;
		if (!LoadChapterFile(TEXT("Chapter01"), Seed, Ch, Error))
		{
			AddError(Error);
		}
		FCampaign C;
		C.Difficulty = Difficulty;
		C.Prepare(Ch.Battle);
		return Ch.Battle;
	};
	FChapter Written;
	FString Error;
	LoadChapterFile(TEXT("Chapter01"), 1, Written, Error);
	const FBattle Gentle = Load(EDifficulty::Gentle, 1);
	const FBattle Steady = Load(EDifficulty::Steady, 1);
	const FBattle Harsh = Load(EDifficulty::Harsh, 1);
	for (int32 I = 0; I < Written.Battle.Units.Num(); ++I)
	{
		const FUnit& U = Written.Battle.Units[I];
		TestTrue(TEXT("Steady is the chapter as written"), Steady.Units[I].Stats.MaxHP == U.Stats.MaxHP && Steady.Units[I].Weapon.Hit == U.Weapon.Hit);
		const bool bFoe = U.Team == ETeam::Enemy;
		TestEqual(TEXT("Gentle foes tire sooner, heroes do not"), Gentle.Units[I].Stats.MaxHP < U.Stats.MaxHP, bFoe);
		TestEqual(TEXT("and miss more"), Gentle.Units[I].Weapon.Hit < U.Weapon.Hit, bFoe);
		TestEqual(TEXT("Harsh foes last longer"), Harsh.Units[I].Stats.MaxHP > U.Stats.MaxHP, bFoe);
		TestEqual(TEXT("because they are a level ahead, as this chapter asks"), Harsh.Units[I].Level, U.Level + (bFoe ? Written.Battle.HarshLevels : 0));
		FUnit Older = U;
		for (int32 L = U.Level; L < Harsh.Units[I].Level; ++L)
		{
			Older.LevelUp();
		}
		TestTrue(TEXT("and nothing else"), FMemory::Memcmp(&Harsh.Units[I].Stats, &Older.Stats, sizeof(FStats)) == 0 && Harsh.Units[I].Weapon.Hit == U.Weapon.Hit);
		TestEqual(TEXT("Everyone starts whole"), Harsh.Units[I].HP, Harsh.Units[I].Stats.MaxHP);
	}
	TestTrue(TEXT("The dead who rise later follow suit"), Gentle.UnrestedTemplate.Stats.MaxHP < Harsh.UnrestedTemplate.Stats.MaxHP);
	TestTrue(TEXT("Rewinds"), DifficultyInfo(EDifficulty::Gentle).Rewinds > 3 && DifficultyInfo(EDifficulty::Steady).Rewinds == 3 && DifficultyInfo(EDifficulty::Harsh).Rewinds < 3);

	for (const EDifficulty Difficulty : { EDifficulty::Gentle, EDifficulty::Harsh })
	{
		FChapter Plain, Changed;
		if (!LoadChapterFile(TEXT("Test/Escort"), 1, Plain, Error) || !LoadChapterFile(TEXT("Test/Escort"), 1, Changed, Error))
		{
			AddError(Error);
			return false;
		}
		// An armed ally too, so that hit has something to change.
		for (FChapter* Ch : { &Plain, &Changed })
		{
			FUnit Guest = Ch->Battle.Units[0];
			Guest.Id = Ch->Battle.Units.Num();
			Guest.bAlly = true;
			Ch->Battle.Units.Add(Guest);
		}
		FCampaign C;
		C.Difficulty = Difficulty;
		C.Prepare(Changed.Battle);
		int32 Allies = 0;
		for (int32 I = 0; I < Plain.Battle.Units.Num(); ++I)
		{
			const FUnit& Was = Plain.Battle.Units[I];
			const FUnit& Is = Changed.Battle.Units[I];
			const bool bSame = Is.Stats.MaxHP == Was.Stats.MaxHP && Is.HP == Was.HP && Is.Weapon.Hit == Was.Weapon.Hit;
			TestEqual(Was.Name + TEXT(" changes only if a foe"), !bSame, Was.Team == ETeam::Enemy);
			Allies += Was.bAlly ? 1 : 0;
		}
		TestEqual(TEXT("Allies were there to check"), Allies, 3);
	}

	constexpr int32 Runs = 20;
	TArray<int32> Wins, Retreats;
	for (int32 D = 0; D < static_cast<int32>(EDifficulty::Num); ++D)
	{
		Wins.Add(0);
		Retreats.Add(0);
		for (int32 Seed = 1; Seed <= Runs; ++Seed)
		{
			FBattle B = Load(static_cast<EDifficulty>(D), Seed);
			TArray<FBattleEvent> Events;
			while (B.Outcome == EOutcome::Ongoing && B.Round <= 60)
			{
				while (B.StepAutoPlay(Events)) {}
				B.EndPlayerPhase(Events);
				while (B.StepEnemyPhase(Events)) {}
				Events.Reset();
			}
			Wins.Last() += B.Outcome == EOutcome::Victory ? 1 : 0;
			for (const FUnit& U : B.Units)
			{
				Retreats.Last() += U.Team == ETeam::Player && U.bRetreated ? 1 : 0;
			}
		}
		AddInfo(FString::Printf(TEXT("Balance: chapter 1 on %s, auto-battle won %d of %d with %.1f hero retreats on average"),
			DifficultyInfo(static_cast<EDifficulty>(D)).Name, Wins[D], Runs, static_cast<float>(Retreats[D]) / Runs));
	}
	TestTrue(TEXT("Gentle costs the company less than Harsh"), Retreats[0] < Retreats[2] && Wins[0] >= Wins[2]);
	return true;
}

FB_FINISH_TEST(FOldSaveTest, "Campaign.OldSaves")
bool FOldSaveTest::RunTest(const FString&)
{
	// Written by the version 1 game. Keep this text as it is.
	const FString Old = TEXT("{\"version\": 1, \"completed\": [\"Chapter01\"], \"camping\": true, \"actions\": 2,")
		TEXT("\"heroes\": [{\"unit\": \"sayo\", \"level\": 3, \"xp\": 40, \"bruised\": true, \"trained\": false}, {\"unit\": \"gorou\", \"level\": 2, \"xp\": 5, \"bruised\": false, \"trained\": true}],")
		TEXT("\"bonds\": [{\"pair\": [\"sayo\", \"gorou\"], \"points\": 26, \"talks_seen\": 1, \"talked\": true}]}");
	FCampaign C;
	bool bNewer = true;
	TestTrue(TEXT("A version 1 save loads"), CampaignFromJson(Old, C, bNewer));
	TestFalse(TEXT("It is not newer"), bNewer);
	TestEqual(TEXT("It was played on what is now Steady"), C.Difficulty, EDifficulty::Steady);
	TestTrue(TEXT("Nothing else is lost"), C.Completed == TArray<FString>{ TEXT("Chapter01") } && C.bCamping && C.Actions == 2 && C.Heroes.Num() == 2
		&& C.Heroes[0].Level == 3 && C.Heroes[0].XP == 40 && C.Heroes[0].bBruised && C.Heroes[1].bTrained
		&& C.BondPoints(TEXT("sayo"), TEXT("gorou")) == 26 && C.Bonds[0].TalksSeen == 1 && C.Bonds[0].bTalked);
	const FString New = CampaignToJson(C);
	TestTrue(TEXT("It is saved again as version 2"), New.Contains(TEXT("\"version\": 2")) && New.Contains(TEXT("\"difficulty\": \"steady\"")));

	for (int32 D = 0; D < static_cast<int32>(EDifficulty::Num); ++D)
	{
		C.Difficulty = static_cast<EDifficulty>(D);
		FCampaign Back;
		TestTrue(TEXT("Every difficulty is kept"), CampaignFromJson(CampaignToJson(C), Back, bNewer) && Back.Difficulty == C.Difficulty);
	}
	TestFalse(TEXT("An unknown difficulty is refused"), CampaignFromJson(New.Replace(TEXT("\"steady\""), TEXT("\"sideways\"")), C, bNewer));
	TestFalse(TEXT("Version 2 must name one"), CampaignFromJson(New.Replace(TEXT("\"difficulty\""), TEXT("\"difficulties\"")), C, bNewer));
	TestTrue(TEXT("A refused save changes nothing"), C.Difficulty == EDifficulty::Merciless && C.Heroes.Num() == 2);

	const FString Path = FPaths::AutomationTransientDir() / TEXT("FiveBellsOldSave/Campaign.json");
	FString Error;
	FFileHelper::SaveStringToFile(Old, *Path);
	TestTrue(TEXT("Read from disk"), ReadSave(Path, C, Error) == ELoad::Loaded && WriteSave(Path, C));
	FString Backup;
	FFileHelper::LoadFileToString(Backup, *(Path + TEXT(".bak")));
	TestEqual(TEXT("The old file stays as the backup"), Backup, Old);
	IFileManager::Get().DeleteDirectory(*FPaths::GetPath(Path), false, true);
	return true;
}

#endif
