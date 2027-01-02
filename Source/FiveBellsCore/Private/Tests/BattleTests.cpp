#include "Chapter.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace FiveBells;

#define FB_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, "FiveBells." Name, EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

namespace
{
	/** An open field with one hero and one captain, both average, weapons that never miss or crit. */
	FBattle Duel(int32 Width = 9, int32 Height = 3)
	{
		FBattle B;
		B.Grid.Width = Width;
		B.Grid.Height = Height;
		B.Grid.Tiles.Init(ETerrain::Plain, Width * Height);
		for (int32 I = 0; I < 2; ++I)
		{
			FUnit& U = B.Units.AddDefaulted_GetRef();
			U.Id = I;
			U.Team = I == 0 ? ETeam::Player : ETeam::Enemy;
			U.bLeader = I == 1;
			U.Stats.MaxHP = U.HP = 20;
			U.Stats.Power = 6;
			U.Stats.Skill = U.Stats.Speed = 5;
			U.Stats.Guard = 4;
			U.Weapon.Might = 6;
			U.Weapon.Hit = 100;
			U.Pos = FIntPoint(I == 0 ? 0 : 1, 1);
		}
		B.UnrestedTemplate = B.Units[1];
		B.UnrestedTemplate.bLeader = false;
		B.Random.Initialize(7);
		return B;
	}

	FUnit& AddAlly(FBattle& B, FIntPoint Pos)
	{
		FUnit U = B.Units[0];
		U.Id = B.Units.Num();
		U.Pos = Pos;
		return B.Units[B.Units.Add(U)];
	}

	void FinishEnemyPhase(FBattle& B, TArray<FBattleEvent>& Out)
	{
		for (int32 Guard = 0; Guard < 200 && B.StepEnemyPhase(Out); ++Guard) {}
	}

	void PassRound(FBattle& B)
	{
		TArray<FBattleEvent> Out;
		B.EndPlayerPhase(Out);
		FinishEnemyPhase(B, Out);
	}

	/** A short description of everything that matters, for comparing two runs. */
	FString Fingerprint(const FBattle& B)
	{
		FString S = FString::Printf(TEXT("r%d o%d s%d"), B.Round, static_cast<int32>(B.Outcome), B.Random.GetCurrentSeed());
		for (const FUnit& U : B.Units)
		{
			S += FString::Printf(TEXT("|%d:%d,%d hp%d st%d xp%d r%d"), U.Id, U.Pos.X, U.Pos.Y, U.HP, static_cast<int32>(U.Stance), U.Level * 100 + U.XP, U.bRetreated);
		}
		return S;
	}
}

FB_TEST(FStanceTest, "Rules.Stances")
bool FStanceTest::RunTest(const FString&)
{
	TestEqual(TEXT("Stone beats Wind"), StanceEdge(EStance::Stone, EStance::Wind), 1);
	TestEqual(TEXT("Wind beats Tide"), StanceEdge(EStance::Wind, EStance::Tide), 1);
	TestEqual(TEXT("Tide beats Stone"), StanceEdge(EStance::Tide, EStance::Stone), 1);
	TestEqual(TEXT("Wind loses to Stone"), StanceEdge(EStance::Wind, EStance::Stone), -1);
	for (int32 I = 0; I < 3; ++I)
	{
		const EStance S = static_cast<EStance>(I);
		TestEqual(TEXT("StanceBeating beats it"), StanceEdge(StanceBeating(S), S), 1);
	}
	return true;
}

FB_TEST(FMovementTest, "Rules.Movement")
bool FMovementTest::RunTest(const FString&)
{
	FBattle B = Duel();
	B.Units[1].Pos = FIntPoint(8, 1);
	B.Grid.Tiles[B.Grid.Index({ 1, 1 })] = ETerrain::Forest;
	B.Grid.Tiles[B.Grid.Index({ 0, 0 })] = ETerrain::DeepWater;
	FReach R = B.ReachOf(0);
	TestEqual(TEXT("Forest costs 2 on foot"), R.Cost[B.Grid.Index({ 1, 1 })], 2);
	TestEqual(TEXT("Deep water is impassable"), R.Cost[B.Grid.Index({ 0, 0 })], static_cast<int32>(INDEX_NONE));
	B.Units[0].bMounted = true;
	TestEqual(TEXT("Forest costs 3 mounted"), B.ReachOf(0).Cost[B.Grid.Index({ 1, 1 })], 3);

	// Friends can be passed but not stopped on; foes block.
	FBattle C = Duel(9, 1);
	C.Units[0].Pos = FIntPoint(0, 0);
	C.Units[1].Pos = FIntPoint(4, 0);
	AddAlly(C, FIntPoint(1, 0));
	R = C.ReachOf(0);
	TestFalse(TEXT("Cannot stop on a friend"), C.CanStop(0, R, { 1, 0 }));
	TestTrue(TEXT("Can pass a friend"), C.CanStop(0, R, { 2, 0 }));
	TestFalse(TEXT("Cannot pass a foe"), C.CanStop(0, R, { 5, 0 }));

	TArray<FBattleEvent> Out;
	TestTrue(TEXT("Move is accepted"), C.MoveUnit(0, { 3, 0 }, Out));
	TestFalse(TEXT("Only one move a turn"), C.MoveUnit(0, { 2, 0 }, Out));
	return true;
}

FB_TEST(FCombatTest, "Rules.Combat")
bool FCombatTest::RunTest(const FString&)
{
	FBattle B = Duel();
	FForecast F = B.Forecast(0, B.Units[0].Pos, 1, EStance::Stone);
	TestEqual(TEXT("6 + 6 - 4"), F.Attacker.Damage, 8);
	TestEqual(TEXT("Equal speed strikes once"), F.Attacker.Strikes, 1);
	F = B.Forecast(0, B.Units[0].Pos, 1, EStance::Tide);
	TestEqual(TEXT("Advantage adds damage"), F.Attacker.Damage, 10);
	TestEqual(TEXT("and weakens the counter"), F.Defender.Damage, 6);
	TestEqual(TEXT("and spoils its aim"), F.Defender.Hit, 90);

	B.Grid.Tiles[B.Grid.Index(B.Units[1].Pos)] = ETerrain::Forest;
	F = B.Forecast(0, B.Units[0].Pos, 1, EStance::Stone);
	TestEqual(TEXT("Forest avoid"), F.Attacker.Hit, 80);
	TestEqual(TEXT("Forest guard"), F.Attacker.Damage, 7);

	// Attack, counter, follow-up.
	FBattle C = Duel();
	C.Units[0].Stats.Speed = 9;
	C.Units[1].Weapon.Hit = 200;
	C.Units[1].HP = C.Units[1].Stats.MaxHP = 40;
	TArray<FBattleEvent> Out;
	TestTrue(TEXT("Attack is accepted"), C.Attack(0, 1, EStance::Stone, Out));
	TestEqual(TEXT("Two hits land"), C.Units[1].HP, 24);
	TestEqual(TEXT("One counter lands"), C.Units[0].HP, 12);
	TestFalse(TEXT("A unit acts once"), C.Attack(0, 1, EStance::Stone, Out));
	return true;
}

