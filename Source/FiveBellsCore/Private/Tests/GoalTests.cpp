#include "Campaign.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace FiveBells;

#define FB_GOAL_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, "FiveBells.Goals." Name, EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

namespace
{
	const TCHAR* const TwoPorters = TEXT("[{\"unit\":\"porter\",\"at\":[0,1]},{\"unit\":\"porter\",\"at\":[0,0]}]");
	const TCHAR* const FarLevy = TEXT("[{\"unit\":\"levy\",\"at\":[11,0],\"mode\":\"hold\"}]");
	const TCHAR* const EscortGoal = TEXT("{\"type\":\"escort\",\"units\":[\"porter\"],\"tiles\":[[8,1]],\"need\":2}");
	const TCHAR* const BeaconGoal = TEXT("{\"type\":\"beacons\",\"tiles\":[[4,1],[6,1],[8,1]],\"need\":2,\"rounds\":3}");
	const TCHAR* const TakeGoal = TEXT("{\"type\":\"take_and_escape\",\"item\":[4,1],\"name\":\"the ledger\",\"tiles\":[[1,2]]}");
	const TCHAR* const ReachGoal = TEXT("{\"type\":\"reach\",\"tiles\":[[5,1],[5,2]],\"unit\":\"sayo\"}");

	/** Kanae and Gorou on three rows of open ground, twelve wide. Goal is JSON, or empty for a chapter that has none. */
	bool LoadGoal(const FString& Goal, FChapter& Out, FString& Error, const FString& Allies = TEXT("[]"), const FString& Foes = FarLevy, const FString& Extra = FString())
	{
		FString Units;
		FFileHelper::LoadFileToString(Units, *(FPaths::ProjectContentDir() / TEXT("Data/Units.json")));
		FString Json = TEXT("{\"map\":[\"............\",\"............\",\"...........#\"],\"heroes\":[{\"unit\":\"sayo\",\"at\":[1,1]},{\"unit\":\"gorou\",\"at\":[1,0]}]");
		Json += TEXT(",\"allies\":") + Allies + TEXT(",\"foes\":") + Foes + Extra;
		Json += Goal.IsEmpty() ? FString(TEXT("}")) : TEXT(",\"goal\":") + Goal + TEXT("}");
		return LoadChapter(Units, Json, 5, Out, Error);
	}

	FBattle GoalBattle(FAutomationTestBase& Test, const FString& Goal, const FString& Allies = TEXT("[]"), const FString& Foes = FarLevy)
	{
		FChapter Ch;
		FString Error;
		if (!LoadGoal(Goal, Ch, Error, Allies, Foes))
		{
			Test.AddError(Error);
		}
		return Ch.Battle;
	}

	void EndRound(FBattle& B)
	{
		TArray<FBattleEvent> Out;
		B.EndPlayerPhase(Out);
		for (int32 Guard = 0; Guard < 200 && B.StepEnemyPhase(Out); ++Guard) {}
	}

	/** One strike that cannot miss, from anywhere. */
	void StrikeAt(FBattle& B, int32 By, int32 Whom)
	{
		B.Units[By].Weapon.Hit = 300;
		B.Units[By].Weapon.MinRange = 1;
		B.Units[By].Weapon.MaxRange = 50;
		B.Units[By].bActed = false;
		const ETeam Was = B.Phase;
		B.Phase = B.Units[By].Team == ETeam::Player ? ETeam::Player : ETeam::Enemy;
		TArray<FBattleEvent> Out;
		B.Attack(By, Whom, B.Units[By].Stance, Out);
		B.Phase = Was;
	}

	void ForceOut(FBattle& B, int32 By, int32 Whom)
	{
		B.Units[Whom].HP = 1;
		StrikeAt(B, By, Whom);
	}

	FString GoalState(const FBattle& B)
	{
		FString S = FString::Printf(TEXT("%d %d %d %s"), B.Round, static_cast<int32>(B.Outcome), B.Random.GetCurrentSeed(), *B.GoalProgress());
		for (const FUnit& U : B.Units)
		{
			S += FString::Printf(TEXT("|%d,%d %d %d%d"), U.Pos.X, U.Pos.Y, U.HP, U.bRetreated ? 1 : 0, U.bArrived ? 1 : 0);
		}
		return S;
	}
}

