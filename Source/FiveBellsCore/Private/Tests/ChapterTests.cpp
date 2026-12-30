#include "Campaign.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace FiveBells;

#define FB_CHAPTER_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, "FiveBells.Chapters." Name, EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

namespace
{
	/** Checks what every chapter must have: people and lines, a hero who joins, Tolls on time, and room to fight. */
	bool CheckChapterData(FAutomationTestBase& Test, const TCHAR* Name, const TArray<const TCHAR*>& Heroes, int32 Level, EGoal Goal)
	{
		FChapter Ch;
		FString Error;
		if (!LoadChapterFile(Name, 1, Ch, Error))
		{
			Test.AddError(Error);
			return false;
		}
		const FBattle& B = Ch.Battle;
		Test.TestEqual(TEXT("Has its goal"), B.Goal.Type, Goal);
		Test.TestFalse(TEXT("Has a title"), Ch.Title.IsEmpty());
		Test.TestFalse(TEXT("Has an objective"), Ch.Objective.IsEmpty());
		Test.TestTrue(TEXT("Has an intro"), Ch.Intro.Num() > 0);
		Test.TestTrue(TEXT("Has words for a win"), Ch.Victory.Num() > 0);
		Test.TestTrue(TEXT("Has words for a loss"), Ch.Defeat.Num() > 0);

		for (const TCHAR* Key : Heroes)
		{
			const FUnit* Hero = B.Units.FindByPredicate([Key](const FUnit& U) { return U.IsHero() && U.Key == FName(Key); });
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

	/**
	 * Plays the way a patient person might: strikes when it pays, heals, keeps out of reach of more foes than a hero can
	 * stand, and does what the goal asks. It sees only what the player sees. It shows what good play can earn, where
	 * auto-battle shows what haste costs.
	 */
	struct FCarefulPlayer
	{
		FBattle& B;
		TArray<TArray<bool>> Threat; // by unit: tiles that foe could strike next turn
		TArray<int32> ToGoal;        // steps left to a goal tile, or empty
		TArray<const FUnit*> Captains;   // whom to force out, while they stand; only for late and shared goals
		TArray<TArray<int32>> ToCaptain; // steps left to each of them

		explicit FCarefulPlayer(FBattle& InBattle) : B(InBattle)
		{
			if (B.Goal.Type == EGoal::Reach || B.Goal.Type == EGoal::Escort)
			{
				Measure(B.Goal.Tiles);
			}
		}

		void Measure(const TArray<FIntPoint>& Wanted)
		{
			FUnit Walker = B.Units[0];
			ToGoal.Init(MAX_int32, B.Grid.Tiles.Num());
			for (const FIntPoint& P : Wanted)
			{
				Walker.Pos = P;
				const FReach Reach = B.Grid.Search(Walker, TArray<FUnit>(), MAX_int32 / 2);
				for (int32 I = 0; I < ToGoal.Num(); ++I)
				{
					ToGoal[I] = Reach.Cost[I] == INDEX_NONE ? ToGoal[I] : FMath::Min(ToGoal[I], Reach.Cost[I]);
				}
			}
		}

		bool Unlit(FIntPoint P) const { return B.Goal.TakesTiles() && B.Goal.Tiles.Contains(P) && !B.Lit.Contains(P); }

		void Look()
		{
			// What these two goals want next changes as they go.
			if (B.Goal.TakesTiles())
			{
				Measure(B.Goal.Tiles.FilterByPredicate([this](const FIntPoint& P) { return Unlit(P); }));
			}
			else if (B.Goal.Type == EGoal::TakeAndEscape)
			{
				Measure(B.Holder == INDEX_NONE ? TArray<FIntPoint>{ B.ItemAt } : B.Goal.Tiles);
			}
			Captains.Reset();
			ToCaptain.Reset();
			for (const FUnit& U : B.Units)
			{
				if (U.Team == ETeam::Enemy && U.bLeader && U.IsActive() && B.Goal.CountsLeaders() && (B.Goal.Type == EGoal::DefeatTogether || B.Stage > 1))
				{
					Measure({ U.Pos });
					Captains.Add(&U);
					ToCaptain.Add(ToGoal);
				}
			}
			Threat.Reset();
			Threat.SetNum(B.Units.Num());
			for (const FUnit& Foe : B.Units)
			{
				if (!Foe.IsActive() || Foe.Team == ETeam::Player)
				{
					continue;
				}
				TArray<bool>& Tiles = Threat[Foe.Id];
				Tiles.Init(false, B.Grid.Tiles.Num());
				const FReach Reach = B.ReachOf(Foe.Id);
				const bool bRooted = Foe.Mode == EMode::Hold && (Foe.ChargeRound == 0 || B.Round < Foe.ChargeRound);
				for (int32 I = 0; I < Tiles.Num(); ++I)
				{
					const FIntPoint From = B.Grid.Point(I);
					if (Reach.Cost[I] == INDEX_NONE || (bRooted && From != Foe.Pos) || (Foe.Mode == EMode::Guard && Distance(From, Foe.Post) > Foe.GuardRadius))
					{
						continue;
					}
					for (int32 J = 0; J < Tiles.Num(); ++J)
					{
						Tiles[J] = Tiles[J] || Foe.Weapon.Reaches(Distance(From, B.Grid.Point(J)));
					}
				}
			}
		}

		/** Damage to expect at a tile if every foe who can reach it strikes there. */
		float Danger(const FUnit& Hero, FIntPoint P, int32 Gone) const
		{
			const FTerrainInfo& Ground = TerrainInfo(B.Grid.At(P));
			float Sum = 0.f;
			for (const FUnit& Foe : B.Units)
			{
				if (Threat[Foe.Id].IsEmpty() || Foe.Id == Gone || !Foe.IsActive() || !Threat[Foe.Id][B.Grid.Index(P)])
				{
					continue;
				}
				const int32 Hit = FMath::Clamp(Foe.Weapon.Hit + 2 * (Foe.Stats.Skill - Hero.Stats.Speed) - Ground.Avoid, 10, 100);
				const int32 Damage = FMath::Max(1, Foe.Stats.Power + Foe.Weapon.Might - (Foe.Weapon.bRitual ? Hero.Stats.Ward : Hero.Stats.Guard) - Ground.Guard);
				Sum += Hit * Damage * (Foe.Stats.Speed >= Hero.Stats.Speed + 4 ? 2 : 1) / 100.f;
			}
			return Sum;
		}

		/** This foe could strike someone the goal names next turn. */
		bool Stalks(const FUnit& Foe) const
		{
			return B.Units.ContainsByPredicate([&](const FUnit& U) { return U.bInGoal && U.IsActive() && !Threat[Foe.Id].IsEmpty() && Threat[Foe.Id][B.Grid.Index(U.Pos)]; });
		}

		/** Forcing this captain out now would start the count before anyone is near the others. */
		bool TooSoon(const FUnit& Foe) const
		{
			return B.Goal.Type == EGoal::DefeatTogether && B.FirstOut == 0 && Foe.bLeader && Captains.ContainsByPredicate([&](const FUnit* Other)
			{
				int32 Near = 0;
				for (const FUnit& U : B.Units)
				{
					Near += U.IsHero() && U.IsActive() && Distance(U.Pos, Other->Pos) <= 6 ? 1 : 0;
				}
				return Other->Id != Foe.Id && Near < 2;
			});
		}

		/** How well a tile serves the goal, in the same measure as damage. */
		float Place(const FUnit& Hero, FIntPoint P) const
		{
			switch (B.Goal.Type)
			{
			case EGoal::Reach:
			case EGoal::Beacons:
			case EGoal::Seize:
				return -1.5f * ToGoal[B.Grid.Index(P)];
			case EGoal::TakeAndEscape:
				return B.Holder == INDEX_NONE || B.Holder == Hero.Id ? -1.5f * ToGoal[B.Grid.Index(P)]
					: -3.f * FMath::Max(0, Distance(P, B.Units[B.Holder].Pos) - 2) - 0.5f * ToGoal[B.Grid.Index(P)];
			case EGoal::Escort:
			case EGoal::Protect:
			{
				int32 Near = MAX_int32;
				for (const FUnit& U : B.Units)
				{
					Near = U.bInGoal && U.IsActive() ? FMath::Min(Near, Distance(U.Pos, P)) : Near;
				}
				return Near == MAX_int32 ? 0.f : -3.f * FMath::Max(0, Near - 2) - (ToGoal.Num() > 0 ? 0.5f * ToGoal[B.Grid.Index(P)] : 0.f);
			}
			case EGoal::Survive:
				return -1.f * Distance(P, Hero.Post);
			default:
			{
				if (Captains.Num() > 0)
				{
					int32 Order = 0;
					for (const FUnit& U : B.Units)
					{
						Order += U.IsHero() && U.IsActive() && U.Id < Hero.Id ? 1 : 0;
					}
					return -1.5f * ToCaptain[Order % Captains.Num()][B.Grid.Index(P)];
				}
				int32 Near = 0;
				for (const FUnit& U : B.Units)
				{
					Near = U.bLeader && U.Team == ETeam::Enemy && U.IsActive() ? Distance(U.Pos, P) : Near;
				}
				return -1.5f * Near;
			}
			}
		}

		bool Step(TArray<FBattleEvent>& Out)
		{
			Look();
			int32 Who = INDEX_NONE;
			int32 Target = INDEX_NONE;
			bool bHeal = false;
			FIntPoint To = FIntPoint::ZeroValue;
			EStance Stance = EStance::Stone;
			float Best = -MAX_flt;
			for (const FUnit& Hero : B.Units)
			{
				if (!Hero.IsHero() || !B.CanAct(Hero.Id))
				{
					continue;
				}
				const FReach Reach = B.ReachOf(Hero.Id);
				const auto Stand = [&](FIntPoint P, int32 Gone)
				{
					const float D = Danger(Hero, P, Gone);
					return Place(Hero, P) - 0.4f * D - (D >= Hero.HP ? 15.f + (Hero.bInGoal ? 15.f : 0.f) : 0.f) + TerrainInfo(B.Grid.At(P)).Heal * (Hero.HP < Hero.Stats.MaxHP ? 1.f : 0.f);
				};
				const float Now = Stand(Hero.Pos, INDEX_NONE);
				const auto Consider = [&](float Score, FIntPoint P, int32 At, bool bHealing, EStance S)
				{
					if (Score - Now > Best)
					{
						Best = Score - Now;
						Who = Hero.Id;
						To = P;
						Target = At;
						bHeal = bHealing;
						Stance = S;
					}
				};
				for (int32 I = 0; I < B.Grid.Tiles.Num(); ++I)
				{
					const FIntPoint P = B.Grid.Point(I);
					const bool bGoal = !B.Goal.TakesTiles() && B.Goal.Tiles.Contains(P);
					// Lighting a beacon or taking the item is worth a blow or two.
					const float Gain = Unlit(P) ? (B.Lit.Num() + 1 == B.GoalNeed() ? 1000.f : 30.f)
						: B.Goal.Type == EGoal::TakeAndEscape && B.Holder == INDEX_NONE && P == B.ItemAt ? 30.f : 0.f;
					if (!B.CanStop(Hero.Id, Reach, P) || (bGoal && !Hero.bInGoal))
					{
						continue;
					}
					if (bGoal)
					{
						Consider(1000.f, P, INDEX_NONE, false, Hero.Stance);
						continue;
					}
					Consider(Gain + Stand(P, INDEX_NONE), P, INDEX_NONE, false, Hero.Stance);
					for (const FUnit& Other : B.Units)
					{
						if (!Other.IsActive() || Other.Id == Hero.Id || !Hero.Weapon.Reaches(Distance(P, Other.Pos)))
						{
							continue;
						}
						if (!Hero.IsHostileTo(Other))
						{
							const int32 Missing = Other.Stats.MaxHP - Other.HP;
							if (Hero.Weapon.bHeals && Missing > 0)
							{
								Consider(Gain + Stand(P, INDEX_NONE) + FMath::Min(Missing, B.HealAmount(Hero.Id)), P, Other.Id, true, Hero.Stance);
							}
							continue;
						}
						for (int32 S = 0; S < 3; ++S)
						{
							const FForecast F = B.Forecast(Hero.Id, P, Other.Id, static_cast<EStance>(S));
							const int32 Full = F.Attacker.Damage * F.Attacker.Strikes;
							const bool bOut = Full >= Other.HP;
							const float Sure = F.Attacker.Hit / 100.f;
							const float Taken = F.Defender.bCanStrike ? F.Defender.Hit * F.Defender.Damage * F.Defender.Strikes / 100.f * (bOut ? 1.f - Sure : 1.f) : 0.f;
							const float Score = Sure * FMath::Min(Full, Other.HP) + (bOut ? 14.f * Sure : 0.f) + (Stalks(Other) ? 5.f * Sure : 0.f) - Taken - (Taken > 0.f && F.Defender.Damage >= Hero.HP ? 10.f : 0.f) - (bOut && TooSoon(Other) ? 40.f : 0.f);
							Consider(Gain + Score + Stand(P, bOut && Sure > 0.7f ? Other.Id : INDEX_NONE), P, Other.Id, false, static_cast<EStance>(S));
						}
					}
				}
			}
			if (Who == INDEX_NONE)
			{
				return false;
			}
			B.MoveUnit(Who, To, Out);
			if (B.Outcome == EOutcome::Ongoing && (Target == INDEX_NONE || !(bHeal ? B.Heal(Who, Target, Out) : B.Attack(Who, Target, Stance, Out))))
			{
				B.Wait(Who);
			}
			return B.Outcome == EOutcome::Ongoing;
		}
	};

	struct FTally
	{
		int32 Wins = 0;
		int32 Rewards = 0;
	};

	/** Many seeds, each twice: every battle ends, no state is impossible, and a seed always plays out the same way. */
	bool PlayChapter(FAutomationTestBase& Test, const TCHAR* Name, bool bCareful, FTally& Tally)
	{
		constexpr int32 Runs = 20;
		constexpr int32 LastRound = 60;
		int32 Rounds = 0;
		int32 Retreats = 0;
		int32 MostOut = 0;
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
				FCarefulPlayer Player(B);
				while (B.Outcome == EOutcome::Ongoing && B.Round <= LastRound)
				{
					TArray<FBattleEvent> Out;
					while (bCareful ? Player.Step(Out) : B.StepAutoPlay(Out)) {}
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
				Tally.Wins += B.Outcome == EOutcome::Victory ? 1 : 0;
				Tally.Rewards += B.EarnedReward() ? 1 : 0;
				Rounds += B.Round;
				int32 HeroesOut = 0;
				for (const FUnit& U : B.Units)
				{
					HeroesOut += U.IsHero() && U.bRetreated ? 1 : 0;
				}
				Retreats += HeroesOut;
				MostOut = FMath::Max(MostOut, HeroesOut);
			}
		}
		Test.AddInfo(FString::Printf(TEXT("Balance: %s %s won %d of %d (%d with the bonus), %.1f rounds, %.1f hero retreats on average and %d at most"),
			Name, bCareful ? TEXT("careful play") : TEXT("auto-battle"), Tally.Wins, Runs, Tally.Rewards, static_cast<float>(Rounds) / Runs, static_cast<float>(Retreats) / Runs, MostOut));
		return true;
	}

	/** Haste can win, and good play can win with the bonus. */
	bool CheckBalance(FAutomationTestBase& Test, const TCHAR* Name)
	{
		FTally Auto, Careful;
		if (!PlayChapter(Test, Name, false, Auto) || !PlayChapter(Test, Name, true, Careful))
		{
			return false;
		}
		Test.TestTrue(TEXT("Auto-battle can win"), Auto.Wins > 0);
		Test.TestTrue(TEXT("Careful play wins more often than not"), Careful.Wins > 10);
		Test.TestTrue(TEXT("The bonus is within reach"), Careful.Rewards > 0);
		return true;
	}
}

FB_CHAPTER_TEST(FChapter02DataTest, "02.Data")
bool FChapter02DataTest::RunTest(const FString&)
{
	return CheckChapterData(*this, TEXT("Chapter02"), { TEXT("sayo"), TEXT("gorou"), TEXT("nagi"), TEXT("itsuki"), TEXT("fumi"), TEXT("haruka"), TEXT("rokuta") }, 2, EGoal::Escort);
}

FB_CHAPTER_TEST(FChapter03DataTest, "03.Data")
bool FChapter03DataTest::RunTest(const FString&)
{
	return CheckChapterData(*this, TEXT("Chapter03"), { TEXT("sayo"), TEXT("gorou"), TEXT("nagi"), TEXT("itsuki"), TEXT("fumi"), TEXT("haruka"), TEXT("rokuta"), TEXT("sumire") }, 3, EGoal::Reach);
}

FB_CHAPTER_TEST(FChapter04DataTest, "04.Data")
bool FChapter04DataTest::RunTest(const FString&)
{
	return CheckChapterData(*this, TEXT("Chapter04"), { TEXT("sayo"), TEXT("gorou"), TEXT("nagi"), TEXT("itsuki"), TEXT("fumi"), TEXT("haruka"), TEXT("rokuta"), TEXT("sumire"), TEXT("hatsu") }, 4, EGoal::Survive);
}

FB_CHAPTER_TEST(FChapter02PlayTest, "02.PlaysToTheEnd")
bool FChapter02PlayTest::RunTest(const FString&) { return CheckBalance(*this, TEXT("Chapter02")); }

FB_CHAPTER_TEST(FChapter03PlayTest, "03.PlaysToTheEnd")
bool FChapter03PlayTest::RunTest(const FString&) { return CheckBalance(*this, TEXT("Chapter03")); }

FB_CHAPTER_TEST(FChapter04PlayTest, "04.PlaysToTheEnd")
bool FChapter04PlayTest::RunTest(const FString&) { return CheckBalance(*this, TEXT("Chapter04")); }

FB_CHAPTER_TEST(FChapter05DataTest, "05.Data")
bool FChapter05DataTest::RunTest(const FString&)
{
	return CheckChapterData(*this, TEXT("Chapter05"), { TEXT("sayo"), TEXT("gorou"), TEXT("nagi"), TEXT("itsuki"), TEXT("fumi"), TEXT("haruka"), TEXT("rokuta"), TEXT("sumire"), TEXT("hatsu"), TEXT("jinpachi") }, 5, EGoal::Protect);
}

FB_CHAPTER_TEST(FChapter06DataTest, "06.Data")
bool FChapter06DataTest::RunTest(const FString&)
{
	return CheckChapterData(*this, TEXT("Chapter06"), { TEXT("sayo"), TEXT("gorou"), TEXT("nagi"), TEXT("itsuki"), TEXT("fumi"), TEXT("haruka"), TEXT("rokuta"), TEXT("sumire"), TEXT("hatsu"), TEXT("jinpachi"), TEXT("suzu") }, 6, EGoal::Beacons);
}

FB_CHAPTER_TEST(FChapter07DataTest, "07.Data")
bool FChapter07DataTest::RunTest(const FString&)
{
	return CheckChapterData(*this, TEXT("Chapter07"), { TEXT("sayo"), TEXT("gorou"), TEXT("nagi"), TEXT("itsuki"), TEXT("fumi"), TEXT("haruka"), TEXT("rokuta"), TEXT("sumire"), TEXT("hatsu"), TEXT("jinpachi"), TEXT("suzu"), TEXT("tsuzura") }, 7, EGoal::TakeAndEscape);
}

FB_CHAPTER_TEST(FChapter08DataTest, "08.Data")
bool FChapter08DataTest::RunTest(const FString&)
{
	return CheckChapterData(*this, TEXT("Chapter08"), { TEXT("sayo"), TEXT("gorou"), TEXT("nagi"), TEXT("itsuki"), TEXT("fumi"), TEXT("haruka"), TEXT("rokuta"), TEXT("sumire"), TEXT("hatsu"), TEXT("jinpachi"), TEXT("suzu"), TEXT("tsuzura"), TEXT("orie") }, 8, EGoal::Seize);
}

FB_CHAPTER_TEST(FChapter09DataTest, "09.Data")
bool FChapter09DataTest::RunTest(const FString&)
{
	return CheckChapterData(*this, TEXT("Chapter09"), { TEXT("sayo"), TEXT("gorou"), TEXT("nagi"), TEXT("itsuki"), TEXT("fumi"), TEXT("haruka"), TEXT("rokuta"), TEXT("sumire"), TEXT("hatsu"), TEXT("jinpachi"), TEXT("suzu"), TEXT("tsuzura"), TEXT("orie") }, 9, EGoal::DefeatTogether);
}

FB_CHAPTER_TEST(FChapter10DataTest, "10.Data")
bool FChapter10DataTest::RunTest(const FString&)
{
	const bool bSound = CheckChapterData(*this, TEXT("Chapter10"), { TEXT("sayo"), TEXT("gorou"), TEXT("nagi"), TEXT("itsuki"), TEXT("fumi"), TEXT("haruka"), TEXT("rokuta"), TEXT("sumire"), TEXT("hatsu"), TEXT("jinpachi"), TEXT("suzu"), TEXT("tsuzura"), TEXT("orie"), TEXT("kanbei") }, 10, EGoal::Survive);
	FChapter Ch;
	FCampaignData Data;
	FString Error;
	if (!LoadChapterFile(TEXT("Chapter10"), 1, Ch, Error) || !LoadCampaignData(Data, Error))
	{
		AddError(Error);
		return false;
	}
	TArray<FString> Told;
	for (const FMetal& Metal : Data.Ending.Metals)
	{
		Told.Add(Metal.House);
	}
	TestTrue(TEXT("Uzen comes with the second stage"), Ch.Battle.Later.Num() == 1 && Ch.StageIntros.Num() == 2 && Ch.StageIntros[1].Num() > 0
		&& Ch.Battle.Units.ContainsByPredicate([](const FUnit& U) { return U.Key == FName(TEXT("uzen")) && U.bLeader && U.bWaiting; }));
	TestTrue(TEXT("The same houses give metal as in the ending"), Ch.Battle.Later.Num() == 1 && Ch.Battle.Later[0].Metals == Told);
	TestEqual(TEXT("The ending follows it"), Data.Ending.After, FString(TEXT("Chapter10")));
	for (const FLine& Epilogue : Data.Ending.Epilogues)
	{
		TestTrue(Epilogue.Who + TEXT(" is here to have an epilogue"), Ch.Battle.Units.ContainsByPredicate([&](const FUnit& U) { return U.IsHero() && U.Key == FName(*Epilogue.Who); }));
	}
	return bSound;
}

FB_CHAPTER_TEST(FChapter08PlayTest, "08.PlaysToTheEnd")
bool FChapter08PlayTest::RunTest(const FString&) { return CheckBalance(*this, TEXT("Chapter08")); }

FB_CHAPTER_TEST(FChapter09PlayTest, "09.PlaysToTheEnd")
bool FChapter09PlayTest::RunTest(const FString&) { return CheckBalance(*this, TEXT("Chapter09")); }

FB_CHAPTER_TEST(FChapter10PlayTest, "10.PlaysToTheEnd")
bool FChapter10PlayTest::RunTest(const FString&) { return CheckBalance(*this, TEXT("Chapter10")); }

FB_CHAPTER_TEST(FChapter05PlayTest, "05.PlaysToTheEnd")
bool FChapter05PlayTest::RunTest(const FString&) { return CheckBalance(*this, TEXT("Chapter05")); }

FB_CHAPTER_TEST(FChapter06PlayTest, "06.PlaysToTheEnd")
bool FChapter06PlayTest::RunTest(const FString&) { return CheckBalance(*this, TEXT("Chapter06")); }

FB_CHAPTER_TEST(FChapter07PlayTest, "07.PlaysToTheEnd")
bool FChapter07PlayTest::RunTest(const FString&) { return CheckBalance(*this, TEXT("Chapter07")); }

/** The whole campaign as one company, with real levels, bruises and bonds carried over, so chapters are not only judged on their own. */
FB_CHAPTER_TEST(FCampaignRunTest, "InOrder")
bool FCampaignRunTest::RunTest(const FString&)
{
	FCampaignData Data;
	FString Error;
	if (!LoadCampaignData(Data, Error))
	{
		AddError(Error);
		return false;
	}
	constexpr int32 Runs = 10;
	constexpr int32 MaxTries = 5;
	for (const bool bCareful : { false, true })
	{
		TArray<int32> Levels, Retreats, Rewards, Losses;
		for (TArray<int32>* Sum : { &Levels, &Retreats, &Rewards, &Losses })
		{
			Sum->Init(0, Data.Chapters.Num());
		}
		for (int32 Run = 1; Run <= Runs; ++Run)
		{
			FCampaign Company;
			for (int32 N = 0; N < Data.Chapters.Num(); ++N)
			{
				bool bWon = false;
				for (int32 Try = 0; Try < MaxTries && !bWon; ++Try)
				{
					FChapter Ch;
					if (!LoadChapterFile(Data.Chapters[N], Run + 1000 * Try, Ch, Error))
					{
						AddError(Error);
						return false;
					}
					FBattle& B = Ch.Battle;
					Company.Prepare(B);
					const int32 Level = B.Units[0].Level;
					FCarefulPlayer Player(B);
					while (B.Outcome == EOutcome::Ongoing && B.Round <= 60)
					{
						TArray<FBattleEvent> Out;
						while (bCareful ? Player.Step(Out) : B.StepAutoPlay(Out)) {}
						B.EndPlayerPhase(Out);
						while (B.StepEnemyPhase(Out)) {}
					}
					bWon = Company.CompleteChapter(Data.Chapters[N], B, Ch.Joins);
					Losses[N] += bWon ? 0 : 1;
					if (bWon)
					{
						Levels[N] += Level;
						Rewards[N] += B.EarnedReward() ? 1 : 0;
						for (const FUnit& U : B.Units)
						{
							Retreats[N] += U.IsHero() && U.bRetreated ? 1 : 0;
						}
					}
				}
				if (!TestTrue(FString::Printf(TEXT("Run %d gets past %s"), Run, *Data.Chapters[N]), bWon))
				{
					break;
				}
				Company.Rest();
				while (Company.Actions > 0)
				{
					// Train whoever is furthest behind.
					const FHeroRecord* Behind = nullptr;
					for (const FHeroRecord& H : Company.Heroes)
					{
						Behind = Company.CanTrain(H.Key) && (!Behind || H.Level < Behind->Level) ? &H : Behind;
					}
					if (!Behind || !Company.Train(FString(Behind->Key)))
					{
						break;
					}
				}
				Company.BreakCamp();
			}
		}
		for (int32 N = 0; N < Data.Chapters.Num(); ++N)
		{
			AddInfo(FString::Printf(TEXT("Balance: in order, %s, %s: Sayo arrives at level %.1f, %d losses, %.1f hero retreats, bonus in %d of %d"), bCareful ? TEXT("careful") : TEXT("auto"),
				*Data.Chapters[N], static_cast<float>(Levels[N]) / Runs, Losses[N], static_cast<float>(Retreats[N]) / Runs, Rewards[N], Runs));
		}
	}
	return true;
}

FB_CHAPTER_TEST(FUnrestedLevelTest, "UnrestedLevel")
bool FUnrestedLevelTest::RunTest(const FString&)
{
	const TCHAR* Units = TEXT("{\"one\":{\"stats\":[20,5,5,5,5,5,5],\"growth\":[80,40,0,0,0,0],\"weapon\":{}},\"unrested\":{\"stats\":[20,5,5,5,5,5,4],\"growth\":[80,50,0,0,0,0],\"weapon\":{}}}");
	const auto Load = [Units](const TCHAR* Level, FChapter& Ch, FString& Error)
	{
		return LoadChapter(Units, FString::Printf(TEXT("{\"map\":[\"....\"],\"goal\":{\"type\":\"survive\",\"rounds\":4},\"heroes\":[{\"unit\":\"one\",\"at\":[0,0]}],%s\"tolls\":[{\"round\":3,\"effect\":\"restless_rising\",\"tiles\":[[3,0]]}]}"), Level), 1, Ch, Error);
	};
	FChapter Ch;
	FString Error;
	TestTrue(TEXT("The field is optional"), Load(TEXT(""), Ch, Error));
	TestEqual(TEXT("and means level 1 when left out"), Ch.Battle.UnrestedTemplate.Level, 1);
	TestTrue(TEXT("Level 3 loads"), Load(TEXT("\"unrested_level\":3,"), Ch, Error));
	FBattle& B = Ch.Battle;
	TArray<FBattleEvent> Out;
	while (B.Round < 3 && B.Outcome == EOutcome::Ongoing)
	{
		B.EndPlayerPhase(Out);
		while (B.StepEnemyPhase(Out)) {}
	}
	if (TestEqual(TEXT("One rises"), B.Units.Num(), 2))
	{
		TestEqual(TEXT("at that level"), B.Units[1].Level, 3);
		TestEqual(TEXT("20 + 2 * 0.8, started at a half"), B.Units[1].Stats.MaxHP, 22);
		TestEqual(TEXT("with full HP"), B.Units[1].HP, 22);
		TestEqual(TEXT("5 + 2 * 0.5, started at a half"), B.Units[1].Stats.Power, 6);
	}

	// Difficulty hardens the dead on top of their level.
	FCampaign Harsh;
	Harsh.Difficulty = EDifficulty::Harsh;
	Load(TEXT("\"unrested_level\":3,"), Ch, Error);
	Harsh.Prepare(Ch.Battle);
	TestEqual(TEXT("Harsh keeps the level"), Ch.Battle.UnrestedTemplate.Level, 3);
	TestEqual(TEXT("and adds 15% to the health of that level"), Ch.Battle.UnrestedTemplate.Stats.MaxHP, 25);
	TestEqual(TEXT("which the risen start with"), Ch.Battle.UnrestedTemplate.HP, 25);

	TestFalse(TEXT("Level 0 is refused"), Load(TEXT("\"unrested_level\":0,"), Ch, Error));
	TestTrue(TEXT("with a reason"), Error.Contains(TEXT("unrested_level")));
	return true;
}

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
	for (const TCHAR* Key : { TEXT("rokuta"), TEXT("sumire"), TEXT("hatsu"), TEXT("jinpachi"), TEXT("suzu"), TEXT("tsuzura") })
	{
		TestTrue(FString(Key) + TEXT(" has someone to talk to"), Data.Talks.ContainsByPredicate([Key](const FTalk& T) { return T.A == Key || T.B == Key; }));
	}
	return true;
}

#endif
