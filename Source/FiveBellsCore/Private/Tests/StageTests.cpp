#include "Campaign.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace FiveBells;

#define FB_STAGE_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, "FiveBells.Goals." Name, EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

namespace
{
	const TCHAR* const SeizeGoal = TEXT("{\"type\":\"seize\",\"tiles\":[[4,1],[7,1]],\"drains\":[[[5,2],[6,2]],[]]}");
	const TCHAR* const TogetherGoal = TEXT("{\"type\":\"defeat_together\",\"within\":2}");
	const TCHAR* const StagedGoal = TEXT("{\"type\":\"stages\",\"stages\":[{\"type\":\"survive\",\"rounds\":2,\"objective\":\"Hold\"},")
		TEXT("{\"type\":\"defeat_leader\",\"objective\":\"Drive them off\",\"metals\":[\"Arai\",\"Ishigane\",\"Shiomi\"],\"intro\":[{\"who\":\"X\",\"text\":\"Now\"}]}]}");
	const TCHAR* const StageCaptains = TEXT("[{\"unit\":\"levy\",\"at\":[9,0],\"mode\":\"hold\",\"leader\":true},{\"unit\":\"levy\",\"at\":[11,1],\"mode\":\"hold\",\"leader\":true}]");
	const TCHAR* const StageFoes = TEXT("[{\"unit\":\"levy\",\"at\":[11,1],\"mode\":\"hold\"},{\"unit\":\"warden\",\"at\":[10,0],\"mode\":\"hold\",\"leader\":true,\"stage\":2}]");

	/** Kanae, Gorou and Nagi on open ground, twelve wide, with a pool: (5,2) is deep and (6,2) shallow. */
	bool StageLoad(const FString& Goal, const FString& Foes, FChapter& Out, FString& Error, const FString& Extra = TEXT(",\"reward_rounds\":9"))
	{
		FString Units;
		FFileHelper::LoadFileToString(Units, *(FPaths::ProjectContentDir() / TEXT("Data/Units.json")));
		return LoadChapter(Units, TEXT("{\"map\":[\"............\",\"............\",\".....W~....#\"],\"heroes\":[{\"unit\":\"sayo\",\"at\":[1,1]},{\"unit\":\"gorou\",\"at\":[1,0]},{\"unit\":\"nagi\",\"at\":[0,1]}],\"foes\":")
			+ Foes + Extra + TEXT(",\"goal\":") + Goal + TEXT("}"), 5, Out, Error);
	}

	FBattle StageBattle(FAutomationTestBase& Test, const FString& Goal, const FString& Foes, const FString& Extra = TEXT(",\"reward_rounds\":9"))
	{
		FChapter Ch;
		FString Error;
		if (!StageLoad(Goal, Foes, Ch, Error, Extra))
		{
			Test.AddError(Error);
		}
		return Ch.Battle;
	}

	TArray<FBattleEvent> StagePass(FBattle& B)
	{
		TArray<FBattleEvent> Out;
		B.EndPlayerPhase(Out);
		for (int32 Guard = 0; Guard < 200 && B.StepEnemyPhase(Out); ++Guard) {}
		return Out;
	}

	/** One blow from Kanae that cannot miss and always forces its target out. */
	void StageFell(FBattle& B, int32 Whom)
	{
		B.Units[0].Weapon.Hit = 300;
		B.Units[0].Weapon.MaxRange = 50;
		B.Units[0].bActed = false;
		B.Units[Whom].HP = 1;
		TArray<FBattleEvent> Out;
		B.Attack(0, Whom, B.Units[0].Stance, Out);
	}

	int32 StageCount(const TArray<FBattleEvent>& Events, EEvent Type)
	{
		return Events.FilterByPredicate([Type](const FBattleEvent& E) { return E.Type == Type; }).Num();
	}