FB_TEST(FDesignExampleTest, "Rules.DesignExample")
bool FDesignExampleTest::RunTest(const FString&)
{
	// The worked example from the design: Kanae with the stance edge fells a Levy in one doubled attack.
	FChapter Ch;
	FString Error;
	if (!TestTrue(TEXT("Chapter loads"), LoadChapterFile(TEXT("Chapter01"), 1, Ch, Error)))
	{
		AddError(Error);
		return false;
	}
	FBattle& B = Ch.Battle;
	const int32 Kanae = B.Units.IndexOfByPredicate([](const FUnit& U) { return U.Key == FName(TEXT("sayo")); });
	const int32 Levy = B.Units.IndexOfByPredicate([](const FUnit& U) { return U.Key == FName(TEXT("levy")) && U.Stance == EStance::Stone; });
	B.Units[Levy].Pos = FIntPoint(5, 5);
	const FForecast F = B.Forecast(Kanae, FIntPoint(4, 5), Levy, EStance::Tide);
	TestEqual(TEXT("Hit"), F.Attacker.Hit, 100);
	TestEqual(TEXT("Damage"), F.Attacker.Damage, 10);
	TestEqual(TEXT("Strikes"), F.Attacker.Strikes, 2);
	TestEqual(TEXT("Exactly enough"), F.Attacker.Damage * F.Attacker.Strikes, B.Units[Levy].HP);
	return true;
}

FB_TEST(FRetreatTest, "Rules.Retreat")
bool FRetreatTest::RunTest(const FString&)
{
	FBattle B = Duel();
	AddAlly(B, FIntPoint(0, 2));
	B.Units[0].HP = 1;
	B.Bonds.Add({ 0, 2, 25, 0 });
	TArray<FBattleEvent> Out;
	B.EndPlayerPhase(Out);
	FinishEnemyPhase(B, Out);

	TestTrue(TEXT("The hero left the field"), B.Units[0].bRetreated);
	TestTrue(TEXT("The hero is still on the roster"), B.Units.Num() == 3);
	TestEqual(TEXT("Losing one hero is not defeat"), B.Outcome, EOutcome::Ongoing);
	TestTrue(TEXT("Nobody stands on the tile"), B.UnitAt(FIntPoint(0, 1)) == nullptr);
	TestFalse(TEXT("A retreated unit cannot act"), B.CanAct(0));
	TestEqual(TEXT("The carrier is slowed"), B.MoveOf(B.Units[2]), 3);
	// The enemy may have stepped to another tile and changed stance to attack; put it back.
	B.Units[1].Pos = FIntPoint(1, 1);
	B.Units[1].Stance = EStance::Stone;
	TestEqual(TEXT("A close friend is resolved"), B.Forecast(2, FIntPoint(1, 2), 1, EStance::Stone).Attacker.Damage, 10);

	B.Units[2].Pos = FIntPoint(8, 2);
	B.EndPlayerPhase(Out);
	TestEqual(TEXT("Carrying lasts one turn"), B.MoveOf(B.Units[2]), 5);
	TestEqual(TEXT("Resolve lasts one turn"), B.Units[2].ResolvePhases, 0);

	FBattle C = Duel();
	C.Units[0].HP = 1;
	C.EndPlayerPhase(Out);
	FinishEnemyPhase(C, Out);
	TestEqual(TEXT("Losing everyone is defeat"), C.Outcome, EOutcome::Defeat);
	return true;
}

FB_TEST(FGrowthTest, "Rules.Growth")
bool FGrowthTest::RunTest(const FString&)
{
	FBattle B = Duel();
	FUnit& U = B.Units[0];
	U.XP = 90;
	U.Growth.MaxHP = 80;
	U.Growth.Power = 45;
	for (int32 I = 0; I < FStats::Num; ++I)
	{
		U.GrowthAcc[I] = 50;
	}
	B.Units[1].HP = 1;
	TArray<FBattleEvent> Out;
	B.Attack(0, 1, EStance::Stone, Out);
	TestEqual(TEXT("Forcing the captain out wins"), B.Outcome, EOutcome::Victory);
	TestEqual(TEXT("Level up"), U.Level, 2);
	TestEqual(TEXT("50 + 80 is one point"), U.Stats.MaxHP, 21);
	TestEqual(TEXT("50 + 45 is not"), U.Stats.Power, 6);
	TestEqual(TEXT("90 + 10 + 50 captain + 20 survival"), U.XP, 70);
	return true;
}

FB_TEST(FTollTest, "Rules.Toll")
bool FTollTest::RunTest(const FString&)
{
	const auto Far = []()
	{
		FBattle B = Duel();
		B.Units[1].Pos = FIntPoint(8, 1);
		B.Units[1].Mode = EMode::Hold;
		return B;
	};
	const FIntPoint Ford(4, 1);

	FBattle B = Far();
	B.Grid.Tiles[B.Grid.Index(Ford)] = ETerrain::Shallows;
	B.Tolls.Add({ 2, EToll::RisingTide, { Ford } });
	TestTrue(TEXT("The Toll is announced"), B.NextToll() && B.NextToll()->Round == 2);
	PassRound(B);
	TestEqual(TEXT("The ford floods"), B.Grid.At(Ford), ETerrain::DeepWater);
	PassRound(B);
	PassRound(B);
	TestEqual(TEXT("for three rounds"), B.Grid.At(Ford), ETerrain::DeepWater);
	PassRound(B);
	TestEqual(TEXT("and then reopens"), B.Grid.At(Ford), ETerrain::Shallows);

	B = Far();
	B.Tolls.Add({ 2, EToll::Turning, {} });
	PassRound(B);
	TestEqual(TEXT("Stone turns to Tide"), B.Units[0].Stance, EStance::Tide);

	B = Far();
	B.Tolls.Add({ 2, EToll::RestlessRising, { FIntPoint(4, 0) } });
	PassRound(B);
	TestEqual(TEXT("One rises"), B.Units.Num(), 3);
	TestTrue(TEXT("It is hostile to both sides"), B.Units[2].IsHostileTo(B.Units[0]) && B.Units[2].IsHostileTo(B.Units[1]));

	B = Far();
	B.Tolls.Add({ 2, EToll::DeepRing, {} });
	PassRound(B);
	TestEqual(TEXT("Deep Ring slows"), B.MoveOf(B.Units[0]), 3);
	TestEqual(TEXT("and steadies those who hold still"), B.Forecast(0, FIntPoint(7, 1), 1, EStance::Stone).Attacker.Damage, 5);
	PassRound(B);
	TestEqual(TEXT("for one round"), B.MoveOf(B.Units[0]), 5);

	B = Far();
	B.Units[0].Weapon.MaxRange = 2;
	B.Tolls.Add({ 2, EToll::GraveFog, {} });
	PassRound(B);
	TestEqual(TEXT("Fog spoils ranged attacks"), B.Forecast(0, FIntPoint(6, 1), 1, EStance::Stone).Attacker.Hit, 75);
	TestEqual(TEXT("but not close ones"), B.Forecast(0, FIntPoint(7, 1), 1, EStance::Stone).Attacker.Hit, 100);
	return true;
}

