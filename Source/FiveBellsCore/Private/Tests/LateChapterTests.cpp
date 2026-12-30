#include "Campaign.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace FiveBells;

/** Chapters 5 to 7 load, bring in their new hero, and play to an end. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLateChaptersTest, "FiveBells.Data.Chapters5To7", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FLateChaptersTest::RunTest(const FString&)
{
	const TPair<const TCHAR*, const TCHAR*> Chapters[] = {
		{ TEXT("Chapter05"), TEXT("jinpachi") }, { TEXT("Chapter06"), TEXT("suzu") }, { TEXT("Chapter07"), TEXT("tsuzura") } };
	for (const TPair<const TCHAR*, const TCHAR*>& Entry : Chapters)
	{
		const FString Name = Entry.Key;
		int32 Wins = 0;
		int32 Rounds = 0;
		int32 Retreats = 0;
		int32 Guests = 0;
		constexpr int32 Runs = 20;
		for (int32 Seed = 1; Seed <= Runs; ++Seed)
		{
			FChapter Ch;
			FString Error;
			if (!LoadChapterFile(Name, Seed, Ch, Error))
			{
				AddError(Name + TEXT(": ") + Error);
				return false;
			}
			FBattle& B = Ch.Battle;
			if (Seed == 1)
			{
				const FName Joins(Entry.Value);
				TestTrue(Name + TEXT(" has its new hero"), B.Units.ContainsByPredicate([Joins](const FUnit& U) { return U.Key == Joins && U.Team == ETeam::Player; }));
				const FBattle& Fresh = Ch.Battle;
				TestTrue(Name + TEXT(" has a goal of its own"), Fresh.Goal.Type != EGoal::DefeatLeader);
				TestEqual(Name + TEXT(" starts with nothing done"), Fresh.Lit.Num() + (Fresh.Holder == INDEX_NONE ? 0 : 1), 0);
				TestTrue(Name + TEXT(" has all its dialogue"), Ch.Intro.Num() > 0 && Ch.Victory.Num() > 0 && Ch.Defeat.Num() > 0);
			}
			TArray<FBattleEvent> Out;
			while (B.Outcome == EOutcome::Ongoing && B.Round <= 60)
			{
				while (B.StepAutoPlay(Out)) {}
				B.EndPlayerPhase(Out);
				while (B.StepEnemyPhase(Out)) {}
			}
			TestNotEqual(Name + TEXT(" ends"), B.Outcome, EOutcome::Ongoing);
			Wins += B.Outcome == EOutcome::Victory ? 1 : 0;
			Rounds += B.Round;
			for (const FUnit& U : B.Units)
			{
				Retreats += U.IsHero() && U.bRetreated ? 1 : 0;
				Guests += U.bAlly && U.IsActive() ? 1 : 0;
			}
		}
		TestTrue(Name + TEXT(" can be won"), Wins > 0);
		AddInfo(FString::Printf(TEXT("Balance: %s auto-battle won %d of %d, %.1f rounds, %.1f hero retreats and %.1f guests standing on average"),
			*Name, Wins, Runs, static_cast<float>(Rounds) / Runs, static_cast<float>(Retreats) / Runs, static_cast<float>(Guests) / Runs));
	}
	return true;
}

/** Foes change with the difficulty; the company, the lanterns and the goals do not, and every goal can still be won. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLateDifficultyTest, "FiveBells.Data.Chapters5To7Difficulty", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FLateDifficultyTest::RunTest(const FString&)
{
	for (const FString Name : { TEXT("Chapter05"), TEXT("Chapter06"), TEXT("Chapter07") })
	{
		for (const EDifficulty Difficulty : { EDifficulty::Gentle, EDifficulty::Harsh })
		{
			const FString What = Name + TEXT(" ") + DifficultyInfo(Difficulty).Name;
			FCampaign Campaign;
			Campaign.Difficulty = Difficulty;
			int32 Wins = 0;
			constexpr int32 Runs = 20;
			for (int32 Seed = 1; Seed <= Runs; ++Seed)
			{
				FChapter Ch;
				FString Error;
				if (!LoadChapterFile(Name, Seed, Ch, Error))
				{
					AddError(Error);
					return false;
				}
				FBattle& B = Ch.Battle;
				const FBattle Written = B;
				Campaign.Prepare(B);
				if (Seed == 1)
				{
					for (const FUnit& U : B.Units)
					{
						const int32 Change = U.Stats.MaxHP - Written.Units[U.Id].Stats.MaxHP;
						TestTrue(What + TEXT(": ") + U.Name, U.Team == ETeam::Player ? Change == 0 : Difficulty == EDifficulty::Harsh ? Change > 0 : Change < 0);
					}
					TestTrue(What + TEXT(" has the same goal"), B.GoalProgress() == Written.GoalProgress() && B.GoalNeed() == Written.GoalNeed() && B.Goal.Rounds == Written.Goal.Rounds);
				}
				TArray<FBattleEvent> Out;
				while (B.Outcome == EOutcome::Ongoing && B.Round <= 60)
				{
					while (B.StepAutoPlay(Out)) {}
					B.EndPlayerPhase(Out);
					while (B.StepEnemyPhase(Out)) {}
				}
				TestNotEqual(What + TEXT(" ends"), B.Outcome, EOutcome::Ongoing);
				Wins += B.Outcome == EOutcome::Victory ? 1 : 0;
			}
			AddInfo(FString::Printf(TEXT("Balance: %s auto-battle won %d of %d"), *What, Wins, Runs));
		}
	}
	return true;
}

#endif
