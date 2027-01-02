#include "Battle.h"

namespace FiveBells
{
	namespace
	{
		constexpr int32 StanceHit = 10;
		constexpr int32 StanceDamage = 2;
		constexpr int32 FollowUpSpeed = 4;
		constexpr int32 ResolveDamage = 2;
		constexpr int32 EarthGuard = 3;
		constexpr int32 FireDamage = 3; // on each of its strikes
		constexpr int32 RitualVsUnrested = 5;
		constexpr int32 FogHit = 25;
		constexpr int32 CarryRange = 3;
		constexpr int32 MaxBondPerBattle = 6;
	}

	const TCHAR* ScrollName(EScroll Scroll)
	{
		static const TCHAR* const Names[] = { TEXT(""), TEXT("Scroll of Earth"), TEXT("Scroll of Water"), TEXT("Scroll of Fire"), TEXT("Scroll of Wind"), TEXT("Scroll of the Void") };
		return Names[static_cast<int32>(Scroll)];
	}

	const TCHAR* ScrollText(EScroll Scroll)
	{
		static const TCHAR* const Texts[] = {
			TEXT(""),
			TEXT("Stand like a hill: 3 less damage from each blow while they have not moved this round."),
			TEXT("Take the shape of the cup: nobody ever has the edge over their stance."),
			TEXT("Be the first spark: 3 more damage with each blow when they attack someone unhurt."),
			TEXT("Know the other school: nobody strikes them twice, and the card of a foe says whom it is after."),
			TEXT("Act before the thought: once in a battle, forcing someone out lets them act again.") };
		return Texts[static_cast<int32>(Scroll)];
	}

	void FUnit::LevelUp()
	{
		++Level;
		const int32 OldMax = Stats.MaxHP;
		for (int32 I = 0; I < FStats::Num; ++I)
		{
			GrowthAcc[I] += Growth[I];
			Stats[I] += GrowthAcc[I] / 100;
			GrowthAcc[I] %= 100;
		}
		if (IsActive())
		{
			HP += Stats.MaxHP - OldMax;
		}
	}

	const FUnit* FBattle::UnitAt(FIntPoint P) const
	{
		return Units.FindByPredicate([P](const FUnit& U) { return U.IsActive() && U.Pos == P; });
	}

	int32 FBattle::MoveOf(const FUnit& U) const
	{
		if (U.bPinned)
		{
			return 0;
		}
		const int32 Penalty = (U.bCarrying ? 2 : 0) + (IsDeepRing() ? 2 : 0);
		return FMath::Max(FMath::Min(2, U.Move), U.Move - Penalty);
	}

	FReach FBattle::ReachOf(int32 Id) const
	{
		return Grid.Search(Units[Id], Units, MoveOf(Units[Id]));
	}

	bool FBattle::CanStop(int32 Id, const FReach& Reach, FIntPoint P) const
	{
		if (!Grid.Contains(P) || Reach.Cost[Grid.Index(P)] == INDEX_NONE)
		{
			return false;
		}
		const FUnit* There = UnitAt(P);
		return !There || There->Id == Id;
	}

	bool FBattle::CanAct(int32 Id) const
	{
		if (Outcome != EOutcome::Ongoing || !Units.IsValidIndex(Id))
		{
			return false;
		}
		const FUnit& U = Units[Id];
		return U.IsActive() && !U.bAlly && !U.bActed && (U.Team == ETeam::Player) == (Phase == ETeam::Player);
	}

	int32 FBattle::HealAmount(int32 Id) const
	{
		return Units[Id].Weapon.bHeals ? Units[Id].Stats.Power + 6 : 0;
	}

	int32 FBattle::BondRank(int32 A, int32 B) const
	{
		const FBond* Bond = Bonds.FindByPredicate([A, B](const FBond& X) { return (X.A == A && X.B == B) || (X.A == B && X.B == A); });
		return Bond ? Bond->Rank() : 0;
	}

	int32 FBattle::BestBondRank(const FUnit& U, FIntPoint At) const
	{
		int32 Best = 0;
		for (const FBond& Bond : Bonds)
		{
			const int32 Other = Bond.A == U.Id ? Bond.B : Bond.B == U.Id ? Bond.A : INDEX_NONE;
			if (Other != INDEX_NONE && Units[Other].IsActive() && Distance(Units[Other].Pos, At) == 1)
			{
				Best = FMath::Max(Best, Bond.Rank());
			}
		}
		return Best;
	}

