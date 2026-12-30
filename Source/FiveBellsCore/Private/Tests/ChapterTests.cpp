#include "Campaign.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace FiveBells;

#define FB_CHAPTER_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, "FiveBells.Chapters." Name, EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

namespace
{
	/** Checks what every chapter must have: people and lines, a hero who joins, Tolls on time, and room to fight. */
	bool CheckChapterData(FAutomationTestBase& Test, const TCHAR* Name, const TArray<const TCHAR*>& Heroes, int32 Level)
	{
		FChapter Ch;
		FString Error;
		if (!LoadChapterFile(Name, 1, Ch, Error))
		{
			Test.AddError(Error);
			return false;
		}
		const FBattle& B = Ch.Battle;
		Test.TestFalse(TEXT("Has a title"), Ch.Title.IsEmpty());
		Test.TestFalse(TEXT("Has an objective"), Ch.Objective.IsEmpty());
		Test.TestTrue(TEXT("Has an intro"), Ch.Intro.Num() > 0);
		Test.TestTrue(TEXT("Has words for a win"), Ch.Victory.Num() > 0);
		Test.TestTrue(TEXT("Has words for a loss"), Ch.Defeat.Num() > 0);

		for (const TCHAR* Key : Heroes)
		{
			const FUnit* Hero = B.Units.FindByPredicate([Key](const FUnit& U) { return U.Team == ETeam::Player && U.Key == FName(Key); });
			if (Test.TestNotNull(FString(Key) + TEXT(" is here"), Hero))
			{
				Test.TestEqual(FString(Key) + TEXT(" is ready for this chapter"), Hero->Level, Level);
			}
		}

		// Everyone can walk to someone they are meant to fight, so nobody is walled in.
		for (const FUnit& U : B.Units)
		{
			TArray<FUnit> Alone;
			const FReach Far = B.Grid.Search(U, Alone, MAX_int32 / 2);
			Test.TestTrue(U.Name + TEXT(" can reach a foe"), B.Units.ContainsByPredicate([&](const FUnit& Foe)
			{
				return U.IsHostileTo(Foe) && Far.Cost[B.Grid.Index(Foe.Pos)] != INDEX_NONE;
			}));
		}

		int32 Before = 0;
		for (const FTollEvent& Toll : B.Tolls)
		{
			Test.TestEqual(TEXT("The bell tolls every third round"), Toll.Round, Before + 3);
			Before = Toll.Round;
			const bool bNeedsTiles = Toll.Effect == EToll::RisingTide || Toll.Effect == EToll::RestlessRising;
			Test.TestEqual(TEXT("Marked tiles only where the Toll uses them"), Toll.Tiles.Num() > 0, bNeedsTiles);
			for (const FIntPoint& P : Toll.Tiles)
			{
				Test.TestTrue(TEXT("The dead rise from graves"), Toll.Effect != EToll::RestlessRising || B.Grid.At(P) == ETerrain::Grave);
				Test.TestTrue(TEXT("The tide changes the tile"), Toll.Effect != EToll::RisingTide || TerrainInfo(B.Grid.At(P)).FootCost > 0);
			}
		}
		return true;
	}