FB_TEST(FNewGroundTest, "Rules.ReedsAndTowers")
bool FNewGroundTest::RunTest(const FString&)
{
	FBattle B = Duel();
	B.Units[1].Pos = B.Units[1].Post = FIntPoint(8, 1);
	B.Units[0].Weapon.MaxRange = 2;
	const auto Could = [&B](int32 X) { return B.Forecast(0, FIntPoint(X, 1), 1, EStance::Stone).Attacker.bCanStrike; };
	TestTrue(TEXT("On open ground a bow reaches two tiles and not three"), Could(6) && !Could(5));
	B.Grid.Tiles[B.Grid.Index({ 5, 1 })] = ETerrain::Tower;
	TestTrue(TEXT("From a tower it reaches three"), Could(5));
	B.Units[0].Weapon.MaxRange = 1;
	B.Grid.Tiles[B.Grid.Index({ 6, 1 })] = ETerrain::Tower;
	TestFalse(TEXT("but a sword does not grow"), Could(6));

	B.Units[0].Weapon.MaxRange = 2;
	B.Grid.Tiles[B.Grid.Index({ 8, 1 })] = ETerrain::Reeds;
	TestFalse(TEXT("Reeds hide from afar, even from a tower"), Could(6) || Could(5));
	TestTrue(TEXT("but not from the next tile"), Could(7));
	TArray<FBattleEvent> Out;
	B.Units[0].Pos = FIntPoint(6, 1);
	TestFalse(TEXT("and no blow is struck there"), B.Attack(0, 1, EStance::Stone, Out));

	B = Duel();
	B.Units[0].bMounted = true;
	B.Grid.Tiles[B.Grid.Index({ 1, 1 })] = ETerrain::Tower;
	TestEqual(TEXT("Horses do not climb"), B.ReachOf(0).Cost[B.Grid.Index({ 1, 1 })], static_cast<int32>(INDEX_NONE));
	return true;
}

FB_TEST(FTraitTest, "Rules.HardFoes")
bool FTraitTest::RunTest(const FString&)
{
	FBattle B = Duel();
	B.Units[1].Pos = B.Units[1].Post = FIntPoint(8, 1);
	B.Units[0].Weapon.MaxRange = 2;
	const auto Blow = [&B](int32 X) { return B.Forecast(0, FIntPoint(X, 1), 1, EStance::Stone); };
	const int32 Plain = Blow(6).Attacker.Damage;
	B.Units[1].Trait = ETrait::Shield;
	TestEqual(TEXT("A tower shield halves what comes from afar"), Blow(6).Attacker.Damage, (Plain + 1) / 2);
	TestEqual(TEXT("and nothing else"), Blow(7).Attacker.Damage, Plain);

	B.Units[1].Trait = ETrait::Duel;
	TestTrue(TEXT("A duellist is first on the next tile only"), Blow(7).bDefenderFirst && !Blow(6).bDefenderFirst);
	B.Units[0].Pos = FIntPoint(7, 1);
	B.Units[0].HP = 1;
	B.Units[1].Weapon.Hit = 300;
	TArray<FBattleEvent> Out;
	B.Attack(0, 1, EStance::Stone, Out);
	TestTrue(TEXT("so the careless never get to strike"), B.Units[0].bRetreated && B.Units[1].HP == B.Units[1].Stats.MaxHP);

	B = Duel();
	const int32 Before = B.Forecast(1, B.Units[1].Pos, 0, EStance::Stone).Attacker.Damage;
	FUnit Drummer = B.Units[1];
	Drummer.Id = 2;
	Drummer.Trait = ETrait::Drum;
	Drummer.Pos = B.Units[1].Pos + FIntPoint(2, 0);
	B.Units.Add(Drummer);
	TestEqual(TEXT("A drum gives its friends heart"), B.Forecast(1, B.Units[1].Pos, 0, EStance::Stone).Attacker.Damage, Before + FBattle::DrumDamage);
	TestEqual(TEXT("but not its own drummer"), B.Forecast(2, B.Units[1].Pos, 0, EStance::Stone).Attacker.Damage, Before);
	B.Units[2].bRetreated = true;
	TestEqual(TEXT("until it falls silent"), B.Forecast(1, B.Units[1].Pos, 0, EStance::Stone).Attacker.Damage, Before);
	return true;
}

FB_TEST(FAITest, "Rules.EnemyBehaviour")
bool FAITest::RunTest(const FString&)
{
	const auto EnemyTileAfterRound = [](EMode Mode, int32 X, int32 ChargeRound = 0)
	{
		FBattle B = Duel(16, 3);
		B.Units[1].Pos = B.Units[1].Post = FIntPoint(X, 1);
		B.Units[1].Mode = Mode;
		B.Units[1].GuardRadius = 2;
		B.Units[1].ChargeRound = ChargeRound;
		PassRound(B);
		return B.Units[1].Pos;
	};
	TestEqual(TEXT("Hold stays put"), EnemyTileAfterRound(EMode::Hold, 4), FIntPoint(4, 1));
	TestEqual(TEXT("Zone waits at a distance"), EnemyTileAfterRound(EMode::Zone, 12), FIntPoint(12, 1));
	TestNotEqual(TEXT("Zone wakes up close"), EnemyTileAfterRound(EMode::Zone, 6), FIntPoint(6, 1));
	TestEqual(TEXT("Charge closes in"), EnemyTileAfterRound(EMode::Charge, 12), FIntPoint(7, 1));
	TestEqual(TEXT("Guard ignores the far off"), EnemyTileAfterRound(EMode::Guard, 6), FIntPoint(6, 1));
	TestEqual(TEXT("A held unit charges on its round"), EnemyTileAfterRound(EMode::Hold, 12, 1), FIntPoint(7, 1));
	return true;
}