FB_GOAL_TEST(FGoalLeaderTest, "DefeatLeader")
bool FGoalLeaderTest::RunTest(const FString&)
{
	const FString Leaders = TEXT("[{\"unit\":\"levy\",\"at\":[9,0],\"mode\":\"hold\",\"leader\":true},{\"unit\":\"levy\",\"at\":[9,1],\"mode\":\"hold\",\"leader\":true},{\"unit\":\"levy\",\"at\":[9,2],\"mode\":\"hold\",\"leader\":true}]");
	FBattle B = GoalBattle(*this, TEXT("{\"type\":\"defeat_leader\",\"need\":2}"), TEXT("[]"), Leaders);
	if (B.Units.Num() != 5)
	{
		return false;
	}
	ForceOut(B, 0, 2);
	TestEqual(TEXT("One of two is not enough"), B.Outcome, EOutcome::Ongoing);
	TestEqual(TEXT("Progress is counted"), B.GoalProgress(), FString(TEXT("Enemy leaders forced out: 1 of 2")));
	ForceOut(B, 0, 4);
	TestEqual(TEXT("Two of three wins"), B.Outcome, EOutcome::Victory);

	for (const TCHAR* Goal : { TEXT(""), TEXT("{\"type\":\"defeat_leader\"}") })
	{
		B = GoalBattle(*this, Goal, TEXT("[]"), Leaders);
		ForceOut(B, 0, 2);
		ForceOut(B, 0, 3);
		TestEqual(TEXT("By default all must go"), B.Outcome, EOutcome::Ongoing);
		ForceOut(B, 0, 4);
		TestEqual(TEXT("and then it is won"), B.Outcome, EOutcome::Victory);
	}

	// A chapter with another goal may have a leader too, who is then just a strong enemy.
	for (const TCHAR* Goal : { EscortGoal, ReachGoal, BeaconGoal, TakeGoal, TEXT("{\"type\":\"survive\",\"rounds\":3}"), TEXT("{\"type\":\"protect\",\"units\":[\"porter\"],\"rounds\":3}") })
	{
		B = GoalBattle(*this, Goal, TwoPorters, TEXT("[{\"unit\":\"warden\",\"at\":[9,1],\"mode\":\"hold\",\"leader\":true}]"));
		ForceOut(B, 0, 4);
		TestTrue(TEXT("The leader is out"), B.Units[4].bRetreated);
		TestEqual(FString(TEXT("and that alone does not win ")) + Goal, B.Outcome, EOutcome::Ongoing);
	}
	return true;
}

FB_GOAL_TEST(FGoalEscortTest, "Escort")
bool FGoalEscortTest::RunTest(const FString&)
{
	const FBattle Start = GoalBattle(*this, EscortGoal, TwoPorters);
	if (Start.Units.Num() != 5)
	{
		return false;
	}
	FBattle B = Start;
	TArray<FBattleEvent> Out;
	TestTrue(TEXT("The player does not command allies"), !B.CanAct(2) && !B.MoveUnit(2, FIntPoint(2, 1), Out));
	EndRound(B);
	TestEqual(TEXT("With company they walk to the goal"), B.Units[2].Pos, FIntPoint(4, 1));
	TestTrue(TEXT("both of them"), B.Units[3].Pos.X >= 3);

	B.Units[0].Pos = FIntPoint(0, 1);
	B.Units[1].Pos = FIntPoint(0, 2);
	B.Units[3].Pos = FIntPoint(4, 0);
	EndRound(B);
	TestTrue(TEXT("They wait when no hero is near"), B.Units[2].Pos == FIntPoint(4, 1) && B.Units[3].Pos == FIntPoint(4, 0));

	B.Units[0].Pos = FIntPoint(5, 0);
	const FBattle Saved = B;
	EndRound(B);
	TestTrue(TEXT("The first one arrives and leaves the field"), B.Units[2].bArrived && !B.Units[2].IsActive() && !B.Units[2].bRetreated && !B.UnitAt(FIntPoint(8, 1)));
	TestEqual(TEXT("One of two is not enough"), B.Outcome, EOutcome::Ongoing);
	const FString Once = GoalState(B);
	B = Saved;
	TestFalse(TEXT("A rewind brings an arrival back"), B.Units[2].bArrived);
	EndRound(B);
	TestEqual(TEXT("and replays the same"), GoalState(B), Once);
	B.Units[0].Pos = FIntPoint(7, 2);
	EndRound(B);
	TestEqual(TEXT("The second one wins it"), B.Outcome, EOutcome::Victory);
	TestEqual(TEXT("before the enemy moves"), B.Phase, ETeam::Player);

	B = Start;
	B.RewardRounds = 9;
	B.Goal.Need = 1;
	StrikeAt(B, 4, 3);
	TestTrue(TEXT("Being struck beside a hero teaches an ally nothing"), B.Units[3].HP < B.Units[3].Stats.MaxHP && B.Units[3].XP == 0 && B.Bonds.IsEmpty());
	ForceOut(B, 4, 2);
	TestTrue(TEXT("An ally retreats like anyone"), B.Units[2].bRetreated);
	TestEqual(TEXT("One can still be spared"), B.Outcome, EOutcome::Ongoing);
	B.Units[3].bArrived = true;
	ForceOut(B, 0, 4);
	TestEqual(TEXT("Then it is won"), B.Outcome, EOutcome::Victory);
	TestTrue(TEXT("and an ally's retreat does not cost the bonus"), B.EarnedReward());

	FCampaign Company;
	B.Bonds.Add({ 0, 2, 30, 0 }); // even if the data gave them one
	Company.CompleteChapter(TEXT("One"), B);
	TestEqual(TEXT("Allies never join the company"), Company.Heroes.Num(), 2);
	TestEqual(TEXT("nor its bonds"), Company.BondPoints(TEXT("sayo"), TEXT("porter")), 0);
	FHeroRecord& Odd = Company.Heroes.AddDefaulted_GetRef();
	Odd.Key = TEXT("porter");
	Odd.Level = 9;
	FBattle Next = Start;
	Company.Prepare(Next);
	TestEqual(TEXT("nor take a hero's level"), Next.Units[2].Level, 1);

	B = Start;
	ForceOut(B, 4, 3);
	TestEqual(TEXT("Too few left is a loss"), B.Outcome, EOutcome::Defeat);
	B = Start;
	ForceOut(B, 4, 0);
	TestEqual(TEXT("One hero can go"), B.Outcome, EOutcome::Ongoing);
	ForceOut(B, 4, 1);
	TestEqual(TEXT("but allies do not hold the field alone"), B.Outcome, EOutcome::Defeat);

	B = Start;
	B.Units[4].Pos = FIntPoint(8, 1);
	B.Units[0].Pos = FIntPoint(5, 0);
	B.Units[2].Pos = FIntPoint(6, 1);
	B.EndPlayerPhase(Out);
	TestEqual(TEXT("A goal tile held by a foe is approached"), B.Units[2].Pos, FIntPoint(7, 1));
	return true;
}