	void FBattle::GainBond(int32 A, int32 B, int32 Points, TArray<FBattleEvent>& Out)
	{
		FBond* Bond = Bonds.FindByPredicate([A, B](const FBond& X) { return (X.A == A && X.B == B) || (X.A == B && X.B == A); });
		if (!Bond)
		{
			Bond = &Bonds.AddDefaulted_GetRef();
			Bond->A = A;
			Bond->B = B;
		}
		const int32 Gain = FMath::Min(Points, MaxBondPerBattle - Bond->GainedThisBattle);
		const int32 Before = Bond->Rank();
		Bond->Points += Gain;
		Bond->GainedThisBattle += Gain;
		if (Bond->Rank() > Before)
		{
			FBattleEvent& E = Out.AddDefaulted_GetRef();
			E.Type = EEvent::BondRank;
			E.Unit = A;
			E.Target = B;
			E.Amount = Bond->Rank();
		}
	}

	FStrikeLine FBattle::Line(const FUnit& From, FIntPoint FromPos, const FUnit& To, FIntPoint ToPos, int32 Edge) const
	{
		FStrikeLine L;
		const int32 Range = Distance(FromPos, ToPos);
		L.bCanStrike = Grid.Strikes(From.Weapon, FromPos, ToPos);
		if (!L.bCanStrike)
		{
			return L;
		}

		const FTerrainInfo& Ground = TerrainInfo(Grid.At(ToPos));
		const int32 MyBond = BestBondRank(From, FromPos);
		const int32 FoeBond = BestBondRank(To, ToPos);

		int32 Hit = From.Weapon.Hit + From.Stats.Skill * 2 - To.Stats.Speed * 2 - Ground.Avoid + Edge * StanceHit + (MyBond - FoeBond) * 3;
		if (IsFoggy() && Range >= 2)
		{
			Hit -= FogHit;
		}
		L.Hit = From.Keen > 0 ? 100 : FMath::Clamp(Hit, 10, 100);

		int32 Defence = (From.Weapon.bRitual ? To.Stats.Ward : To.Stats.Guard) + Ground.Guard + To.Braced;
		if (IsDeepRing() && !To.bMoved)
		{
			Defence += 3;
		}
		Defence += To.Scroll == EScroll::Earth && !To.bMoved ? EarthGuard : 0;
		int32 Damage = From.Stats.Power + From.Weapon.Might + Edge * StanceDamage + (MyBond >= 2 ? 1 : 0) - Defence;
		Damage += (From.ResolvePhases > 0 ? ResolveDamage : 0) + From.Keen;
		Damage += From.Weapon.bRitual && To.Team == ETeam::Unrested ? RitualVsUnrested : 0;
		Damage -= From.bOffbeat ? OffbeatDamage : 0;
		Damage += Units.ContainsByPredicate([&](const FUnit& X) { return X.Has(ETrait::Drum) && X.IsActive() && X.Id != From.Id && X.Team == From.Team && Distance(X.Pos, FromPos) <= DrumRange; }) ? DrumDamage : 0;
		Damage = To.Has(ETrait::Shield) && Range > 1 ? (Damage + 1) / 2 : Damage;
		L.Damage = FMath::Max(1, Damage);

		L.Crit = FMath::Clamp(From.Weapon.Crit + From.Stats.Skill - To.Stats.Skill, 0, 30);
		L.Strikes = From.Stats.Speed >= To.Stats.Speed + FollowUpSpeed && To.Scroll != EScroll::Wind ? 2 : 1;
		return L;
	}

	FForecast FBattle::Forecast(int32 Attacker, FIntPoint From, int32 Target, EStance Stance) const
	{
		FForecast F;
		FUnit A = Units[Attacker];
		const FUnit& D = Units[Target];
		// A unit that steps to a new tile has moved, which matters during the Deep Ring.
		A.bMoved = A.bMoved || From != A.Pos;
		F.Edge = StanceEdge(Stance, D.Stance);
		if ((F.Edge > 0 && D.Scroll == EScroll::Water) || (F.Edge < 0 && A.Scroll == EScroll::Water))
		{
			F.Edge = 0;
		}
		F.Attacker = Line(A, From, D, D.Pos, F.Edge);
		F.Defender = Line(D, D.Pos, A, From, -F.Edge);
		if (F.Attacker.bCanStrike && Distance(From, D.Pos) == 1 && Grid.At(D.Pos) == ETerrain::Ice)
		{
			F.bSlides = SlidePath(D, D.Pos, D.Pos - From, 0, F.bSplash).Num() > 0 || F.bSplash;
		}
		F.bDefenderFirst = D.Has(ETrait::Duel) && F.Defender.bCanStrike && Distance(From, D.Pos) == 1;
		F.Attacker.Damage += A.Scroll == EScroll::Fire && F.Attacker.bCanStrike && D.HP == D.Stats.MaxHP ? FireDamage : 0;
		return F;
	}