	FString StageState(const FBattle& B)
	{
		FString S = FString::Printf(TEXT("%d %d %d %d %d %s"), B.Round, B.Stage, B.Later.Num(), B.Tolls.Num(), B.Random.GetCurrentSeed(), *B.GoalProgress());
		for (const FUnit& U : B.Units)
		{
			S += FString::Printf(TEXT("|%d,%d %d %d%d"), U.Pos.X, U.Pos.Y, U.HP, U.bRetreated ? 1 : 0, U.bWaiting ? 1 : 0);
		}
		for (const ETerrain Tile : B.Grid.Tiles)
		{
			S.AppendInt(static_cast<int32>(Tile));
		}
		return S;
	}
}

FB_STAGE_TEST(FStageSearchTest, "Search")
bool FStageSearchTest::RunTest(const FString&)
{
	FBattle B = StageBattle(*this, TEXT("{\"type\":\"seize\",\"tiles\":[[4,1],[7,1]],\"clues\":[\"a boot\",\"a hat\"]}"), TEXT("[{\"unit\":\"levy\",\"at\":[11,0],\"mode\":\"hold\"}]"));
	if (B.Units.Num() != 4)
	{
		return false;
	}
	TArray<FBattleEvent> Out;
	TestEqual(TEXT("Two clues"), B.GoalProgress(), FString(TEXT("Found: 0 of 2")));
	TestTrue(TEXT("Walk to one"), B.MoveUnit(0, FIntPoint(4, 1), Out));
	const FBattleEvent* Found = Out.FindByPredicate([](const FBattleEvent& E) { return E.Type == EEvent::Gate; });
	TestTrue(TEXT("It says what was found"), Found && Found->Text == TEXT("Found: a boot"));
	TestTrue(TEXT("The board says so"), B.GoalMarks()[0].Text == TEXT("FOUND") && B.GoalMarks()[1].Text == TEXT("SEARCH"));
	StagePass(B);
	B.Units[1].Pos = FIntPoint(6, 1);
	B.MoveUnit(1, FIntPoint(7, 1), Out);
	TestEqual(TEXT("Both together win"), B.Outcome, EOutcome::Victory);
	return true;
}

FB_STAGE_TEST(FStageInterceptTest, "Intercept")
bool FStageInterceptTest::RunTest(const FString&)
{
	const FString Goal = TEXT("{\"type\":\"intercept\",\"units\":[\"archer\"],\"need\":1,\"tiles\":[[0,2]]}");
	const FString Foes = TEXT("[{\"unit\":\"archer\",\"at\":[11,0]},{\"unit\":\"archer\",\"at\":[11,1]},{\"unit\":\"levy\",\"at\":[10,0],\"mode\":\"hold\"}]");
	FBattle B = StageBattle(*this, Goal, Foes);
	if (B.Units.Num() != 6)
	{
		return false;
	}
	TestTrue(TEXT("Both archers carry letters, and the levy does not"), B.IsCourier(B.Units[3]) && B.IsCourier(B.Units[4]) && !B.IsCourier(B.Units[5]));
	TestTrue(TEXT("The couriers and the way out are marked"), B.GoalMarks().Num() == 3 && B.GoalMarks().Last().Text == TEXT("EXIT"));
	FBattle Free = B;
	StagePass(B);
	TestTrue(TEXT("They run for it"), B.Units[3].Pos.X < 11 && B.Units[4].Pos.X < 11);
	StageFell(B, 3);
	TestEqual(TEXT("Stopping as many as needed wins"), B.Outcome, EOutcome::Victory);

	for (int32 I = 0; I < 3; ++I)
	{
		Free.Units[I].Pos = FIntPoint(8 + I, 2); // out of the way
		Free.Units[I].Weapon.MinRange = Free.Units[I].Weapon.MaxRange = 0;
	}
	for (int32 I = 0; I < 12 && Free.Outcome == EOutcome::Ongoing; ++I)
	{
		StagePass(Free);
	}
	TestEqual(TEXT("If too many get away, it is lost"), Free.Outcome, EOutcome::Defeat);
	TestTrue(TEXT("and they have left the field"), Free.Units[3].bArrived && Free.Units[4].bArrived);
	FChapter Ch;
	FString Error;
	TestFalse(TEXT("A courier must be a foe"), StageLoad(TEXT("{\"type\":\"intercept\",\"units\":[\"gorou\"],\"tiles\":[[0,2]]}"), Foes, Ch, Error));
	return true;
}