	/** Auto-battle over many seeds, each twice: every battle ends, no state is impossible, and a seed always plays out the same way. */
	bool PlayChapter(FAutomationTestBase& Test, const TCHAR* Name)
	{
		constexpr int32 Runs = 20;
		constexpr int32 LastRound = 60;
		int32 Wins = 0;
		int32 Rewards = 0;
		int32 Rounds = 0;
		int32 Retreats = 0;
		for (int32 Seed = 1; Seed <= Runs; ++Seed)
		{
			FString First;
			for (int32 Pass = 0; Pass < 2; ++Pass)
			{
				FChapter Ch;
				FString Error;
				if (!LoadChapterFile(Name, Seed, Ch, Error))
				{
					Test.AddError(Error);
					return false;
				}
				FBattle& B = Ch.Battle;
				while (B.Outcome == EOutcome::Ongoing && B.Round <= LastRound)
				{
					TArray<FBattleEvent> Out;
					while (B.StepAutoPlay(Out)) {}
					B.EndPlayerPhase(Out);
					while (B.StepEnemyPhase(Out)) {}
					for (const FUnit& U : B.Units)
					{
						if (U.HP < 0 || U.HP > U.Stats.MaxHP || (U.IsActive() && B.UnitAt(U.Pos) != &U))
						{
							Test.AddError(FString::Printf(TEXT("%s seed %d round %d: %s is in an impossible state"), Name, Seed, B.Round, *U.Name));
							return false;
						}
					}
				}
				Test.TestNotEqual(FString::Printf(TEXT("%s seed %d ends"), Name, Seed), B.Outcome, EOutcome::Ongoing);

				FString End = FString::Printf(TEXT("round %d outcome %d seed %d"), B.Round, static_cast<int32>(B.Outcome), B.Random.GetCurrentSeed());
				for (const FUnit& U : B.Units)
				{
					End += FString::Printf(TEXT("|%d,%d hp%d xp%d"), U.Pos.X, U.Pos.Y, U.HP, U.Level * 100 + U.XP);
				}
				if (Pass > 0)
				{
					Test.TestEqual(TEXT("The same seed plays out the same way"), End, First);
					continue;
				}
				First = End;
				Wins += B.Outcome == EOutcome::Victory ? 1 : 0;
				Rewards += B.EarnedReward() ? 1 : 0;
				Rounds += B.Round;
				for (const FUnit& U : B.Units)
				{
					Retreats += U.Team == ETeam::Player && U.bRetreated ? 1 : 0;
				}
			}
		}
		Test.AddInfo(FString::Printf(TEXT("Balance: %s auto-battle won %d of %d (%d with the bonus), %.1f rounds and %.1f retreats on average"),
			Name, Wins, Runs, Rewards, static_cast<float>(Rounds) / Runs, static_cast<float>(Retreats) / Runs));
		return true;
	}
}

FB_CHAPTER_TEST(FChapter02DataTest, "02.Data")
bool FChapter02DataTest::RunTest(const FString&)
{
	return CheckChapterData(*this, TEXT("Chapter02"), { TEXT("sayo"), TEXT("gorou"), TEXT("nagi"), TEXT("itsuki"), TEXT("fumi"), TEXT("haruka"), TEXT("rokuta") }, 2);
}

FB_CHAPTER_TEST(FChapter03DataTest, "03.Data")
bool FChapter03DataTest::RunTest(const FString&)
{
	return CheckChapterData(*this, TEXT("Chapter03"), { TEXT("sayo"), TEXT("gorou"), TEXT("nagi"), TEXT("itsuki"), TEXT("fumi"), TEXT("haruka"), TEXT("rokuta"), TEXT("sumire") }, 3);
}

FB_CHAPTER_TEST(FChapter04DataTest, "04.Data")
bool FChapter04DataTest::RunTest(const FString&)
{
	return CheckChapterData(*this, TEXT("Chapter04"), { TEXT("sayo"), TEXT("gorou"), TEXT("nagi"), TEXT("itsuki"), TEXT("fumi"), TEXT("haruka"), TEXT("rokuta"), TEXT("sumire"), TEXT("hatsu") }, 4);
}

FB_CHAPTER_TEST(FChapter02PlayTest, "02.PlaysToTheEnd")
bool FChapter02PlayTest::RunTest(const FString&) { return PlayChapter(*this, TEXT("Chapter02")); }

FB_CHAPTER_TEST(FChapter03PlayTest, "03.PlaysToTheEnd")
bool FChapter03PlayTest::RunTest(const FString&) { return PlayChapter(*this, TEXT("Chapter03")); }

FB_CHAPTER_TEST(FChapter04PlayTest, "04.PlaysToTheEnd")
bool FChapter04PlayTest::RunTest(const FString&) { return PlayChapter(*this, TEXT("Chapter04")); }

FB_CHAPTER_TEST(FNewTalksTest, "NewHeroesTalk")
bool FNewTalksTest::RunTest(const FString&)
{
	FCampaignData Data;
	FString Error;
	if (!LoadCampaignData(Data, Error))
	{
		AddError(Error);
		return false;
	}
	for (const TCHAR* Key : { TEXT("rokuta"), TEXT("sumire"), TEXT("hatsu") })
	{
		TestTrue(FString(Key) + TEXT(" has someone to talk to"), Data.Talks.ContainsByPredicate([Key](const FTalk& T) { return T.A == Key || T.B == Key; }));
	}
	return true;
}

#endif