FB_TEST(FTemperTest, "Rules.Tempers")
bool FTemperTest::RunTest(const FString&)
{
	// One foe in the middle, one hero a step away with a friend beside them, and one alone a little further off.
	const auto Scene = [](ETemper Temper)
	{
		FBattle B = Duel(13, 3);
		B.Units[0].Pos = FIntPoint(4, 1);
		AddAlly(B, FIntPoint(4, 2));
		AddAlly(B, FIntPoint(10, 1));
		for (FUnit& U : B.Units)
		{
			U.Stats.MaxHP = U.HP = 60;
			U.Stance = EStance::Stone;
		}
		B.Units[1].Pos = B.Units[1].Post = FIntPoint(6, 1);
		B.Units[1].Temper = Temper;
		B.Units[1].Stance = EStance::Wind;
		return B;
	};
	const auto Struck = [](FBattle& B)
	{
		TArray<FBattleEvent> Out;
		B.EndPlayerPhase(Out);
		FinishEnemyPhase(B, Out);
		const FBattleEvent* Blow = Out.FindByPredicate([](const FBattleEvent& E) { return (E.Type == EEvent::Strike || E.Type == EEvent::Miss) && E.Unit == 1; });
		return Blow ? Blow->Target : INDEX_NONE;
	};

	FBattle B = Scene(ETemper::Steadfast);
	TestNotEqual(TEXT("Steadfast: the nearest"), Struck(B), 3);
	TestEqual(TEXT("in its own stance, though Stone beats it"), B.Units[1].Stance, EStance::Wind);
	B = Scene(ETemper::Bold);
	TestEqual(TEXT("Bold: whoever is alone"), Struck(B), 3);
	TestEqual(TEXT("in its own stance"), B.Units[1].Stance, EStance::Wind);
	B = Scene(ETemper::Cunning);
	B.Units[3].bLeader = true;
	TestEqual(TEXT("Cunning: Kanae"), Struck(B), 3);
	TestEqual(TEXT("in the stance that beats hers"), B.Units[1].Stance, EStance::Tide);
	B = Scene(ETemper::Drilled);
	B.Units[2].HP = 25;
	TestEqual(TEXT("Drilled: whoever is hurt"), Struck(B), 2);
	B = Scene(ETemper::Wary);
	B.Units[1].Weapon.MaxRange = 2;
	B.Units[3].Weapon.MaxRange = 2;
	TestNotEqual(TEXT("Wary: not the one who can strike back"), Struck(B), 3);

	// A wound ends standing about, except for those who keep their post whatever happens.
	for (const EMode Mode : { EMode::Hold, EMode::Guard })
	{
		for (const ETemper Temper : { ETemper::Steadfast, ETemper::Bold })
		{
			FBattle C = Duel(16, 3);
			C.Units[1].Pos = C.Units[1].Post = FIntPoint(12, 1);
			C.Units[1].Mode = Mode;
			C.Units[1].Temper = Temper;
			C.Units[1].HP -= 1;
			PassRound(C);
			TestEqual(TEXT("The hurt come forward"), C.Units[1].Pos != FIntPoint(12, 1), Mode == EMode::Hold || Temper != ETemper::Steadfast);
		}
	}
	return true;
}

FB_TEST(FDangerTest, "Rules.DangerZone")
bool FDangerTest::RunTest(const FString&)
{
	FBattle B = Duel(16, 3);
	B.Units[1].Pos = B.Units[1].Post = FIntPoint(12, 1);
	const auto In = [&B](int32 X) { return static_cast<bool>(B.DangerZone()[B.Grid.Index(FIntPoint(X, 1))]); };
	TestTrue(TEXT("Five steps and a strike"), In(6));
	TestFalse(TEXT("but no further"), In(5));
	B.Units[1].Mode = EMode::Hold;
	TestTrue(TEXT("One who holds strikes from where they stand"), In(11));
	TestFalse(TEXT("and nowhere else"), In(10));
	B.Units[1].ChargeRound = 2;
	TestFalse(TEXT("until their round comes"), In(6));
	B.Round = 2;
	TestTrue(TEXT("when they may charge"), In(6));
	B.Units[1].ChargeRound = 0;
	TestFalse(TEXT("One who only holds stays longer"), In(6));
	B.Round = FBattle::PatienceRound;
	TestTrue(TEXT("but nobody waits for ever"), In(6));
	for (const EMode Mode : { EMode::Hold, EMode::Guard, EMode::Zone })
	{
		FBattle C = Duel(16, 3);
		C.Units[1].Pos = C.Units[1].Post = FIntPoint(12, 1);
		C.Units[1].Mode = Mode;
		C.Round = FBattle::PatienceRound - 1;
		PassRound(C);
		TestEqual(TEXT("One round early, they still wait"), C.Units[1].Pos, FIntPoint(12, 1));
		PassRound(C);
		TestNotEqual(TEXT("then they come"), C.Units[1].Pos, FIntPoint(12, 1));
	}
	B.Units[1].bRetreated = true;
	TestFalse(TEXT("The gone are no danger, and heroes never are"), B.DangerZone().Contains(true));
	return true;
}