FB_STAGE_TEST(FStageHoldTest, "HoldGround")
bool FStageHoldTest::RunTest(const FString&)
{
	FBattle B = StageBattle(*this, TEXT("{\"type\":\"hold_ground\",\"tiles\":[[2,1],[2,0],[3,0]],\"need\":2,\"rounds\":2}"), TEXT("[{\"unit\":\"levy\",\"at\":[11,0],\"mode\":\"hold\"}]"));
	if (B.Units.Num() != 4)
	{
		return false;
	}
	TArray<FBattleEvent> Out;
	B.MoveUnit(0, FIntPoint(2, 1), Out);
	StagePass(B);
	TestEqual(TEXT("One hero on one place is not enough"), B.Held, 0);
	B.MoveUnit(1, FIntPoint(2, 0), Out);
	TestEqual(TEXT("Stepping on it does not count yet"), B.Held, 0);
	StagePass(B);
	TestEqual(TEXT("Standing there as the round ends does"), B.Held, 1);
	FBattle Auto = B;
	TArray<FBattleEvent> Moves;
	while (Auto.StepAutoPlay(Moves)) {}
	TestTrue(TEXT("Auto-battle stands on enough of them"), Auto.TilesHeld() >= 2);
	B.Units[1].Pos = FIntPoint(0, 0);
	StagePass(B);
	TestTrue(TEXT("A round without them is no step back"), B.Held == 1 && B.Outcome == EOutcome::Ongoing);
	B.Units[2].Pos = FIntPoint(3, 0);
	StagePass(B);
	TestEqual(TEXT("Anyone may hold it, on any of the places"), B.Outcome, EOutcome::Victory);
	B = StageBattle(*this, TEXT("{\"type\":\"hold_ground\",\"tiles\":[[2,1],[2,0],[3,0]],\"need\":2,\"rounds\":2}"), TEXT("[{\"unit\":\"levy\",\"at\":[11,0],\"mode\":\"hold\"}]"));
	FBattle Few = B;
	Few.Units[1].bRetreated = Few.Units[2].bRetreated = true;
	StagePass(Few);
	TestEqual(TEXT("Too few to hold it have lost it"), Few.Outcome, EOutcome::Defeat);
	StageFell(B, 3);
	TestEqual(TEXT("Nor does anyone have to, once nobody is left to contest it"), B.Outcome, EOutcome::Victory);
	return true;
}

FB_STAGE_TEST(FStageArrivalTest, "Arrivals")
bool FStageArrivalTest::RunTest(const FString&)
{
	FBattle B = StageBattle(*this, TEXT("{\"type\":\"hold_ground\",\"tiles\":[[2,1],[2,0]],\"need\":2,\"rounds\":5}"),
		TEXT("[{\"unit\":\"levy\",\"at\":[11,0],\"mode\":\"hold\"},{\"unit\":\"levy\",\"at\":[11,1],\"mode\":\"hold\",\"round\":3}]"));
	if (B.Units.Num() != 5)
	{
		return false;
	}
	TestTrue(TEXT("The second one is not here yet, and is announced"), B.Units[4].bWaiting && B.NextArrival() == 3 && B.GoalProgress().Contains(TEXT("More foes in round 3")));
	StageFell(B, 3);
	TestEqual(TEXT("With more to come, an empty field is not won"), B.Outcome, EOutcome::Ongoing);
	StagePass(B);
	TestTrue(TEXT("Not in the second round"), B.Units[4].bWaiting);
	const TArray<FBattleEvent> Out = StagePass(B);
	TestTrue(TEXT("but in the third"), !B.Units[4].bWaiting && StageCount(Out, EEvent::Enter) == 1 && B.NextArrival() == 0);
	StageFell(B, 4);
	TestEqual(TEXT("When nobody is left and nobody will come, it is"), B.Outcome, EOutcome::Victory);
	return true;
}