	const FTollEvent* FBattle::NextToll() const
	{
		const FTollEvent* Next = nullptr;
		for (const FTollEvent& Toll : Tolls)
		{
			if (Toll.Round > Round && (!Next || Toll.Round < Next->Round))
			{
				Next = &Toll;
			}
		}
		return Next;
	}

	bool FBattle::EarnedReward() const
	{
		int32 Retreats = 0;
		for (const FUnit& U : Units)
		{
			Retreats += U.IsHero() && U.bRetreated ? 1 : 0;
		}
		return Outcome == EOutcome::Victory && Round <= RewardRounds && Retreats <= RewardRetreats;
	}

	int32 FBattle::GoalNeed() const
	{
		if (Goal.TakesTiles() || Goal.Type == EGoal::HoldGround)
		{
			return Goal.Need > 0 ? Goal.Need : Goal.Tiles.Num();
		}
		int32 All = 0;
		for (const FUnit& U : Units)
		{
			All += (Goal.CountsLeaders() ? U.Team == ETeam::Enemy && U.bLeader && !U.bWaiting : U.bInGoal) ? 1 : 0;
		}
		return Goal.Need > 0 ? Goal.Need : All;
	}

	FString FBattle::GoalProgress() const
	{
		const int32 More = Outcome == EOutcome::Ongoing ? NextArrival() : 0;
		return GoalCount() + (More > 0 ? FString::Printf(TEXT("     More foes in round %d"), More) : FString());
	}

	FString FBattle::GoalCount() const
	{
		int32 LeadersOut = 0;
		int32 Safe = 0;
		int32 Standing = 0;
		FString Name;
		for (const FUnit& U : Units)
		{
			LeadersOut += U.Team == ETeam::Enemy && U.bLeader && U.bRetreated ? 1 : 0;
			Safe += U.bInGoal && U.bArrived ? 1 : 0;
			Standing += U.bInGoal && U.IsActive() ? 1 : 0;
			Name = U.bInGoal ? U.Name : Name;
		}
		// The current round only counts once its enemy phase is over, which is when these goals are won.
		const int32 Through = Outcome == EOutcome::Victory ? Goal.Rounds : Round - 1;
		switch (Goal.Type)
		{
		case EGoal::Escort:  return FString::Printf(TEXT("Safe: %d of %d needed     Still on the field: %d"), Safe, GoalNeed(), Standing);
		case EGoal::Reach:   return Name + (Outcome == EOutcome::Victory ? TEXT(" is there") : TEXT(" must end a move on a goal tile"));
		case EGoal::Survive: return FString::Printf(TEXT("Rounds held: %d of %d"), Through, Goal.Rounds);
		case EGoal::Protect: return FString::Printf(TEXT("Rounds held: %d of %d     Standing: %d, at least %d needed"), Through, Goal.Rounds, Standing, GoalNeed());
		case EGoal::Beacons:
			return FString::Printf(TEXT("Beacons lit: %d of %d"), Lit.Num(), GoalNeed()) + (Goal.Rounds > 0 ? FString::Printf(TEXT("     Round %d of %d"), Round, Goal.Rounds) : FString());
		case EGoal::TakeAndEscape:
			return Holder == INDEX_NONE ? Goal.ItemName + TEXT(": end a move on it to take it")
				: Units[Holder].Name + (Outcome == EOutcome::Victory ? TEXT(" got away with ") : TEXT(" must reach an exit with ")) + Goal.ItemName;
		case EGoal::Seize:   return FString::Printf(TEXT("%s: %d of %d"), Goal.Clues.Num() > 0 ? TEXT("Found") : TEXT("Gates open"), Lit.Num(), GoalNeed());
		case EGoal::Intercept:
			return FString::Printf(TEXT("Couriers stopped: %d of %d     Still running: %d"), Stopped(), GoalNeed(), Standing);
		case EGoal::HoldGround:
			return FString::Printf(TEXT("Ground held: %d of %d rounds     Standing on: %d, at least %d needed"), Held, Goal.Rounds, TilesHeld(), GoalNeed());
		case EGoal::DefeatTogether:
			return FString::Printf(TEXT("Captains out: %d of %d"), LeadersOut, GoalNeed())
				+ (FirstOut > 0 && Outcome == EOutcome::Ongoing ? FString::Printf(TEXT("     Rounds left before they come back: %d"), FirstOut + Goal.Within - Round) : FString());
		default:             return FString::Printf(TEXT("Enemy leaders forced out: %d of %d"), LeadersOut, GoalNeed());
		}
	}