FB_TEST(FScrollTest, "Rules.Scrolls")
bool FScrollTest::RunTest(const FString&)
{
	const auto Scene = []()
	{
		FBattle B = Duel();
		for (FUnit& U : B.Units)
		{
			U.Stats.MaxHP = U.HP = 60;
			U.Stance = EStance::Stone;
		}
		return B;
	};
	const auto Cast = [](const FBattle& B, EStance S) { return B.Forecast(0, B.Units[0].Pos, 1, S); };
	FBattle B = Scene();
	const FForecast Plain = Cast(B, EStance::Stone);

	B.Units[0].Scroll = EScroll::Earth;
	TestEqual(TEXT("Earth: 3 less while standing still"), Cast(B, EStance::Stone).Defender.Damage, Plain.Defender.Damage - 3);
	B.Units[0].bMoved = true;
	TestEqual(TEXT("and nothing after a step"), Cast(B, EStance::Stone).Defender.Damage, Plain.Defender.Damage);

	B = Scene();
	TestEqual(TEXT("Wind loses to Stone"), Cast(B, EStance::Wind).Edge, -1);
	B.Units[0].Scroll = EScroll::Water;
	TestEqual(TEXT("but not with Water"), Cast(B, EStance::Wind).Edge, 0);
	TestEqual(TEXT("which takes no edge of its own away"), Cast(B, EStance::Tide).Edge, 1);

	B = Scene();
	B.Units[0].Scroll = EScroll::Fire;
	TestEqual(TEXT("Fire: 3 more against someone unhurt"), Cast(B, EStance::Stone).Attacker.Damage, Plain.Attacker.Damage + 3);
	B.Units[1].HP -= 1;
	TestEqual(TEXT("and no more once they are hurt"), Cast(B, EStance::Stone).Attacker.Damage, Plain.Attacker.Damage);

	B = Scene();
	B.Units[1].Stats.Speed = 30;
	TestEqual(TEXT("The quick strike twice"), Cast(B, EStance::Stone).Defender.Strikes, 2);
	B.Units[0].Scroll = EScroll::Wind;
	TestEqual(TEXT("but not at Wind"), Cast(B, EStance::Stone).Defender.Strikes, 1);

	B = Duel(16, 3);
	B.Units[1].Mode = EMode::Charge;
	B.Units[1].Pos = FIntPoint(3, 1);
	TestEqual(TEXT("A foe in reach is after the hero"), B.Intent(1), 0);
	B.Units[1].Pos = FIntPoint(15, 1);
	TestEqual(TEXT("one far off is after nobody"), B.Intent(1), static_cast<int32>(INDEX_NONE));

	for (const EScroll Kind : { EScroll::None, EScroll::Void })
	{
		B = Scene();
		AddAlly(B, FIntPoint(0, 2));
		B.Units[2].Team = ETeam::Enemy;
		B.Units[2].bAlly = false;
		B.Units[2].Mode = EMode::Hold;
		B.Units[1].bLeader = false;
		B.Units[2].bLeader = true; // so that the battle goes on
		B.Units[0].Scroll = Kind;
		B.Units[0].Weapon.Hit = 200;
		B.Units[1].HP = 1;
		TArray<FBattleEvent> Out;
		TestTrue(TEXT("One blow"), B.Attack(0, 1, EStance::Tide, Out) && B.Units[1].bRetreated);
		TestEqual(TEXT("Void acts again"), B.CanAct(0), Kind == EScroll::Void);
	}
	B.Units[0].bActed = true;
	TestTrue(TEXT("and only once"), B.Units[0].bScrollUsed);
	return true;
}

FB_TEST(FCaptainArtTest, "Rules.CaptainsAnnounceTheirArts")
bool FCaptainArtTest::RunTest(const FString&)
{
	const auto Scene = [](EArt Kind, int32 Amount, int32 Range, int32 At)
	{
		FBattle B = Duel(16, 3);
		B.Units[0].Stats.MaxHP = B.Units[0].HP = 90;
		FUnit& Captain = B.Units[1];
		Captain.Stats.MaxHP = Captain.HP = 90;
		Captain.Pos = Captain.Post = FIntPoint(At, 1);
		Captain.bLeader = true;
		Captain.Mode = EMode::Hold;
		Captain.Art.Name = TEXT("Test");
		Captain.Art.Kind = Kind;
		Captain.Art.Amount = Amount;
		Captain.Art.Range = Range;
		return B;
	};
	const auto EnemyPhase = [](FBattle& B)
	{
		TArray<FBattleEvent> Out;
		B.EndPlayerPhase(Out);
		while (B.StepEnemyPhase(Out)) {}
		return Out;
	};
	const auto Has = [](const TArray<FBattleEvent>& Out, EEvent Type) { return Out.ContainsByPredicate([Type](const FBattleEvent& E) { return E.Type == Type; }); };

	FBattle B = Scene(EArt::Brace, 4, 2, 13);
	TestFalse(TEXT("Far from everyone, a captain keeps quiet"), Has(EnemyPhase(B), EEvent::ArtReady));
	B = Scene(EArt::Brace, 4, 2, 5);
	TArray<FBattleEvent> Out = EnemyPhase(B);
	TestTrue(TEXT("With a hero near, it is announced"), Has(Out, EEvent::ArtReady) && !Has(Out, EEvent::Art) && B.Units[1].bArtReady);
	TestEqual(TEXT("and does nothing yet"), B.Units[1].Braced, 0);
	Out = EnemyPhase(B);
	TestTrue(TEXT("A round later it comes"), Has(Out, EEvent::Art) && B.Units[1].bArtUsed && !B.Units[1].bArtReady && B.Units[1].Braced == 4);
	Out = EnemyPhase(B);
	TestFalse(TEXT("once"), Has(Out, EEvent::Art) || Has(Out, EEvent::ArtReady));

	B = Scene(EArt::Brace, 4, 2, 5);
	EnemyPhase(B);
	B.Units[1].bRetreated = true;
	TestFalse(TEXT("Forced out in time, it never comes"), Has(EnemyPhase(B), EEvent::Art));

	B = Scene(EArt::Pin, 0, 3, 3);
	EnemyPhase(B);
	EnemyPhase(B);
	TestTrue(TEXT("A hero can be pinned"), B.Units[0].bPinned && B.MoveOf(B.Units[0]) == 0);
	TArray<FBattleEvent> Ended;
	B.EndPlayerPhase(Ended);
	TestFalse(TEXT("for their own next turn"), B.Units[0].bPinned);

	B = Scene(EArt::Brace, 4, 2, 5);
	B.Units[1].bLeader = false;
	TestFalse(TEXT("Only captains have arts"), Has(EnemyPhase(B), EEvent::ArtReady));
	return true;
}

FB_TEST(FShrineRestTest, "Rules.ShrinesTireOfFoes")
bool FShrineRestTest::RunTest(const FString&)
{
	// Out of each other's reach, both hurt and both on a shrine. Returns what a round there gives them.
	const auto Rest = [](int32 Round)
	{
		FBattle B = Duel(16, 3);
		B.Units[1].Pos = B.Units[1].Post = FIntPoint(12, 1);
		for (FUnit& U : B.Units)
		{
			B.Grid.Tiles[B.Grid.Index(U.Pos)] = ETerrain::Shrine;
			U.Move = 0;
			U.HP = 5;
		}
		B.Round = Round;
		PassRound(B);
		return FIntPoint(B.Units[0].HP - 5, B.Units[1].HP - 5);
	};
	const int32 Heal = TerrainInfo(ETerrain::Shrine).Heal;
	TestTrue(TEXT("Shrines heal"), Heal > 0);
	TestEqual(TEXT("both sides, at first"), Rest(1), FIntPoint(Heal, Heal));
	TestEqual(TEXT("but only heroes once the foes lose patience"), Rest(FBattle::PatienceRound), FIntPoint(Heal, 0));
	return true;
}