FB_GOAL_TEST(FGoalReachTest, "Reach")
bool FGoalReachTest::RunTest(const FString&)
{
	FBattle Start = GoalBattle(*this, ReachGoal);
	if (Start.Units.Num() != 3)
	{
		return false;
	}
	Start.Units[1].Pos = FIntPoint(2, 0);
	FBattle B = Start;
	TArray<FBattleEvent> Out;
	TestTrue(TEXT("Another hero can stand there"), B.MoveUnit(1, FIntPoint(5, 1), Out));
	TestEqual(TEXT("but does not count"), B.Outcome, EOutcome::Ongoing);
	B = Start;
	TestTrue(TEXT("Move"), B.MoveUnit(0, FIntPoint(4, 2), Out));
	TestEqual(TEXT("Close does not count"), B.Outcome, EOutcome::Ongoing);
	B = Start;
	Out.Reset();
	B.MoveUnit(0, FIntPoint(5, 1), Out);
	TestEqual(TEXT("Ending a move there wins"), B.Outcome, EOutcome::Victory);
	TestTrue(TEXT("and says so"), Out.ContainsByPredicate([](const FBattleEvent& E) { return E.Type == EEvent::Victory; }));
	B = Start;
	TestEqual(TEXT("A rewind takes the win back"), B.Outcome, EOutcome::Ongoing);
	ForceOut(B, 2, 1);
	TestEqual(TEXT("Others can retreat"), B.Outcome, EOutcome::Ongoing);
	B = Start;
	ForceOut(B, 2, 0);
	TestEqual(TEXT("The named hero cannot, even with others still standing"), B.Outcome, EOutcome::Defeat);
	return true;
}