	TArray<FGoalMark> FBattle::GoalMarks() const
	{
		TArray<FGoalMark> Out;
		for (const FIntPoint& P : Goal.Tiles)
		{
			const bool bLit = Lit.Contains(P);
			Out.Add({ P, Goal.Type == EGoal::Beacons ? (bLit ? TEXT("LIT") : TEXT("BEACON")) : Goal.Clues.Num() > 0 ? (bLit ? TEXT("FOUND") : TEXT("SEARCH")) : Goal.Type == EGoal::Seize ? (bLit ? TEXT("OPEN") : TEXT("GATE")) : Goal.Type == EGoal::TakeAndEscape || Goal.Type == EGoal::Intercept ? TEXT("EXIT") : Goal.Type == EGoal::HoldGround ? TEXT("HOLD") : TEXT("GOAL"), bLit });
		}
		if (Goal.Type == EGoal::TakeAndEscape && Holder == INDEX_NONE)
		{
			Out.Insert({ ItemAt, Goal.ItemName, false }, 0); // it comes first
		}
		for (const FUnit& U : Units)
		{
			if (Goal.Type == EGoal::DefeatTogether && U.Team == ETeam::Enemy && U.bLeader && U.IsActive())
			{
				Out.Add({ U.Pos, TEXT("CAPTAIN"), false });
			}
			if (Goal.Type == EGoal::Intercept && U.bInGoal && U.IsActive())
			{
				Out.Insert({ U.Pos, TEXT("COURIER"), false }, 0);
			}
		}
		return Out;
	}

	bool FBattle::MoveUnit(int32 Id, FIntPoint To, TArray<FBattleEvent>& Out)
	{
		if (!CanAct(Id) || Units[Id].bMoved)
		{
			return false;
		}
		const FReach Reach = ReachOf(Id);
		if (!CanStop(Id, Reach, To))
		{
			return false;
		}
		FUnit& U = Units[Id];
		if (To == U.Pos)
		{
			return true;
		}
		Walk(U, Reach, To, Out);
		UseTile(U, Out);
		if (Goal.Type == EGoal::Reach || Goal.TakesTiles() || Goal.Type == EGoal::TakeAndEscape)
		{
			CheckOutcome(Out);
		}
		return true;
	}

	void FBattle::UseTile(FUnit& U, TArray<FBattleEvent>& Out)
	{
		if (!U.IsHero())
		{
			return;
		}
		if (Goal.TakesTiles() && Goal.Tiles.Contains(U.Pos) && !Lit.Contains(U.Pos))
		{
			Lit.Add(U.Pos);
			FBattleEvent& E = Out.AddDefaulted_GetRef();
			E.Type = Goal.Type == EGoal::Seize ? EEvent::Gate : EEvent::Beacon;
			E.Unit = U.Id;
			E.Amount = Lit.Num();
			const int32 Which = Goal.Tiles.Find(U.Pos);
			E.Text = Goal.Clues.IsValidIndex(Which) ? TEXT("Found: ") + Goal.Clues[Which] : FString::Printf(TEXT("%s: %d of %d"), Goal.Type == EGoal::Seize ? TEXT("Gate open") : TEXT("Beacon lit"), Lit.Num(), GoalNeed());
			if (Goal.Type == EGoal::Seize)
			{
				OpenGate(U.Pos, Out);
			}
		}
		else if (Goal.Type == EGoal::TakeAndEscape && Holder == INDEX_NONE && U.Pos == ItemAt)
		{
			Holder = U.Id;
			U.bInGoal = true; // foes go for whoever holds it
			for (FUnit& Foe : Units)
			{
				Foe.Mode = Foe.Team == ETeam::Enemy ? EMode::Charge : Foe.Mode;
			}
			FBattleEvent& E = Out.AddDefaulted_GetRef();
			E.Type = EEvent::ItemTaken;
			E.Unit = U.Id;
			E.Text = Goal.ItemName;
		}
	}