FB_TEST(FBondRankTest, "Rules.BondRanksAreAnnounced")
bool FBondRankTest::RunTest(const FString&)
{
	FBattle B = Duel();
	AddAlly(B, FIntPoint(0, 2));
	B.Bonds.Add({ 0, 2, 9, 0 });
	TArray<FBattleEvent> Out;
	B.Attack(0, 1, EStance::Stone, Out);
	const FBattleEvent* Up = Out.FindByPredicate([](const FBattleEvent& E) { return E.Type == EEvent::BondRank; });
	TestTrue(TEXT("9 + 2 is rank 1, and says so"), Up && Up->Amount == 1 && Up->Unit == 0 && Up->Target == 2);
	B.Units[0].bActed = false;
	Out.Reset();
	B.Attack(0, 1, EStance::Stone, Out);
	TestFalse(TEXT("Points within a rank are not news"), Out.ContainsByPredicate([](const FBattleEvent& E) { return E.Type == EEvent::BondRank; }));
	return true;
}

FB_TEST(FArtsTest, "Rules.Arts")
bool FArtsTest::RunTest(const FString&)
{
	TArray<FBattleEvent> Out;
	const auto With = [](EArt Kind, int32 Amount, int32 Range)
	{
		FBattle B = Duel();
		B.Units[0].Art.Name = TEXT("Test");
		B.Units[0].Art.Kind = Kind;
		B.Units[0].Art.Amount = Amount;
		B.Units[0].Art.Range = Range;
		return B;
	};
	const auto Damage = [](const FBattle& B) { return B.Forecast(0, B.Units[0].Pos, 1, EStance::Stone).Attacker.Damage; };

	FBattle B = With(EArt::None, 0, 0);
	TestFalse(TEXT("No art, nothing to use"), B.CanUseArt(0) || B.UseArt(0, INDEX_NONE, Out));

	B = With(EArt::Rally, 0, 2);
	AddAlly(B, FIntPoint(0, 2));
	AddAlly(B, FIntPoint(6, 1));
	const int32 Plain = Damage(B);
	TestTrue(TEXT("Rally"), B.UseArt(0, INDEX_NONE, Out));
	TestEqual(TEXT("adds the damage of resolve"), Damage(B), Plain + 2);
	TestTrue(TEXT("to those nearby"), B.Units[2].ResolvePhases > 0 && B.Units[3].ResolvePhases == 0);
	TestTrue(TEXT("It is not an action"), B.CanAct(0) && !B.Units[0].bMoved);
	TestFalse(TEXT("but works once"), B.UseArt(0, INDEX_NONE, Out));
	B.Units[1].Mode = EMode::Hold;
	PassRound(B);
	TestEqual(TEXT("and only that turn"), B.Units[2].ResolvePhases, 0);
	TestFalse(TEXT("A new round does not bring it back"), B.CanUseArt(0));

	B = With(EArt::Brace, 3, 1);
	const int32 Taken = B.Forecast(1, B.Units[1].Pos, 0, EStance::Stone).Attacker.Damage;
	B.UseArt(0, INDEX_NONE, Out);
	B.EndPlayerPhase(Out);
	TestEqual(TEXT("Brace holds through the enemy phase"), B.Forecast(1, B.Units[1].Pos, 0, EStance::Stone).Attacker.Damage, Taken - 3);
	FinishEnemyPhase(B, Out);
	TestEqual(TEXT("and ends with it"), B.Units[0].Braced, 0);

	B = With(EArt::Keen, 3, 0);
	B.Units[0].Weapon.Hit = 20;
	B.UseArt(0, INDEX_NONE, Out);
	const FStrikeLine Sure = B.Forecast(0, B.Units[0].Pos, 1, EStance::Stone).Attacker;
	TestTrue(TEXT("Keen cannot miss, and hits harder"), Sure.Hit == 100 && Sure.Damage == Plain + 3);
	const int32 HP = B.Units[1].HP;
	Out.Reset();
	B.Attack(0, 1, EStance::Stone, Out);
	const FBattleEvent* Blow = Out.FindByPredicate([](const FBattleEvent& E) { return E.Type == EEvent::Strike && E.Unit == 0; });
	TestTrue(TEXT("just as the forecast said"), Blow && (Blow->Amount == FMath::Min(HP, Plain + 3) || Blow->bCrit));
	TestEqual(TEXT("for one attack"), B.Units[0].Keen, 0);

	B = With(EArt::Swift, 0, 0);
	TestFalse(TEXT("Swift is for after a move"), B.CanUseArt(0));
	B.MoveUnit(0, FIntPoint(0, 2), Out);
	TestFalse(TEXT("One move a turn"), B.MoveUnit(0, FIntPoint(0, 1), Out));
	TestTrue(TEXT("and then another"), B.UseArt(0, INDEX_NONE, Out) && B.MoveUnit(0, FIntPoint(0, 0), Out));

	B = With(EArt::Mend, 5, 2);
	AddAlly(B, FIntPoint(0, 2)).HP = 12;
	TestTrue(TEXT("Mend"), B.UseArt(0, INDEX_NONE, Out));
	TestEqual(TEXT("heals"), B.Units[2].HP, 17);
	B = With(EArt::Mend, 5, 2);
	TestFalse(TEXT("Nobody hurt, nothing wasted"), B.CanUseArt(0));

	B = With(EArt::Pin, 0, 3);
	B.Units[1].Pos = B.Units[1].Post = FIntPoint(3, 1);
	TestFalse(TEXT("Pin needs a target"), B.UseArt(0, INDEX_NONE, Out));
	TestTrue(TEXT("in range"), B.UseArt(0, 1, Out));
	TestEqual(TEXT("The pinned do not move"), B.MoveOf(B.Units[1]), 0);
	PassRound(B);
	TestEqual(TEXT("and stay where they are"), B.Units[1].Pos, FIntPoint(3, 1));
	TestFalse(TEXT("for one phase"), B.Units[1].bPinned);

	B = With(EArt::Shove, 2, 1);
	TestTrue(TEXT("Shove"), B.UseArt(0, 1, Out));
	TestEqual(TEXT("two tiles back"), B.Units[1].Pos, FIntPoint(3, 1));
	B = With(EArt::Shove, 2, 1);
	B.Grid.Tiles[B.Grid.Index(FIntPoint(3, 1))] = ETerrain::Wall;
	B.UseArt(0, 1, Out);
	TestEqual(TEXT("or up to what is in the way"), B.Units[1].Pos, FIntPoint(2, 1));
	B = With(EArt::Shove, 2, 1);
	B.Grid.Tiles[B.Grid.Index(FIntPoint(2, 1))] = ETerrain::Wall;
	TestFalse(TEXT("With no room there is no shove"), B.CanUseArt(0));
	B = With(EArt::Shove, 1, 1);
	B.Grid.Tiles[B.Grid.Index(FIntPoint(2, 1))] = B.Grid.Tiles[B.Grid.Index(FIntPoint(3, 1))] = ETerrain::Ice;
	B.UseArt(0, 1, Out);
	TestEqual(TEXT("On ice they slide until they are off it"), B.Units[1].Pos, FIntPoint(4, 1));

	// A blow does the same to whoever stands on ice, and deep water is cold.
	B = With(EArt::Shove, 1, 1);
	B.Units[0].Weapon.Hit = 300;
	B.Units[1].Weapon.MinRange = B.Units[1].Weapon.MaxRange = 0;
	B.Units[1].HP = B.Units[1].Stats.MaxHP = 60;
	const FIntPoint Stood = B.Units[1].Pos;
	TestFalse(TEXT("On firm ground nobody slides"), B.Forecast(0, B.Units[0].Pos, 1, EStance::Stone).bSlides);
	B.Grid.Tiles[B.Grid.Index(Stood)] = B.Grid.Tiles[B.Grid.Index(Stood + FIntPoint(1, 0))] = ETerrain::Ice;
	B.Grid.Tiles[B.Grid.Index(Stood + FIntPoint(2, 0))] = ETerrain::DeepWater;
	const FForecast Cold = B.Forecast(0, B.Units[0].Pos, 1, EStance::Stone);
	TestTrue(TEXT("The forecast warns of the water"), Cold.bSlides && Cold.bSplash);
	Out.Reset();
	B.Attack(0, 1, EStance::Stone, Out);
	TestEqual(TEXT("They slide to the edge"), B.Units[1].Pos, Stood + FIntPoint(1, 0));
	TestTrue(TEXT("and the water costs half of their health"), B.Units[1].HP <= 30 && Out.ContainsByPredicate([](const FBattleEvent& E) { return E.Type == EEvent::Splash && E.Amount == 30; }));

	B = With(EArt::Swap, 4, 3);
	TestFalse(TEXT("Nobody to change places with"), B.CanUseArt(0));
	const FIntPoint Mine = B.Units[0].Pos, Theirs(0, 2);
	AddAlly(B, Theirs);
	AddAlly(B, FIntPoint(6, 1));
	TestFalse(TEXT("A foe cannot be asked to"), B.UseArt(0, 1, Out));
	TestFalse(TEXT("nor a friend too far away"), B.UseArt(0, 3, Out));
	TestTrue(TEXT("Swap"), B.UseArt(0, 2, Out));
	TestTrue(TEXT("trades the places"), B.Units[0].Pos == Theirs && B.Units[2].Pos == Mine && B.UnitAt(Mine) == &B.Units[2]);
	TestTrue(TEXT("braces whoever stepped in, and only them"), B.Units[0].Braced == 4 && B.Units[2].Braced == 0);
	TestTrue(TEXT("and both may still act"), B.CanAct(0) && !B.Units[0].bMoved && B.CanAct(2) && !B.Units[2].bMoved);
	B = With(EArt::Swap, 4, 3);
	AddAlly(B, Theirs).Move = 0;
	TestFalse(TEXT("What is rooted stays"), B.CanUseArt(0));
	B = With(EArt::Swap, 4, 3);
	AddAlly(B, Theirs).bMounted = true;
	B.Grid.Tiles[B.Grid.Index(Mine)] = ETerrain::Wall;
	TestFalse(TEXT("Nobody is put where they cannot stand"), B.CanUseArt(0));

	B = With(EArt::Riddle, 0, 2);
	B.Units[1].Pos = B.Units[1].Post = FIntPoint(6, 1);
	TestFalse(TEXT("A riddle needs somebody to hear it"), B.CanUseArt(0));
	B.Units[1].Pos = B.Units[1].Post = FIntPoint(2, 1);
	AddAlly(B, FIntPoint(0, 2));
	TestTrue(TEXT("Riddle"), B.UseArt(0, INDEX_NONE, Out));
	TestTrue(TEXT("stops foes, and no friends"), B.Units[1].bPinned && !B.Units[2].bPinned && !B.Units[0].bPinned);

	B = With(EArt::Offbeat, 0, 4);
	B.Units[1].Trait = ETrait::Shield;
	const int32 Struck = B.Forecast(1, B.Units[1].Pos, 0, EStance::Stone).Attacker.Damage;
	TestTrue(TEXT("Off the beat"), B.UseArt(0, 1, Out));
	TestTrue(TEXT("their trait is gone"), !B.Units[1].Has(ETrait::Shield) && !B.CanUseArt(0));
	TestEqual(TEXT("and so is some of their strength"), B.Forecast(1, B.Units[1].Pos, 0, EStance::Stone).Attacker.Damage, FMath::Max(1, Struck - FBattle::OffbeatDamage));
	PassRound(B);
	TestTrue(TEXT("until their next turn is over"), B.Units[1].Has(ETrait::Shield));

	B = With(EArt::Flood, 0, 3);
	B.Units[0].HP = B.Units[0].Stats.MaxHP = B.Units[1].HP = B.Units[1].Stats.MaxHP = 200;
	const FIntPoint Dry = B.Units[1].Pos;
	TestTrue(TEXT("Let the water in"), B.UseArt(0, 1, Out));
	TestTrue(TEXT("Shallows under them, and beside them"), B.Grid.At(Dry) == ETerrain::Shallows && B.Grid.At(Dry + FIntPoint(1, 0)) == ETerrain::Shallows);
	TestFalse(TEXT("Nothing dry is left to flood"), B.CanUseArt(0));
	PassRound(B);
	PassRound(B);
	PassRound(B);
	TestEqual(TEXT("It runs off after three rounds"), B.Grid.At(Dry), ETerrain::Plain);

	B = With(EArt::Cure, 0, 3);
	TestFalse(TEXT("Nobody is ill"), B.CanUseArt(0));
	AddAlly(B, FIntPoint(0, 2)).HP = 1;
	B.Units[2].bPinned = true;
	TestFalse(TEXT("Cure is not for foes"), B.UseArt(0, 1, Out));
	TestTrue(TEXT("Cure"), B.UseArt(0, 2, Out));
	TestTrue(TEXT("makes a friend whole"), B.Units[2].HP == B.Units[2].Stats.MaxHP && !B.Units[2].bPinned);

	B = With(EArt::Parley, 0, 3);
	B.Units[1].bLeader = false;
	B.Units[1].HP = B.Units[1].Stats.MaxHP / 2 + 1;
	TestFalse(TEXT("A fresh foe does not listen"), B.CanUseArt(0));
	B.Units[1].HP = B.Units[1].Stats.MaxHP / 2;
	FBattle Led = B;
	Led.Units[1].bLeader = true;
	TestFalse(TEXT("nor a captain"), Led.CanUseArt(0));
	TestTrue(TEXT("Parley"), B.UseArt(0, 1, Out));
	TestTrue(TEXT("sends a tired foe home"), B.Units[1].bRetreated);

	B = With(EArt::Lure, 0, 4);
	TestFalse(TEXT("Whoever is beside already cannot be lured"), B.CanUseArt(0));
	B.Units[1].Pos = B.Units[1].Post = FIntPoint(4, 1);
	TestTrue(TEXT("Lure"), B.UseArt(0, 1, Out));
	TestTrue(TEXT("brings a foe to the near side"), B.Units[1].Pos == B.Units[0].Pos + FIntPoint(1, 0) && B.UnitAt(B.Units[1].Pos) == &B.Units[1]);
	B = With(EArt::Lure, 0, 4);
	B.Units[1].Pos = B.Units[1].Post = FIntPoint(4, 1);
	B.Units[1].Move = 0;
	TestFalse(TEXT("but nobody rooted"), B.CanUseArt(0));

	B = With(EArt::Hush, 2, 0);
	TestFalse(TEXT("No Toll, nothing to hush"), B.CanUseArt(0));
	B.Tolls.Add({ 2, EToll::GraveFog, {} });
	B.Tolls.Add({ 7, EToll::DeepRing, {} });
	TestTrue(TEXT("Hush"), B.UseArt(0, INDEX_NONE, Out));
	TestTrue(TEXT("holds the next Toll back, and only that one"), B.Tolls[0].Round == 4 && B.Tolls[1].Round == 7 && B.NextToll() == &B.Tolls[0]);
	Out.Reset();
	B.Units[1].Mode = EMode::Hold;
	PassRound(B);
	TestEqual(TEXT("so it stays quiet when it was due"), B.NextToll() ? B.NextToll()->Round : 0, 4);

	B = With(EArt::Encore, 0, 3);
	AddAlly(B, FIntPoint(0, 2));
	TestFalse(TEXT("Nobody has acted yet"), B.CanUseArt(0));
	B.Units[2].bMoved = B.Units[2].bActed = true;
	TestTrue(TEXT("Encore"), !B.CanAct(2) && B.UseArt(0, 2, Out));
	TestTrue(TEXT("gives the whole turn back"), B.CanAct(2) && !B.Units[2].bMoved);
	B.Units[2].bActed = true;
	TestFalse(TEXT("once"), B.CanUseArt(0));
	B = With(EArt::Encore, 0, 3);
	B.Units[1].bActed = true;
	TestFalse(TEXT("and not to a foe"), B.CanUseArt(0));

	B = With(EArt::Expose, 3, 3);
	B.Units[1].Pos = B.Units[1].Post = FIntPoint(3, 1); // too far to strike, which would change its stance
	B.Units[1].Mode = EMode::Hold;
	TestFalse(TEXT("Expose needs a foe"), B.UseArt(0, INDEX_NONE, Out));
	TestTrue(TEXT("within reach"), B.UseArt(0, 1, Out));
	const auto Beside = [](const FBattle& X) { return X.Forecast(0, FIntPoint(2, 1), 1, EStance::Stone).Attacker.Damage; };
	TestEqual(TEXT("who then takes more from each blow"), Beside(B), Plain + 3);
	PassRound(B);
	TestEqual(TEXT("until their next phase"), Beside(B), Plain);

	B = With(EArt::Rally, 0, 2);
	const FBattle Before = B;
	B.UseArt(0, INDEX_NONE, Out);
	B = Before;
	TestTrue(TEXT("A rewind gives the art back"), B.CanUseArt(0));
	return true;
}