FB_STAGE_TEST(FStageSeizeTest, "Seize")
bool FStageSeizeTest::RunTest(const FString&)
{
	const FString Foe = TEXT("[{\"unit\":\"levy\",\"at\":[11,0],\"mode\":\"hold\"}]");
	FBattle B = StageBattle(*this, SeizeGoal, Foe);
	if (B.Units.Num() != 4)
	{
		return false;
	}
	const FBattle Start = B;
	TArray<FBattleEvent> Out;
	TestEqual(TEXT("Two gates"), B.GoalProgress(), FString(TEXT("Gates open: 0 of 2")));
	TestTrue(TEXT("Walk to a gate"), B.MoveUnit(0, FIntPoint(4, 1), Out));
	TestEqual(TEXT("It opens as the move ends"), StageCount(Out, EEvent::Gate), 1);
	TestTrue(TEXT("and the hero can still act"), B.CanAct(0));
	TestEqual(TEXT("Deep water drains to shallows"), B.Grid.At(FIntPoint(5, 2)), ETerrain::Shallows);
	TestEqual(TEXT("and shallows to dry ground"), B.Grid.At(FIntPoint(6, 2)), ETerrain::Plain);
	TestEqual(TEXT("The board says so"), B.GoalMarks()[0].Text, FString(TEXT("OPEN")));
	TestEqual(TEXT("One is not enough"), B.Outcome, EOutcome::Ongoing);
	const FBattle One = B;

	// A foe on an open gate changes nothing, and neither does a foe on a closed one.
	B.Units[3].Pos = FIntPoint(8, 1);
	B.EndPlayerPhase(Out);
	B.MoveUnit(3, FIntPoint(7, 1), Out);
	TestEqual(TEXT("Foes open nothing"), B.Lit.Num(), 1);

	B = One;
	StagePass(B);
	B.Units[1].Pos = FIntPoint(6, 1);
	B.MoveUnit(1, FIntPoint(7, 1), Out);
	TestEqual(TEXT("The second gate wins"), B.Outcome, EOutcome::Victory);
	B = Start;
	TestTrue(TEXT("A rewind closes the gate and brings the water back"), B.Lit.Num() == 0 && B.Grid.At(FIntPoint(5, 2)) == ETerrain::DeepWater);
	B.MoveUnit(0, FIntPoint(4, 1), Out);
	TestEqual(TEXT("and it plays out the same way again"), StageState(B), StageState(One));

	// A tide that is in goes out with the gate and does not come back when its three rounds are over.
	B = StageBattle(*this, SeizeGoal, Foe, TEXT(",\"tolls\":[{\"round\":2,\"effect\":\"rising_tide\",\"tiles\":[[6,2]]}]"));
	StagePass(B);
	TestEqual(TEXT("The tide is in"), B.Grid.At(FIntPoint(6, 2)), ETerrain::DeepWater);
	B.MoveUnit(0, FIntPoint(4, 1), Out);
	TestEqual(TEXT("The gate lets it out"), B.Grid.At(FIntPoint(6, 2)), ETerrain::Plain);
	for (int32 I = 0; I < 4; ++I)
	{
		StagePass(B);
	}
	TestEqual(TEXT("for good"), B.Grid.At(FIntPoint(6, 2)), ETerrain::Plain);

	B = Start;
	for (int32 Id = 0; Id < 3; ++Id)
	{
		B.Units[Id].bRetreated = Id > 0;
	}
	B.Units[0].HP = 1;
	B.Units[0].Pos = FIntPoint(10, 0);
	B.Units[3].Weapon.Hit = 300;
	StagePass(B);
	TestEqual(TEXT("It is lost when nobody is left"), B.Outcome, EOutcome::Defeat);
	return true;
}