FB_GOAL_TEST(FGoalSurviveTest, "Survive")
bool FGoalSurviveTest::RunTest(const FString&)
{
	const FBattle Start = GoalBattle(*this, TEXT("{\"type\":\"survive\",\"rounds\":2}"), TwoPorters);
	if (Start.Units.Num() != 5)
	{
		return false;
	}
	FBattle B = Start;
	ForceOut(B, 0, 4);
	TestEqual(TEXT("An empty field is not yet a win"), B.Outcome, EOutcome::Ongoing);
	EndRound(B);
	TestTrue(TEXT("Nor is round 1"), B.Outcome == EOutcome::Ongoing && B.Round == 2);
	const FBattle Saved = B;
	TArray<FBattleEvent> Out;
	B.EndPlayerPhase(Out);
	TestEqual(TEXT("The last enemy phase has to be faced"), B.Outcome, EOutcome::Ongoing);
	B.StepEnemyPhase(Out);
	TestTrue(TEXT("Then it is won, still in that round"), B.Outcome == EOutcome::Victory && B.Round == 2);
	TestTrue(TEXT("with the bonus"), B.EarnedReward());
	TestEqual(TEXT("Progress is full"), B.GoalProgress(), FString(TEXT("Rounds held: 2 of 2")));
	B = Saved;
	TestEqual(TEXT("A rewind goes back to one round held"), B.GoalProgress(), FString(TEXT("Rounds held: 1 of 2")));

	B = Start;
	ForceOut(B, 4, 0);
	ForceOut(B, 4, 1);
	TestEqual(TEXT("No hero left is a loss, whoever else stands"), B.Outcome, EOutcome::Defeat);
	return true;
}

FB_GOAL_TEST(FGoalProtectTest, "Protect")
bool FGoalProtectTest::RunTest(const FString&)
{
	const FBattle Start = GoalBattle(*this, TEXT("{\"type\":\"protect\",\"units\":[\"porter\"],\"need\":1,\"rounds\":2}"), TwoPorters);
	if (Start.Units.Num() != 5)
	{
		return false;
	}
	FBattle B = Start;
	EndRound(B);
	TestEqual(TEXT("Protected allies hold still"), B.Units[2].Pos, Start.Units[2].Pos);
	ForceOut(B, 4, 2);
	TestEqual(TEXT("One can be spared"), B.Outcome, EOutcome::Ongoing);
	const FBattle Saved = B;
	EndRound(B);
	TestEqual(TEXT("Holding for the rounds wins"), B.Outcome, EOutcome::Victory);
	B = Saved;
	ForceOut(B, 4, 3);
	TestEqual(TEXT("Losing too many loses at once"), B.Outcome, EOutcome::Defeat);
	B = Saved;
	TestTrue(TEXT("and a rewind undoes it"), B.Outcome == EOutcome::Ongoing && B.Units[3].IsActive());

	// An ally that cannot move, such as a lantern, never gains any movement or carries anyone.
	B = Start;
	B.Units[2].Move = 0;
	B.Units[2].bCarrying = true;
	TestEqual(TEXT("Rooted stays rooted"), B.MoveOf(B.Units[2]), 0);
	B.Units[1].Pos = FIntPoint(5, 0);
	B.Units[3].Pos = FIntPoint(9, 2);
	ForceOut(B, 4, 0);
	TestFalse(TEXT("and carries nobody"), B.Units[2].bCarryNext);
	return true;
}

FB_GOAL_TEST(FGoalBeaconTest, "Beacons")
bool FGoalBeaconTest::RunTest(const FString&)
{
	const FBattle Start = GoalBattle(*this, BeaconGoal);
	if (Start.Units.Num() != 3)
	{
		return false;
	}
	FBattle B = Start;
	TArray<FBattleEvent> Out;
	TestTrue(TEXT("Walk to a beacon"), B.MoveUnit(0, FIntPoint(4, 1), Out));
	TestTrue(TEXT("It is lit"), B.Lit.Num() == 1 && Out.ContainsByPredicate([](const FBattleEvent& E) { return E.Type == EEvent::Beacon; }));
	TestEqual(TEXT("Progress"), B.GoalProgress(), FString(TEXT("Beacons lit: 1 of 2     Round 1 of 3")));
	TestEqual(TEXT("One of two is not enough"), B.Outcome, EOutcome::Ongoing);
	TestTrue(TEXT("The board says so"), B.GoalMarks().Num() == 3 && B.GoalMarks()[0].bDone && !B.GoalMarks()[1].bDone);
	const FBattle Saved = B;
	EndRound(B);
	TestEqual(TEXT("It stays lit"), B.Lit.Num(), 1);
	B.Units[1].Pos = FIntPoint(4, 0);
	B.Units[0].Pos = FIntPoint(3, 1);
	B.MoveUnit(1, FIntPoint(4, 1), Out);
	TestEqual(TEXT("and counts once"), B.Lit.Num(), 1);
	B.MoveUnit(0, FIntPoint(6, 1), Out);
	TestEqual(TEXT("The second wins"), B.Outcome, EOutcome::Victory);
	B = Start;
	TestEqual(TEXT("A rewind puts them out"), B.Lit.Num(), 0);

	// A foe on a beacon neither lights it nor puts it out.
	B = Saved;
	B.Units[2].Pos = FIntPoint(7, 1);
	B.EndPlayerPhase(Out);
	TestTrue(TEXT("A foe can stand on one"), B.MoveUnit(2, FIntPoint(6, 1), Out));
	TestEqual(TEXT("without lighting it"), B.Lit.Num(), 1);

	B = Saved;
	EndRound(B);
	EndRound(B);
	TestTrue(TEXT("The last round can still be played"), B.Outcome == EOutcome::Ongoing && B.Round == 3);
	EndRound(B);
	TestEqual(TEXT("Then time is up"), B.Outcome, EOutcome::Defeat);
	B = GoalBattle(*this, TEXT("{\"type\":\"beacons\",\"tiles\":[[4,1],[6,1]]}"));
	TestEqual(TEXT("By default all are needed"), B.GoalNeed(), 2);
	for (int32 Round = 0; Round < 5; ++Round)
	{
		EndRound(B);
	}
	TestEqual(TEXT("and there is no limit"), B.Outcome, EOutcome::Ongoing);
	return true;
}

