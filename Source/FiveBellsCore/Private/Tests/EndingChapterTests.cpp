#include "Chapter.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace FiveBells;

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FEndingChaptersTest, "FiveBells.Data.Chapters8To10", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

void FEndingChaptersTest::GetTests(TArray<FString>& OutNames, TArray<FString>& OutCommands) const
{
	for (const TCHAR* Name : { TEXT("Chapter08"), TEXT("Chapter09"), TEXT("Chapter10") })
	{
		OutNames.Add(Name);
		OutCommands.Add(Name);
	}
}

bool FEndingChaptersTest::RunTest(const FString& Name)
{
	int32 Wins = 0;
	int32 Rounds = 0;
	int32 Retreats = 0;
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
		if (Seed == 1)
		{
			TestTrue(TEXT("Has a title, an objective and dialogue"), !Ch.Title.IsEmpty() && !Ch.Objective.IsEmpty() && Ch.Intro.Num() > 0 && Ch.Victory.Num() > 0 && Ch.Defeat.Num() > 0);
			// Walls and deep water must never seal a foe off from the company.
			FGrid Empty = B.Grid;
			const FReach Reach = Empty.Search(B.Units[0], {}, MAX_int32 / 2);
			for (const FUnit& U : B.Units)
			{
				TestTrue(FString::Printf(TEXT("%s can be reached"), *U.Name), Reach.Cost[B.Grid.Index(U.Pos)] != INDEX_NONE);
			}
		}

		TArray<FBattleEvent> Played;
		while (B.Outcome == EOutcome::Ongoing && B.Round <= 60)
		{
			while (B.StepAutoPlay(Played)) {}
			B.EndPlayerPhase(Played);
			while (B.StepEnemyPhase(Played)) {}
		}
		TestNotEqual(FString::Printf(TEXT("Seed %d ends"), Seed), B.Outcome, EOutcome::Ongoing);
		Wins += B.Outcome == EOutcome::Victory ? 1 : 0;
		Rounds += B.Round;
		for (const FUnit& U : B.Units)
		{
			Retreats += U.Team == ETeam::Player && U.bRetreated ? 1 : 0;
		}
	}
	AddInfo(FString::Printf(TEXT("Balance: %s, auto-battle won %d of %d, %.1f rounds and %.1f hero retreats on average"),
		*Name, Wins, Runs, static_cast<float>(Rounds) / Runs, static_cast<float>(Retreats) / Runs));
	return true;
}

#endif