FB_STAGE_TEST(FStageTogetherTest, "DefeatTogether")
bool FStageTogetherTest::RunTest(const FString&)
{
	const FBattle Start = StageBattle(*this, TogetherGoal, StageCaptains);
	if (Start.Units.Num() != 5)
	{
		return false;
	}
	FBattle B = Start;
	TestEqual(TEXT("No count yet"), B.GoalProgress(), FString(TEXT("Captains out: 0 of 2")));
	StageFell(B, 3);
	TestEqual(TEXT("The first one starts it"), B.GoalProgress(), FString(TEXT("Captains out: 1 of 2     Rounds left before they come back: 2")));
	const FBattle First = B;
	StageFell(B, 4);
	TestEqual(TEXT("Both in one round wins"), B.Outcome, EOutcome::Victory);

	B = First;
	TestEqual(TEXT("Nobody is back after one round"), StageCount(StagePass(B), EEvent::Enter), 0);
	TestEqual(TEXT("One round left"), B.FirstOut + B.Goal.Within - B.Round, 1);
	const FBattle Second = B;
	StageFell(B, 4);
	TestEqual(TEXT("The last round still counts"), B.Outcome, EOutcome::Victory);

	B = Second;
	B.Units[0].Pos = FIntPoint(9, 0); // on the captain's post
	TestEqual(TEXT("Too slow, and the captain comes back"), StageCount(StagePass(B), EEvent::Enter), 1);
	TestTrue(TEXT("with half the HP"), B.Units[3].IsActive() && B.Units[3].HP == B.Units[3].Stats.MaxHP / 2);
	TestEqual(TEXT("beside the post if someone stands on it"), Distance(B.Units[3].Pos, FIntPoint(9, 0)), 1);
	TestEqual(TEXT("It is a setback, not a loss"), B.Outcome, EOutcome::Ongoing);
	TestEqual(TEXT("and the count is over"), B.GoalProgress(), FString(TEXT("Captains out: 0 of 2")));

	// Coming back is no way to earn XP.
	const auto Earned = [](FBattle& Now, int32 Whom)
	{
		const int32 Before = Now.Units[0].Level * 100 + Now.Units[0].XP;
		StageFell(Now, Whom);
		return Now.Units[0].Level * 100 + Now.Units[0].XP - Before;
	};
	FBattle Fresh = Start;
	const int32 FirstTime = Earned(Fresh, 3);
	TestEqual(TEXT("The second time out is worth 50 less"), Earned(B, 3), FirstTime - 50);
	StageFell(B, 4);
	TestEqual(TEXT("but it counts"), B.Outcome, EOutcome::Victory);

	B = Second;
	const FString Once = StageState((StagePass(B), B));
	B = Second;
	StagePass(B);
	TestEqual(TEXT("After a rewind it plays out the same way"), StageState(B), Once);
	return true;
}