FB_GOAL_TEST(FGoalTakeTest, "TakeAndEscape")
bool FGoalTakeTest::RunTest(const FString&)
{
	const FBattle Start = GoalBattle(*this, TakeGoal);
	if (Start.Units.Num() != 3)
	{
		return false;
	}
	FBattle B = Start;
	TArray<FBattleEvent> Out;
	TestTrue(TEXT("Leaving empty-handed"), B.MoveUnit(1, FIntPoint(1, 2), Out));
	TestEqual(TEXT("wins nothing"), B.Outcome, EOutcome::Ongoing);
	TestEqual(TEXT("Foes wait"), B.Units[2].Mode, EMode::Hold);
	B = Start;
	TestTrue(TEXT("Walk to the item"), B.MoveUnit(0, FIntPoint(4, 1), Out));
	TestEqual(TEXT("and it is taken"), B.Holder, 0);
	TestEqual(TEXT("Taking it raises the alarm"), B.Units[2].Mode, EMode::Charge);
	TestTrue(TEXT("Foes want the holder"), B.Units[0].bInGoal);
	const FBattle Taken = B;
	EndRound(B);
	B.MoveUnit(1, FIntPoint(1, 2), Out);
	TestEqual(TEXT("Only the holder counts"), B.Outcome, EOutcome::Ongoing);
	B.Units[1].Pos = FIntPoint(0, 0);
	TestTrue(TEXT("The holder walks out"), B.MoveUnit(0, FIntPoint(1, 2), Out));
	TestEqual(TEXT("and wins"), B.Outcome, EOutcome::Victory);

	B = Taken;
	ForceOut(B, 2, 0);
	TestTrue(TEXT("A holder who retreats drops it there"), B.Holder == INDEX_NONE && B.ItemAt == FIntPoint(4, 1) && !B.Units[0].bInGoal);
	TestEqual(TEXT("which is not a loss"), B.Outcome, EOutcome::Ongoing);
	B.Units[2].Pos = FIntPoint(5, 1);
	B.EndPlayerPhase(Out);
	B.MoveUnit(2, FIntPoint(4, 1), Out);
	TestEqual(TEXT("Foes do not pick it up"), B.Holder, static_cast<int32>(INDEX_NONE));
	B = Taken;
	ForceOut(B, 2, 0);
	B.MoveUnit(1, FIntPoint(4, 1), Out);
	TestEqual(TEXT("but another hero can"), B.Holder, 1);
	B = Start;
	TestTrue(TEXT("A rewind puts it back"), B.Holder == INDEX_NONE && B.ItemAt == FIntPoint(4, 1) && B.Units[2].Mode == EMode::Hold);
	ForceOut(B, 2, 0);
	ForceOut(B, 2, 1);
	TestEqual(TEXT("No hero left is a loss"), B.Outcome, EOutcome::Defeat);

	// A lantern that goes dark is not a burden to anyone.
	B = GoalBattle(*this, TEXT("{\"type\":\"protect\",\"units\":[\"porter\"],\"need\":1,\"rounds\":2}"), TwoPorters);
	if (B.Units.Num() == 5)
	{
		B.Units[2].Move = 0;
		ForceOut(B, 4, 2);
		TestFalse(TEXT("Nobody carries a lantern"), B.Units.ContainsByPredicate([](const FUnit& U) { return U.bCarryNext; }));
	}
	return true;
}