	void FBattle::Walk(FUnit& U, const FReach& Reach, FIntPoint To, TArray<FBattleEvent>& Out)
	{
		FBattleEvent& E = Out.AddDefaulted_GetRef();
		E.Type = EEvent::Move;
		E.Unit = U.Id;
		E.Path = Grid.PathTo(Reach, To);
		U.Pos = To;
		U.bMoved = true;
	}

	void FBattle::Strike(FUnit& From, FUnit& To, const FStrikeLine& L, TArray<FBattleEvent>& Out)
	{
		if (!L.bCanStrike || !From.IsActive() || !To.IsActive())
		{
			return;
		}
		const bool bHit = Random.RandRange(0, 99) < L.Hit;
		const bool bCrit = bHit && Random.RandRange(0, 99) < L.Crit;
		const int32 Damage = bHit ? FMath::Min(To.HP, bCrit ? L.Damage * 3 / 2 : L.Damage) : 0;
		To.HP -= Damage;

		FBattleEvent& E = Out.AddDefaulted_GetRef();
		E.Type = bHit ? EEvent::Strike : EEvent::Miss;
		E.Unit = From.Id;
		E.Target = To.Id;
		E.Amount = Damage;
		E.bCrit = bCrit;
		if (To.HP <= 0)
		{
			Retreat(To, Out);
		}
	}

	void FBattle::Retreat(FUnit& U, TArray<FBattleEvent>& Out)
	{
		U.bRetreated = true;
		FBattleEvent& E = Out.AddDefaulted_GetRef();
		E.Type = EEvent::Retreat;
		E.Unit = U.Id;
		if (U.Move == 0)
		{
			return; // a lantern that goes dark is not carried anywhere
		}

		FUnit* Carrier = nullptr;
		for (FUnit& Ally : Units)
		{
			if (!Ally.IsActive() || Ally.Team != U.Team || U.Team == ETeam::Unrested || Ally.Move == 0)
			{
				continue;
			}
			const int32 Range = Distance(Ally.Pos, U.Pos);
			if (Range <= CarryRange && (!Carrier || Range < Distance(Carrier->Pos, U.Pos)))
			{
				Carrier = &Ally;
			}
			if (BondRank(Ally.Id, U.Id) >= 2)
			{
				// Falling in the enemy phase leaves the whole next turn; falling in one's own phase
				// needs one more count to survive this phase's end.
				const bool bOwnPhase = (Ally.Team == ETeam::Player) == (Phase == ETeam::Player);
				Ally.ResolvePhases = bOwnPhase ? 2 : 1;
			}
		}
		if (Carrier)
		{
			Carrier->bCarryNext = true;
			E.Target = Carrier->Id;
		}
		if (U.Id == Holder)
		{
			Holder = INDEX_NONE;
			ItemAt = U.Pos;
			U.bInGoal = false;
			FBattleEvent& Drop = Out.AddDefaulted_GetRef();
			Drop.Type = EEvent::ItemDropped;
			Drop.Unit = U.Id;
			Drop.Text = Goal.ItemName;
		}
	}

	void FBattle::GainXP(FUnit& U, int32 Amount, TArray<FBattleEvent>& Out)
	{
		if (!U.IsHero())
		{
			return;
		}
		U.XP += Amount;
		FBattleEvent& E = Out.AddDefaulted_GetRef();
		E.Type = EEvent::XP;
		E.Unit = U.Id;
		E.Amount = Amount;
		while (U.XP >= 100)
		{
			U.XP -= 100;
			U.LevelUp();
			FBattleEvent& Up = Out.AddDefaulted_GetRef();
			Up.Type = EEvent::LevelUp;
			Up.Unit = U.Id;
			Up.Amount = U.Level;
		}
	}