FB_STAGE_TEST(FStageStagesTest, "Stages")
bool FStageStagesTest::RunTest(const FString&)
{
	const FString Tolls = TEXT(",\"reward_rounds\":9,\"tolls\":[{\"round\":3,\"effect\":\"turning\"},{\"round\":6,\"effect\":\"grave_fog\"}]");
	const FBattle Start = StageBattle(*this, StagedGoal, StageFoes, Tolls);
	if (Start.Units.Num() != 5)
	{
		return false;
	}
	FBattle B = Start;
	TArray<FBattleEvent> Out;
	TestTrue(TEXT("The late foe is not here yet"), !B.Units[4].IsActive() && !B.UnitAt(FIntPoint(10, 0)));
	TestFalse(TEXT("and cannot be struck"), B.Attack(0, 4, EStance::Stone, Out));
	TestEqual(TEXT("The first objective"), B.Goal.Objective, FString(TEXT("Hold")));
	StagePass(B);
	TestEqual(TEXT("One round is not enough"), B.Stage, 1);
	B.Units[0].HP = B.Units[1].HP = 10;
	B.Units[2].Pos = FIntPoint(10, 0); // where the late foe wants to be
	const FBattle Before = B;
	Out = StagePass(B);
	TestTrue(TEXT("Then the second stage begins"), B.Stage == 2 && B.Later.IsEmpty() && B.Outcome == EOutcome::Ongoing);
	TestEqual(TEXT("It is announced"), StageCount(Out, EEvent::Stage), 1);
	TestEqual(TEXT("with its objective"), B.Goal.Objective, FString(TEXT("Drive them off")));
	TestEqual(TEXT("and its goal"), B.GoalProgress(), FString(TEXT("Enemy leaders forced out: 0 of 1")));
	TestTrue(TEXT("The late foe comes to the nearest free tile"), B.Units[4].IsActive() && Distance(B.Units[4].Pos, FIntPoint(10, 0)) == 1);
	TestTrue(TEXT("at full strength"), B.Units[4].HP == B.Units[4].Stats.MaxHP);
	TestTrue(TEXT("It is the player's turn first"), B.Phase == ETeam::Player && B.Round == 3);
	TestEqual(TEXT("Only Kanae's own metal: 3 HP"), B.Units[0].HP, 13);
	TestTrue(TEXT("The bell still tolls"), B.NextToll() && B.NextToll()->Round == 6);
	const FString Once = StageState(B);
	B = Before;
	TestTrue(TEXT("A rewind goes back a stage"), B.Stage == 1 && !B.Units[4].IsActive() && B.Later.Num() == 1);
	StagePass(B);
	TestEqual(TEXT("and it plays out the same way"), StageState(B), Once);
	StageFell(B, 4);
	TestEqual(TEXT("The last stage wins"), B.Outcome, EOutcome::Victory);
	TestTrue(TEXT("and can earn the bonus"), B.EarnedReward());

	// Gorou and Nagi close, Kanae's bronze certain: all three metals.
	B = Before;
	B.Bonds.Add({ 1, 2, 25, 0 });
	StagePass(B);
	TestEqual(TEXT("Three metals heal 9 HP"), B.Units[1].HP, 19);
	TestNull(TEXT("and a full set ends the Toll"), B.NextToll());

	// Lost in the first stage is lost.
	B = Start;
	B.Units[1].bRetreated = B.Units[2].bRetreated = true;
	B.Units[0].HP = 1;
	B.Units[0].Pos = FIntPoint(10, 1);
	B.Units[3].Weapon.Hit = 300;
	StagePass(B);
	TestTrue(TEXT("No heroes, no second stage"), B.Outcome == EOutcome::Defeat && B.Stage == 1);

	// A stage that ends in the player's phase: the late foe acts in the enemy phase that follows, not before.
	B = StageBattle(*this, TEXT("{\"type\":\"stages\",\"stages\":[{\"type\":\"seize\",\"tiles\":[[4,1]],\"objective\":\"a\"},{\"type\":\"defeat_leader\",\"objective\":\"b\"}]}"), StageFoes);
	Out.Reset();
	B.MoveUnit(0, FIntPoint(4, 1), Out);
	TestTrue(TEXT("The gate brings the late foe"), B.Stage == 2 && B.Units[4].IsActive() && !B.CanAct(4));
	TestTrue(TEXT("The hero who opened it still acts"), B.CanAct(0));
	B.EndPlayerPhase(Out);
	TestTrue(TEXT("Then it is the foe's turn"), B.CanAct(4));

	// Difficulty reaches those who have not come yet.
	FCampaign Harsh;
	Harsh.Difficulty = EDifficulty::Harsh;
	B = Start;
	Harsh.Prepare(B);
	FUnit Older = Start.Units[4];
	for (int32 I = 0; I < Start.HarshLevels; ++I)
	{
		Older.LevelUp();
	}
	TestTrue(TEXT("Late foes gain the levels too"), Start.HarshLevels == 2 && B.Units[4].bWaiting && B.Units[4].Level == Start.Units[4].Level + 2
		&& B.Units[4].Stats.MaxHP == Older.Stats.MaxHP && B.Units[4].HP == B.Units[4].Stats.MaxHP);
	FCampaign Gentle;
	Gentle.Difficulty = EDifficulty::Gentle;
	B = Start;
	Gentle.Prepare(B);
	TestTrue(TEXT("and are weaker on Gentle"), B.Units[4].Stats.MaxHP == Start.Units[4].Stats.MaxHP * 80 / 100 && B.Units[4].HP == B.Units[4].Stats.MaxHP && B.Units[4].Weapon.Hit == Start.Units[4].Weapon.Hit - 15);
	return true;
}