FB_TEST(FDataTest, "Data.Chapter01")
bool FDataTest::RunTest(const FString&)
{
	FChapter Ch;
	FString Error;
	if (!LoadChapterFile(TEXT("Chapter01"), 1, Ch, Error))
	{
		AddError(Error);
		return false;
	}
	TestEqual(TEXT("Width"), Ch.Battle.Grid.Width, 16);
	TestEqual(TEXT("Height"), Ch.Battle.Grid.Height, 12);
	TestEqual(TEXT("Units"), Ch.Battle.Units.Num(), 14);
	TestEqual(TEXT("Tolls"), Ch.Battle.Tolls.Num(), 5);
	TestTrue(TEXT("Has an intro"), Ch.Intro.Num() > 0);

	FChapter Bad;
	TestFalse(TEXT("Bad data is refused"), LoadChapter(TEXT("{}"), TEXT("{\"map\":[\"..\"],\"heroes\":[{\"unit\":\"nobody\",\"at\":[0,0]}]}"), 1, Bad, Error));
	TestTrue(TEXT("with a reason"), Error.Contains(TEXT("nobody")));
	return true;
}

FB_TEST(FFullBattleTest, "Battle.PlaysToTheEnd")
bool FFullBattleTest::RunTest(const FString&)
{
	int32 Wins = 0;
	int32 Rounds = 0;
	int32 Retreats = 0;
	constexpr int32 Runs = 20;
	for (int32 Seed = 1; Seed <= Runs; ++Seed)
	{
		FString First;
		for (int32 Pass = 0; Pass < 2; ++Pass)
		{
			FChapter Ch;
			FString Error;
			if (!LoadChapterFile(TEXT("Chapter01"), Seed, Ch, Error))
			{
				AddError(Error);
				return false;
			}
			FBattle& B = Ch.Battle;
			while (B.Outcome == EOutcome::Ongoing && B.Round <= 60)
			{
				TArray<FBattleEvent> Played;
				while (B.StepAutoPlay(Played)) {}
				PassRound(B);
				for (const FUnit& U : B.Units)
				{
					if (U.HP < 0 || U.HP > U.Stats.MaxHP || (U.IsActive() && B.UnitAt(U.Pos) != &U))
					{
						AddError(FString::Printf(TEXT("Seed %d round %d: %s is in an impossible state"), Seed, B.Round, *U.Name));
						return false;
					}
				}
			}
			TestNotEqual(TEXT("The battle ends"), B.Outcome, EOutcome::Ongoing);
			if (Pass == 0)
			{
				First = Fingerprint(B);
				Wins += B.Outcome == EOutcome::Victory ? 1 : 0;
				Rounds += B.Round;
				for (const FUnit& U : B.Units)
				{
					Retreats += U.Team == ETeam::Player && U.bRetreated ? 1 : 0;
				}
			}
			else
			{
				TestEqual(TEXT("The same seed plays out the same way"), Fingerprint(B), First);
			}
		}
	}
	AddInfo(FString::Printf(TEXT("Balance: auto-battle won %d of %d, %.1f rounds and %.1f hero retreats on average"),
		Wins, Runs, static_cast<float>(Rounds) / Runs, static_cast<float>(Retreats) / Runs));
	return true;
}

#endif