	bool FBattle::Attack(int32 Id, int32 Target, EStance Stance, TArray<FBattleEvent>& Out)
	{
		if (!CanAct(Id) || !Units.IsValidIndex(Target))
		{
			return false;
		}
		FUnit& A = Units[Id];
		FUnit& D = Units[Target];
		if (!D.IsActive() || !A.IsHostileTo(D) || !Grid.Strikes(A.Weapon, A.Pos, D.Pos))
		{
			return false;
		}

		const FForecast F = Forecast(Id, A.Pos, Target, Stance);
		const int32 HPBeforeA = A.HP;
		const int32 HPBeforeD = D.HP;
		A.bActed = true;
		A.Keen = 0; // the forecast has it already
		if (A.Stance != Stance)
		{
			A.Stance = Stance;
			FBattleEvent& E = Out.AddDefaulted_GetRef();
			E.Type = EEvent::Stance;
			E.Unit = Id;
			E.Text = StanceName(Stance);
		}

		if (F.bDefenderFirst)
		{
			Strike(D, A, F.Defender, Out);
			Strike(A, D, F.Attacker, Out);
		}
		else
		{
			Strike(A, D, F.Attacker, Out);
			Strike(D, A, F.Defender, Out);
		}
		if (F.Attacker.Strikes == 2)
		{
			Strike(A, D, F.Attacker, Out);
		}
		else if (F.Defender.Strikes == 2)
		{
			Strike(D, A, F.Defender, Out);
		}

		// On ice, a blow from the next tile sends whoever took it sliding.
		if (Distance(A.Pos, D.Pos) == 1)
		{
			const FIntPoint Way = D.Pos - A.Pos;
			const bool bFoeSlides = D.IsActive() && D.HP < HPBeforeD && Grid.At(D.Pos) == ETerrain::Ice;
			const bool bOwnSlide = A.IsActive() && A.HP < HPBeforeA && Grid.At(A.Pos) == ETerrain::Ice;
			if (bFoeSlides)
			{
				Slide(Target, Way, 0, Out);
			}
			if (bOwnSlide)
			{
				Slide(Id, FIntPoint::ZeroValue - Way, 0, Out);
			}
		}

		// Everyone is rewarded for the exchange they took part in, on either side of it.
		const auto Reward = [&](FUnit& U, const FUnit& Foe, bool bDealtDamage)
		{
			if (U.IsActive())
			{
				int32 XP = bDealtDamage ? FMath::Clamp(10 + 3 * (Foe.Level - U.Level), 4, 20) : 3;
				XP += Foe.bRetreated && !Foe.bReturned ? (Foe.bLeader ? 50 : 20) : 0;
				GainXP(U, XP, Out);
				for (const FUnit& Ally : Units)
				{
					if (Ally.IsActive() && Ally.IsHero() && U.IsHero() && Distance(Ally.Pos, U.Pos) == 1)
					{
						GainBond(U.Id, Ally.Id, 2, Out);
					}
				}
			}
		};
		Reward(A, D, D.HP < HPBeforeD);
		Reward(D, A, A.HP < HPBeforeA);
		if (A.Scroll == EScroll::Void && !A.bScrollUsed && D.bRetreated && A.IsActive())
		{
			A.bScrollUsed = true;
			A.bActed = A.bMoved = false;
			FBattleEvent& E = Out.AddDefaulted_GetRef();
			E.Type = EEvent::Scroll;
			E.Unit = Id;
			E.Text = ScrollName(A.Scroll);
		}
		CheckOutcome(Out);
		return true;
	}

	bool FBattle::Heal(int32 Id, int32 Target, TArray<FBattleEvent>& Out)
	{
		if (!CanAct(Id) || !Units.IsValidIndex(Target) || Id == Target)
		{
			return false;
		}
		FUnit& U = Units[Id];
		FUnit& T = Units[Target];
		if (!U.Weapon.bHeals || !T.IsActive() || U.IsHostileTo(T) || T.HP >= T.Stats.MaxHP || !U.Weapon.Reaches(Distance(U.Pos, T.Pos)))
		{
			return false;
		}
		const int32 Amount = FMath::Min(HealAmount(Id), T.Stats.MaxHP - T.HP);
		T.HP += Amount;
		U.bActed = true;
		FBattleEvent& E = Out.AddDefaulted_GetRef();
		E.Type = EEvent::Heal;
		E.Unit = Id;
		E.Target = Target;
		E.Amount = Amount;
		GainXP(U, 12, Out);
		if (U.IsHero() && T.IsHero())
		{
			GainBond(Id, Target, 3, Out);
		}
		return true;
	}

	bool FBattle::Wait(int32 Id)
	{
		if (!CanAct(Id))
		{
			return false;
		}
		Units[Id].bActed = true;
		return true;
	}

