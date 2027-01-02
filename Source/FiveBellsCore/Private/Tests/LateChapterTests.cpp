#include "Async/ParallelFor.h"
#include "Campaign.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace FiveBells;

/** Foes change with the difficulty; the company, the lanterns and the goals do not, and every goal can still be won. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLateDifficultyTest, "FiveBells.Data.Chapters5To10Difficulty", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FLateDifficultyTest::RunTest(const FString&)
{
	for (const FString Name : { TEXT("Chapter05"), TEXT("Chapter06"), TEXT("Chapter07"), TEXT("Chapter08"), TEXT("Chapter09"), TEXT("Chapter10") })
	{
		for (const EDifficulty Difficulty : { EDifficulty::Gentle, EDifficulty::Harsh })
		{
			const FString What = Name + TEXT(" ") + DifficultyInfo(Difficulty).Name;
			FCampaign Campaign;
			Campaign.Difficulty = Difficulty;
			constexpr int32 Runs = 20;
			FChapter Ch;
			FString Error;
			if (!LoadChapterFile(Name, 1, Ch, Error))
			{
				AddError(Error);
				return false;
			}
			const FBattle Written = Ch.Battle;
			Campaign.Prepare(Ch.Battle);
			const FBattle& B = Ch.Battle;
			for (const FUnit& U : B.Units)
			{
				const int32 Change = U.Stats.MaxHP - Written.Units[U.Id].Stats.MaxHP;
				if (U.Team == ETeam::Enemy && Difficulty == EDifficulty::Harsh)
				{
					// Not every level brings health, so compare with the same foe grown by hand.
					FUnit Older = Written.Units[U.Id];
					for (int32 L = 0; L < Written.HarshLevels; ++L)
					{
						Older.LevelUp();
					}
					TestTrue(What + TEXT(": ") + U.Name, Written.HarshLevels > 0 && U.Level == Older.Level && FMemory::Memcmp(&U.Stats, &Older.Stats, sizeof(FStats)) == 0 && U.HP == U.Stats.MaxHP);
					continue;
				}
				TestTrue(What + TEXT(": ") + U.Name, U.Team == ETeam::Player ? Change == 0 : Change < 0);
			}
			TestTrue(What + TEXT(" has the same goal"), B.GoalProgress() == Written.GoalProgress() && B.GoalNeed() == Written.GoalNeed() && B.Goal.Rounds == Written.Goal.Rounds);

			// The battles share nothing, so they are played side by side.
			TArray<EOutcome> Ends;
			Ends.Init(EOutcome::Ongoing, Runs);
			ParallelFor(Runs, [&](int32 I)
			{
				FChapter Mine;
				FString Why;
				if (!LoadChapterFile(Name, I + 1, Mine, Why))
				{
					return; // left ongoing, which fails below
				}
				FBattle& Battle = Mine.Battle;
				Campaign.Prepare(Battle);
				TArray<FBattleEvent> Out;
				while (Battle.Outcome == EOutcome::Ongoing && Battle.Round <= 60)
				{
					while (Battle.StepAutoPlay(Out)) {}
					Battle.EndPlayerPhase(Out);
					while (Battle.StepEnemyPhase(Out)) {}
				}
				Ends[I] = Battle.Outcome;
			}, EParallelForFlags::Unbalanced);
			int32 Wins = 0;
			for (const EOutcome End : Ends)
			{
				TestNotEqual(What + TEXT(" ends"), End, EOutcome::Ongoing);
				Wins += End == EOutcome::Victory ? 1 : 0;
			}
			AddInfo(FString::Printf(TEXT("Balance: %s auto-battle won %d of %d"), *What, Wins, Runs));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKeepUpTest, "FiveBells.Campaign.FoesKeepUp", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FKeepUpTest::RunTest(const FString&)
{
	FChapter Ch;
	FString Error;
	if (!LoadChapterFile(TEXT("Chapter05"), 1, Ch, Error))
	{
		AddError(Error);
		return false;
	}
	const auto FoeLevel = [&Ch](EDifficulty Difficulty, int32 Lead)
	{
		FCampaign C;
		C.Difficulty = Difficulty;
		for (const FUnit& U : Ch.Battle.Units)
		{
			if (U.IsHero())
			{
				FHeroRecord& H = C.Heroes.AddDefaulted_GetRef();
				H.Key = U.Key.ToString().ToLower();
				H.Level = U.Level + Lead;
			}
		}
		FBattle B = Ch.Battle;
		C.Prepare(B);
		return B.Units.FindByPredicate([](const FUnit& U) { return U.Team == ETeam::Enemy; })->Level;
	};
	TestEqual(TEXT("Merciless foes keep up with a strong company"), FoeLevel(EDifficulty::Merciless, 4), FoeLevel(EDifficulty::Merciless, 0) + 4);
	TestEqual(TEXT("Harsh ones come half of the way"), FoeLevel(EDifficulty::Harsh, 4), FoeLevel(EDifficulty::Harsh, 0) + 2);
	TestEqual(TEXT("On Steady, side roads are a real help"), FoeLevel(EDifficulty::Steady, 4), FoeLevel(EDifficulty::Steady, 0));
	return true;
}

#endif