FB_GOAL_TEST(FGoalEnemyTest, "EnemiesPursueThem")
bool FGoalEnemyTest::RunTest(const FString&)
{
	const auto LevyAfterRound = [this](const TCHAR* Goal)
	{
		FBattle B = GoalBattle(*this, Goal, TEXT("[{\"unit\":\"porter\",\"at\":[0,2]}]"), TEXT("[{\"unit\":\"levy\",\"at\":[6,2]}]"));
		if (B.Units.Num() != 4)
		{
			return FIntPoint(-1, -1);
		}
		B.Units[0].Pos = FIntPoint(9, 1); // nearer to the levy than the porter is, but out of its reach
		B.Units[3].Move = 2;
		EndRound(B);
		return B.Units[3].Pos;
	};
	TestTrue(TEXT("With no ward a raider marches on the nearest"), LevyAfterRound(TEXT("{\"type\":\"survive\",\"rounds\":3}")).X > 6);
	TestEqual(TEXT("but goes past a hero for someone the goal names"), LevyAfterRound(TEXT("{\"type\":\"protect\",\"units\":[\"porter\"],\"rounds\":3}")), FIntPoint(4, 2));

	// Two porters side by side, alike in everything but the goal. Ties go to the first, the goal to the second.
	FBattle B = GoalBattle(*this, TEXT("{\"type\":\"protect\",\"units\":[\"porter\"],\"rounds\":3}"), TEXT("[{\"unit\":\"porter\",\"at\":[4,0]},{\"unit\":\"porter\",\"at\":[4,2]}]"), TEXT("[{\"unit\":\"levy\",\"at\":[7,1]}]"));
	if (B.Units.Num() != 5)
	{
		return false;
	}
	B.Units[0].Pos = FIntPoint(0, 1);
	B.Units[1].Pos = FIntPoint(0, 0);
	B.Units[2].bInGoal = false;
	TArray<FBattleEvent> Out;
	B.EndPlayerPhase(Out);
	Out.Reset();
	B.StepEnemyPhase(Out);
	const FBattleEvent* Blow = Out.FindByPredicate([](const FBattleEvent& E) { return E.Type == EEvent::Strike || E.Type == EEvent::Miss; });
	TestTrue(TEXT("Of two equal targets it strikes the one the goal names"), Blow && Blow->Target == 3);
	return true;
}

FB_GOAL_TEST(FGoalAutoTest, "AutoBattlePlaysThem")
bool FGoalAutoTest::RunTest(const FString&)
{
	const auto PlayOut = [this](FBattle& B, const FString& What)
	{
		TArray<FBattleEvent> Out;
		while (B.Outcome == EOutcome::Ongoing && B.Round <= 40)
		{
			while (B.StepAutoPlay(Out)) {}
			EndRound(B);
		}
		TestNotEqual(What + TEXT(" comes to an end"), B.Outcome, EOutcome::Ongoing);
	};

	// With nobody in the way each goal is simply carried out.
	const TPair<const TCHAR*, const TCHAR*> Goals[] = {
		{ TEXT("Escort"), EscortGoal },
		{ TEXT("Reach"), TEXT("{\"type\":\"reach\",\"tiles\":[[10,2]],\"unit\":\"sayo\"}") },
		{ TEXT("Survive"), TEXT("{\"type\":\"survive\",\"rounds\":4}") },
		{ TEXT("Protect"), TEXT("{\"type\":\"protect\",\"units\":[\"porter\"],\"rounds\":4}") },
		{ TEXT("Beacons"), TEXT("{\"type\":\"beacons\",\"tiles\":[[4,1],[8,1],[11,1]],\"rounds\":6}") },
		{ TEXT("Take and escape"), TEXT("{\"type\":\"take_and_escape\",\"item\":[9,1],\"name\":\"the ledger\",\"tiles\":[[0,2]]}") },
	};
	for (const TPair<const TCHAR*, const TCHAR*>& Goal : Goals)
	{
		FBattle B = GoalBattle(*this, Goal.Value, TwoPorters, TEXT("[]"));
		PlayOut(B, Goal.Key);
		TestEqual(FString(Goal.Key) + TEXT(" is won in peace"), B.Outcome, EOutcome::Victory);
	}

	int32 Wins = 0;
	constexpr int32 Runs = 20;
	for (int32 Seed = 1; Seed <= Runs; ++Seed)
	{
		FString First;
		for (int32 Pass = 0; Pass < 2; ++Pass)
		{
			FChapter Ch;
			FString Error;
			if (!LoadChapterFile(TEXT("Test/Escort"), Seed, Ch, Error))
			{
				AddError(Error);
				return false;
			}
			PlayOut(Ch.Battle, TEXT("The escort under attack"));
			Wins += Pass == 0 && Ch.Battle.Outcome == EOutcome::Victory ? 1 : 0;
			First = Pass == 0 ? GoalState(Ch.Battle) : First;
			TestEqual(TEXT("The same seed plays the same"), GoalState(Ch.Battle), First);
		}
	}
	AddInfo(FString::Printf(TEXT("Balance: auto-battle won the test escort %d of %d times"), Wins, Runs));
	TestTrue(TEXT("Auto-battle can win an escort under attack"), Wins > 0);
	return true;
}