	void FBattle::BeginPhase(ETeam Team, TArray<FBattleEvent>& Out)
	{
		Phase = Team;
		FBattleEvent& E = Out.AddDefaulted_GetRef();
		E.Type = EEvent::PhaseStart;
		E.Team = Team;
		E.Amount = Round;

		if (Team == ETeam::Player)
		{
			// A new round: the Deep Ring asks whether a unit has moved this round.
			for (FUnit& U : Units)
			{
				U.bMoved = false;
			}
			for (int32 I = Floods.Num() - 1; I >= 0; --I)
			{
				if (Round > Floods[I].LastRound)
				{
					Grid.Tiles[Floods[I].Tile] = Floods[I].Was;
					Floods.RemoveAt(I);
					Out.AddDefaulted_GetRef().Type = EEvent::TilesChanged;
				}
			}
			LetIn(Out);
			for (int32 I = 0; I < Tolls.Num(); ++I)
			{
				if (Tolls[I].Round == Round)
				{
					ApplyToll(Tolls[I], Out);
				}
			}
		}

		for (FUnit& U : Units)
		{
			if (!U.IsActive() || (U.Team == ETeam::Player) != (Team == ETeam::Player))
			{
				continue;
			}
			U.bMoved = false;
			U.bActed = false;
			U.Braced = 0;
			U.bCarrying = U.bCarryNext;
			U.bCarryNext = false;
			// Foes who have lost patience find no rest, or one on a shrine could outlast a tired company for ever.
			const int32 Rest = U.Team == ETeam::Enemy && Round >= PatienceRound ? 0 : TerrainInfo(Grid.At(U.Pos)).Heal;
			const int32 Amount = FMath::Min(Rest, U.Stats.MaxHP - U.HP);
			if (Amount > 0)
			{
				U.HP += Amount;
				FBattleEvent& H = Out.AddDefaulted_GetRef();
				H.Type = EEvent::Heal;
				H.Unit = U.Id;
				H.Target = U.Id;
				H.Amount = Amount;
			}
		}
	}

	void FBattle::EndPhaseFor(ETeam Team)
	{
		for (FUnit& U : Units)
		{
			if ((U.Team == ETeam::Player) == (Team == ETeam::Player))
			{
				U.bCarrying = false;
				U.bPinned = false;
				U.bOffbeat = false;
				U.Keen = 0;
				U.ResolvePhases = FMath::Max(0, U.ResolvePhases - 1);
			}
		}
	}

	bool FBattle::EndPlayerPhase(TArray<FBattleEvent>& Out)
	{
		if (Outcome != EOutcome::Ongoing || Phase != ETeam::Player)
		{
			return false;
		}
		StepAllies(Out);
		if (Outcome != EOutcome::Ongoing)
		{
			return true;
		}
		EndPhaseFor(ETeam::Player);
		BeginPhase(ETeam::Enemy, Out);
		return true;
	}

	void FBattle::ApplyToll(const FTollEvent& Toll, TArray<FBattleEvent>& Out)
	{
		FBattleEvent& E = Out.AddDefaulted_GetRef();
		E.Type = EEvent::Toll;
		E.Text = TollName(Toll.Effect);

		switch (Toll.Effect)
		{
		case EToll::RisingTide:
			for (const FIntPoint& P : Toll.Tiles)
			{
				FloodTile(P);
			}
			Out.AddDefaulted_GetRef().Type = EEvent::TilesChanged;
			break;

		case EToll::GraveFog:
			FogUntil = Round + 2;
			break;

		case EToll::RestlessRising:
			for (const FIntPoint& Grave : Toll.Tiles)
			{
				const int32 Best = FreeTileNear(Grave);
				if (Best == INDEX_NONE)
				{
					continue;
				}
				FUnit Risen = UnrestedTemplate;
				Risen.Id = Units.Num();
				Risen.Team = ETeam::Unrested;
				Risen.Mode = EMode::Charge;
				Risen.Pos = Grid.Point(Best);
				Risen.HP = Risen.Stats.MaxHP;
				Units.Add(Risen);
				FBattleEvent& S = Out.AddDefaulted_GetRef();
				S.Type = EEvent::Spawn;
				S.Unit = Risen.Id;
			}
			break;

		case EToll::Turning:
			for (FUnit& U : Units)
			{
				if (U.IsActive())
				{
					U.Stance = StanceBeating(U.Stance);
					FBattleEvent& S = Out.AddDefaulted_GetRef();
					S.Type = EEvent::Stance;
					S.Unit = U.Id;
					S.Text = StanceName(U.Stance);
				}
			}
			break;

		case EToll::DeepRing:
			DeepRingRound = Round;
			break;
		}
	}