FB_STAGE_TEST(FStageAutoTest, "AutoBattlePlaysStages")
bool FStageAutoTest::RunTest(const FString&)
{
	for (const TCHAR* Goal : { SeizeGoal, TogetherGoal, StagedGoal })
	{
		int32 Wins = 0;
		for (int32 Seed = 1; Seed <= 20; ++Seed)
		{
			FBattle B = StageBattle(*this, Goal, Goal == StagedGoal ? StageFoes : StageCaptains);
			B.Random.Initialize(Seed);
			TArray<FBattleEvent> Out;
			while (B.Outcome == EOutcome::Ongoing && B.Round <= 60)
			{
				while (B.StepAutoPlay(Out)) {}
				B.EndPlayerPhase(Out);
				while (B.StepEnemyPhase(Out)) {}
			}
			TestNotEqual(TEXT("It ends"), B.Outcome, EOutcome::Ongoing);
			Wins += B.Outcome == EOutcome::Victory ? 1 : 0;
		}
		TestTrue(FString::Printf(TEXT("Auto-battle mostly wins %s: %d of 20"), Goal, Wins), Wins >= 15);
	}
	return true;
}

FB_STAGE_TEST(FStageRoomTest, "AutoBattleLeavesRoom")
bool FStageRoomTest::RunTest(const FString&)
{
	// The company has run ahead of Kanae to the maple gate, and every tile Kanae could stop on is taken.
	FChapter Ch;
	FString Error;
	if (!LoadChapterFile(TEXT("Chapter03"), 6, Ch, Error))
	{
		AddError(Error);
		return false;
	}
	FBattle& B = Ch.Battle;
	B.Tolls.Reset();
	const FIntPoint Ahead[] = { { 10, 2 }, { 11, 2 }, { 12, 1 }, { 12, 2 }, { 13, 1 }, { 13, 2 } };
	int32 Placed = 0;
	for (FUnit& U : B.Units)
	{
		if (U.Key == FName(TEXT("sayo")))
		{
			U.Pos = FIntPoint(9, 2);
		}
		else if (U.IsHero() && Placed < UE_ARRAY_COUNT(Ahead))
		{
			U.Pos = Ahead[Placed++];
		}
		else
		{
			U.bRetreated = true;
		}
	}
	TArray<FBattleEvent> Out;
	while (B.Outcome == EOutcome::Ongoing && B.Round <= 10)
	{
		while (B.StepAutoPlay(Out)) {}
		B.EndPlayerPhase(Out);
		while (B.StepEnemyPhase(Out)) {}
	}
	TestEqual(TEXT("They make way and Kanae gets through"), B.Outcome, EOutcome::Victory);
	TestTrue(TEXT("without much delay"), B.Round <= 5);
	return true;
}