FB_GOAL_TEST(FGoalDataTest, "Data")
bool FGoalDataTest::RunTest(const FString&)
{
	const auto Refused = [this](const TCHAR* What, const TCHAR* Goal, const TCHAR* Reason, const TCHAR* Extra = TEXT(""), const TCHAR* Allies = TwoPorters)
	{
		FChapter Ch;
		FString Error;
		TestFalse(What, LoadGoal(Goal, Ch, Error, Allies, FarLevy, Extra));
		TestTrue(FString::Printf(TEXT("%s: \"%s\" mentions \"%s\""), What, *Error, Reason), Error.Contains(Reason));
	};
	Refused(TEXT("No goal and no leader"), TEXT(""), TEXT("no enemy leader"));
	Refused(TEXT("A leader goal without a leader"), TEXT("{\"type\":\"defeat_leader\"}"), TEXT("needs 1"));
	Refused(TEXT("An unknown type"), TEXT("{\"type\":\"dance\"}"), TEXT("dance"));
	Refused(TEXT("No type"), TEXT("{}"), TEXT("no type"));
	Refused(TEXT("Not an object"), TEXT("\"survive\""), TEXT("object"));
	Refused(TEXT("No rounds"), TEXT("{\"type\":\"survive\"}"), TEXT("rounds"));
	Refused(TEXT("Zero rounds"), TEXT("{\"type\":\"survive\",\"rounds\":0}"), TEXT("rounds"));
	Refused(TEXT("Half a round"), TEXT("{\"type\":\"survive\",\"rounds\":2.5}"), TEXT("rounds"));
	Refused(TEXT("Rounds as text"), TEXT("{\"type\":\"survive\",\"rounds\":\"3\"}"), TEXT("rounds"));
	Refused(TEXT("A field it does not use"), TEXT("{\"type\":\"survive\",\"rounds\":3,\"need\":1}"), TEXT("need"));
	Refused(TEXT("A bonus nobody can earn"), TEXT("{\"type\":\"survive\",\"rounds\":3}"), TEXT("bonus"), TEXT(",\"reward_rounds\":2"));
	Refused(TEXT("No tiles"), TEXT("{\"type\":\"reach\",\"tiles\":[],\"unit\":\"sayo\"}"), TEXT("no tiles"));
	Refused(TEXT("A tile off the map"), TEXT("{\"type\":\"reach\",\"tiles\":[[40,1]],\"unit\":\"sayo\"}"), TEXT("off the map"));
	Refused(TEXT("Tiles without brackets"), TEXT("{\"type\":\"reach\",\"tiles\":[4,1],\"unit\":\"sayo\"}"), TEXT("Goal tile"));
	Refused(TEXT("A tile in a wall"), TEXT("{\"type\":\"reach\",\"tiles\":[[11,2]],\"unit\":\"sayo\"}"), TEXT("blocked"));
	Refused(TEXT("Starting on the goal"), TEXT("{\"type\":\"reach\",\"tiles\":[[1,1]],\"unit\":\"sayo\"}"), TEXT("already stands"));
	Refused(TEXT("A hero who is not here"), TEXT("{\"type\":\"reach\",\"tiles\":[[5,1]],\"unit\":\"fumi\"}"), TEXT("fumi"));
	Refused(TEXT("An ally as the hero"), TEXT("{\"type\":\"reach\",\"tiles\":[[5,1]],\"unit\":\"porter\"}"), TEXT("porter"));
	Refused(TEXT("A hero as the ally"), TEXT("{\"type\":\"protect\",\"units\":[\"sayo\"],\"rounds\":3}"), TEXT("sayo"));
	Refused(TEXT("Nobody to protect"), TEXT("{\"type\":\"protect\",\"units\":[],\"rounds\":3}"), TEXT("needs 1"));
	Refused(TEXT("Needing more than there are"), TEXT("{\"type\":\"protect\",\"units\":[\"porter\"],\"need\":3,\"rounds\":3}"), TEXT("needs 3"));
	Refused(TEXT("A hero who is also an ally"), TEXT("{\"type\":\"survive\",\"rounds\":3}"), TEXT("both"), TEXT(""), TEXT("[{\"unit\":\"sayo\",\"at\":[5,1]}]"));

	Refused(TEXT("Beacons without tiles"), TEXT("{\"type\":\"beacons\",\"tiles\":[]}"), TEXT("no tiles"));
	Refused(TEXT("More beacons than there are"), TEXT("{\"type\":\"beacons\",\"tiles\":[[5,1]],\"need\":2}"), TEXT("needs 2"));
	Refused(TEXT("A beacon in a wall"), TEXT("{\"type\":\"beacons\",\"tiles\":[[11,2]]}"), TEXT("blocked"));
	Refused(TEXT("A hero on a beacon"), TEXT("{\"type\":\"beacons\",\"tiles\":[[1,1]]}"), TEXT("already stands"));
	Refused(TEXT("A bonus after the last round"), TEXT("{\"type\":\"beacons\",\"tiles\":[[5,1]],\"rounds\":3}"), TEXT("last round"), TEXT(",\"reward_rounds\":4"));
	Refused(TEXT("No item"), TEXT("{\"type\":\"take_and_escape\",\"name\":\"x\",\"tiles\":[[5,1]]}"), TEXT("item"));
	Refused(TEXT("No item name"), TEXT("{\"type\":\"take_and_escape\",\"item\":[4,1],\"tiles\":[[5,1]]}"), TEXT("name"));
	Refused(TEXT("An item off the map"), TEXT("{\"type\":\"take_and_escape\",\"item\":[40,1],\"name\":\"x\",\"tiles\":[[5,1]]}"), TEXT("off the map"));
	Refused(TEXT("An item in a wall"), TEXT("{\"type\":\"take_and_escape\",\"item\":[11,2],\"name\":\"x\",\"tiles\":[[5,1]]}"), TEXT("Item tile"));
	Refused(TEXT("An item on the exit"), TEXT("{\"type\":\"take_and_escape\",\"item\":[5,1],\"name\":\"x\",\"tiles\":[[5,1]]}"), TEXT("already lies"));
	Refused(TEXT("An item for a goal that has none"), TEXT("{\"type\":\"survive\",\"rounds\":3,\"item\":[4,1]}"), TEXT("item"));

	// Deep water across the only way, so that no porter could ever get there.
	FChapter Ch;
	FString Error, Units;
	FFileHelper::LoadFileToString(Units, *(FPaths::ProjectContentDir() / TEXT("Data/Units.json")));
	TestFalse(TEXT("A goal with no way to it"), LoadChapter(Units, TEXT("{\"map\":[\"...W.\"],\"heroes\":[{\"unit\":\"sayo\",\"at\":[0,0]}],\"allies\":[{\"unit\":\"porter\",\"at\":[1,0]}],\"goal\":{\"type\":\"escort\",\"units\":[\"porter\"],\"tiles\":[[4,0]]}}"), 1, Ch, Error));
	TestTrue(TEXT("says so"), Error.Contains(TEXT("only 0")));

	TestTrue(TEXT("No foes are needed to survive"), LoadGoal(TEXT("{\"type\":\"survive\",\"rounds\":3}"), Ch, Error, TwoPorters, TEXT("[]")));
	TestEqual(TEXT("The bonus follows the rounds"), Ch.Battle.RewardRounds, 3);
	TestTrue(TEXT("Allies are placed on the player's side"), Ch.Battle.Units.Num() == 4 && Ch.Battle.Units[2].Team == ETeam::Player && Ch.Battle.Units[2].bAlly && !Ch.Battle.Units[2].bInGoal);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAllyRoundTest, "FiveBells.Goals.AlliesGoRound", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAllyRoundTest::RunTest(const FString&)
{
	// A villager with move 2, and two friends on the straight way.
	FBattle B;
	B.Grid.Width = 7;
	B.Grid.Height = 2;
	B.Grid.Tiles.Init(ETerrain::Plain, 14);
	B.Goal.Type = EGoal::Escort;
	B.Goal.Tiles = { FIntPoint(6, 0) };
	const auto Add = [&B](FIntPoint At, bool bAlly)
	{
		FUnit& U = B.Units.AddDefaulted_GetRef();
		U.Id = B.Units.Num() - 1;
		U.Pos = At;
		U.bAlly = U.bInGoal = bAlly;
		U.Move = 2;
		U.HP = U.Stats.MaxHP = 10;
	};
	Add(FIntPoint(0, 0), true);
	Add(FIntPoint(1, 0), false);
	Add(FIntPoint(2, 0), false);
	TArray<FBattleEvent> Out;
	B.EndPlayerPhase(Out);
	TestEqual(TEXT("They go round whoever stands in the way"), B.Units[0].Pos, FIntPoint(1, 1));
	return true;
}

#endif