	void FBattle::CheckOutcome(TArray<FBattleEvent>& Out, bool bHeld)
	{
		if (Outcome != EOutcome::Ongoing)
		{
			return;
		}
		const bool bHeroesLeft = Units.ContainsByPredicate([](const FUnit& U) { return U.IsHero() && U.IsActive(); });
		int32 LeadersOut = 0;
		int32 Safe = 0;
		int32 Standing = 0;
		bool bThere = false;
		for (const FUnit& U : Units)
		{
			LeadersOut += U.Team == ETeam::Enemy && U.bLeader && U.bRetreated ? 1 : 0;
			Safe += U.bInGoal && U.bArrived ? 1 : 0;
			Standing += U.bInGoal && U.IsActive() ? 1 : 0;
			bThere |= U.bInGoal && U.IsActive() && Goal.Tiles.Contains(U.Pos);
		}

		const int32 Need = GoalNeed();
		bool bWon = false;
		bool bFailed = false;
		switch (Goal.Type)
		{
		case EGoal::DefeatLeader:
			bWon = LeadersOut >= Need;
			break;
		case EGoal::Escort:
			bWon = Safe >= Need;
			bFailed = Safe + Standing < Need;
			break;
		case EGoal::Reach:
			bWon = bThere;
			bFailed = Standing == 0;
			break;
		case EGoal::Survive:
			bWon = bHeld && Round >= Goal.Rounds;
			break;
		case EGoal::Protect:
			bWon = bHeld && Round >= Goal.Rounds;
			bFailed = Standing < Need;
			break;
		case EGoal::Beacons:
			bWon = Lit.Num() >= Need;
			bFailed = !bWon && bHeld && Goal.Rounds > 0 && Round >= Goal.Rounds;
			break;
		case EGoal::TakeAndEscape:
			bWon = bThere; // only the holder is ever in this goal
			break;
		case EGoal::Seize:
			bWon = Lit.Num() >= Need;
			break;
		case EGoal::Intercept:
			bWon = Stopped() >= Need;
			bFailed = Stopped() + Standing < Need;
			break;
		case EGoal::HoldGround:
			if (bHeld && bHeroesLeft && TilesHeld() >= Need)
			{
				++Held;
				FBattleEvent& E = Out.AddDefaulted_GetRef();
				E.Type = EEvent::Beacon;
				E.Unit = Units.IndexOfByPredicate([this](const FUnit& U) { return U.IsHero() && U.IsActive() && Goal.Tiles.Contains(U.Pos); });
				E.Amount = Held;
				E.Text = FString::Printf(TEXT("Ground held: %d of %d"), Held, Goal.Rounds);
			}
			bWon = Held >= Goal.Rounds || !Units.ContainsByPredicate([this](const FUnit& U) { return U.Team != ETeam::Player && (U.IsActive() || (U.bWaiting && U.ArriveStage <= Stage)); }); // nobody is left to contest it, or still to come
			bFailed = !bWon && Units.FilterByPredicate([this](const FUnit& U)
			{
				return U.IsHero() && U.IsActive() && Goal.Tiles.ContainsByPredicate([&](const FIntPoint& P) { const FTerrainInfo& Ground = TerrainInfo(Grid.At(P)); return (U.bMounted ? Ground.MountedCost : Ground.FootCost) > 0; });
			}).Num() < Need; // too few are left to hold it
			break;
		case EGoal::DefeatTogether:
			bWon = LeadersOut >= Need;
			FirstOut = LeadersOut > 0 && FirstOut == 0 ? Round : FirstOut;
			if (!bWon && bHeroesLeft && bHeld && FirstOut > 0 && Round >= FirstOut + Goal.Within - 1)
			{
				BringBack(Out);
			}
			break;
		}

		if (bHeroesLeft && bWon && Later.Num() > 0)
		{
			NextStage(Out);
			CheckOutcome(Out); // the next stage may already be met
			return;
		}
		if (!bHeroesLeft || bFailed)
		{
			Outcome = EOutcome::Defeat;
			Out.AddDefaulted_GetRef().Type = EEvent::Defeat;
		}
		else if (bWon)
		{
			Outcome = EOutcome::Victory;
			Out.AddDefaulted_GetRef().Type = EEvent::Victory;
			for (FUnit& U : Units)
			{
				if (U.IsHero() && U.IsActive())
				{
					GainXP(U, 20, Out);
				}
			}
		}
	}
}