FB_STAGE_TEST(FStageDataTest, "StageData")
bool FStageDataTest::RunTest(const FString&)
{
	const auto Refused = [this](const TCHAR* What, const FString& Goal, const TCHAR* Reason, const TCHAR* Foes = StageFoes, const TCHAR* Extra = TEXT(",\"reward_rounds\":9"))
	{
		FChapter Ch;
		FString Error;
		TestFalse(What, StageLoad(Goal, Foes, Ch, Error, Extra));
		TestTrue(FString::Printf(TEXT("%s: \"%s\" mentions \"%s\""), What, *Error, Reason), Error.Contains(Reason));
	};
	const auto Staged = [](const TCHAR* First, const TCHAR* Second) { return FString::Printf(TEXT("{\"type\":\"stages\",\"stages\":[%s,%s]}"), First, Second); };
	const TCHAR* const Hold = TEXT("{\"type\":\"survive\",\"rounds\":2,\"objective\":\"a\"}");
	const TCHAR* const Fight = TEXT("{\"type\":\"defeat_leader\",\"objective\":\"b\"}");
	const TCHAR* const NoLate = TEXT("[{\"unit\":\"levy\",\"at\":[11,1]}]");

	Refused(TEXT("Gates without tiles"), TEXT("{\"type\":\"seize\",\"tiles\":[]}"), TEXT("no tiles"), StageCaptains);
	Refused(TEXT("A gate under water"), TEXT("{\"type\":\"seize\",\"tiles\":[[5,2]]}"), TEXT("blocked"), StageCaptains);
	Refused(TEXT("A hero on a gate"), TEXT("{\"type\":\"seize\",\"tiles\":[[1,1]]}"), TEXT("already stands"), StageCaptains);
	Refused(TEXT("Drains that do not match"), TEXT("{\"type\":\"seize\",\"tiles\":[[4,1],[7,1]],\"drains\":[[[5,2]]]}"), TEXT("one list for each"), StageCaptains);
	Refused(TEXT("Draining dry land"), TEXT("{\"type\":\"seize\",\"tiles\":[[4,1]],\"drains\":[[[3,1]]]}"), TEXT("dry already"), StageCaptains);
	Refused(TEXT("Drains for another goal"), TEXT("{\"type\":\"survive\",\"rounds\":2,\"drains\":[]}"), TEXT("drains"), StageCaptains);

	Refused(TEXT("Together without a limit"), TEXT("{\"type\":\"defeat_together\"}"), TEXT("within"), StageCaptains);
	Refused(TEXT("Together within no rounds"), TEXT("{\"type\":\"defeat_together\",\"within\":0}"), TEXT("within"), StageCaptains);
	Refused(TEXT("One captain is not together"), TogetherGoal, TEXT("needs 2"), TEXT("[{\"unit\":\"levy\",\"at\":[11,1],\"leader\":true}]"));

	Refused(TEXT("One stage"), FString::Printf(TEXT("{\"type\":\"stages\",\"stages\":[%s]}"), Hold), TEXT("at least 2"), NoLate);
	Refused(TEXT("Stages within stages"), Staged(Hold, StagedGoal), TEXT("stages"));
	Refused(TEXT("A stage without words"), Staged(Hold, TEXT("{\"type\":\"defeat_leader\"}")), TEXT("objective"));
	Refused(TEXT("Words without stages"), TEXT("{\"type\":\"survive\",\"rounds\":2,\"objective\":\"a\"}"), TEXT("objective"), NoLate);
	Refused(TEXT("A goal that must come first"), Staged(Hold, TEXT("{\"type\":\"beacons\",\"tiles\":[[4,1]],\"objective\":\"b\"}")), TEXT("first stage"));
	Refused(TEXT("Going back in time"), Staged(Hold, TEXT("{\"type\":\"survive\",\"rounds\":2,\"objective\":\"b\"}")), TEXT("later round"));
	Refused(TEXT("Metals at the start"), Staged(TEXT("{\"type\":\"survive\",\"rounds\":2,\"objective\":\"a\",\"metals\":[\"Arai\"]}"), Fight), TEXT("metals"));
	Refused(TEXT("The same metal twice"), Staged(Hold, TEXT("{\"type\":\"defeat_leader\",\"objective\":\"b\",\"metals\":[\"Arai\",\"Arai\"]}")), TEXT("different houses"));
	Refused(TEXT("A bonus nobody can earn"), StagedGoal, TEXT("bonus"), StageFoes, TEXT(",\"reward_rounds\":2"));
	Refused(TEXT("No bonus round"), StagedGoal, TEXT("bonus"), StageFoes, TEXT(""));
	Refused(TEXT("A leader who never comes"), Staged(Hold, Fight), TEXT("needs 1"), NoLate);
	Refused(TEXT("A leader who comes too late"), Staged(Fight, Hold), TEXT("needs 1"));
	Refused(TEXT("A foe for a stage there is not"), StagedGoal, TEXT("only 2"), TEXT("[{\"unit\":\"levy\",\"at\":[11,1],\"leader\":true,\"stage\":2},{\"unit\":\"levy\",\"at\":[11,0],\"stage\":3}]"));
	Refused(TEXT("A foe for the first stage"), StagedGoal, TEXT("from the second on"), TEXT("[{\"unit\":\"levy\",\"at\":[11,1],\"leader\":true,\"stage\":1}]"));
	Refused(TEXT("A late foe without stages"), TEXT("{\"type\":\"survive\",\"rounds\":9}"), TEXT("only 1"));

	FChapter Ch;
	FString Error;
	TestTrue(TEXT("The staged goal is sound"), StageLoad(StagedGoal, StageFoes, Ch, Error));
	TestTrue(TEXT("and its words are read"), Ch.StageIntros.Num() == 2 && Ch.StageIntros[0].IsEmpty() && Ch.StageIntros[1].Num() == 1);
	return true;
}

#endif
