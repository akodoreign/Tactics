#include "Battle.h"

namespace FiveBells
{
	const TCHAR* TemperName(ETemper Temper)
	{
		static const TCHAR* const Names[] = { TEXT("Cunning"), TEXT("Steadfast"), TEXT("Bold"), TEXT("Wary"), TEXT("Drilled") };
		return Names[static_cast<int32>(Temper)];
	}

	const TCHAR* TemperText(ETemper Temper)
	{
		static const TCHAR* const Texts[] = {
			TEXT("reads your stance, and looks for healers and Kanae"),
			TEXT("goes for whoever is nearest, and never changes stance"),
			TEXT("goes for whoever stands alone, and never changes stance"),
			TEXT("strikes whoever cannot strike back, and never changes stance"),
			TEXT("reads your stance, and joins in on whoever is hurt") };
		return Texts[static_cast<int32>(Temper)];
	}

	const TCHAR* TraitName(ETrait Trait)
	{
		static const TCHAR* const Names[] = { TEXT(""), TEXT("Tower shield"), TEXT("Quicker hand"), TEXT("War drum") };
		return Names[static_cast<int32>(Trait)];
	}

	const TCHAR* TraitText(ETrait Trait)
	{
		static const TCHAR* const Texts[] = { TEXT(""),
			TEXT("takes half the damage from anyone who is not on the next tile"),
			TEXT("strikes first when attacked from the next tile, but not from further away"),
			TEXT("their friends within 2 tiles deal 2 more damage for as long as they drum") };
		return Texts[static_cast<int32>(Trait)];
	}

	bool FBattle::IsRooted(const FUnit& U) const
	{
		return U.Mode == EMode::Hold && Round < PatienceRound && (U.ChargeRound == 0 || Round < U.ChargeRound) && U.HP >= U.Stats.MaxHP;
	}

	/** Tiles a unit could strike this turn from anywhere it can stand. */
	TArray<bool> FBattle::ThreatOf(const FUnit& U) const
	{
		TArray<bool> Threat;
		Threat.Init(false, Grid.Tiles.Num());
		const FReach Reach = ReachOf(U.Id);
		for (int32 I = 0; I < Grid.Tiles.Num(); ++I)
		{
			const FIntPoint From = Grid.Point(I);
			if (!CanStop(U.Id, Reach, From))
			{
				continue;
			}
			const int32 R = U.Weapon.MaxRange + 1; // from a tower
			for (int32 Y = From.Y - R; Y <= From.Y + R; ++Y)
			{
				for (int32 X = From.X - R; X <= From.X + R; ++X)
				{
					const FIntPoint P(X, Y);
					if (Grid.Contains(P) && Grid.Strikes(U.Weapon, From, P))
					{
						Threat[Grid.Index(P)] = true;
					}
				}
			}
		}
		return Threat;
	}

	TArray<bool> FBattle::DangerZone() const
	{
		TArray<bool> Danger;
		Danger.Init(false, Grid.Tiles.Num());
		for (const FUnit& Foe : Units)
		{
			if (!Foe.IsActive() || Foe.Team == ETeam::Player)
			{
				continue;
			}
			const bool bStays = IsRooted(Foe);
			const TArray<bool> Threat = bStays ? TArray<bool>() : ThreatOf(Foe);
			for (int32 I = 0; I < Danger.Num(); ++I)
			{
				Danger[I] |= bStays ? Grid.Strikes(Foe.Weapon, Foe.Pos, Grid.Point(I)) : Threat[I];
			}
		}
		return Danger;
	}

	int32 FBattle::Intent(int32 Foe) const
	{
		FBattle Then = *this;
		Then.UpdateModes();
		if (!Units.IsValidIndex(Foe) || !Units[Foe].IsActive() || Units[Foe].Team == ETeam::Player)
		{
			return INDEX_NONE;
		}
		TArray<TArray<bool>> Threat;
		Threat.SetNum(Units.Num());
		for (const FUnit& Hero : Units)
		{
			if (Hero.IsHero() && Hero.IsActive())
			{
				Threat[Hero.Id] = ThreatOf(Hero);
			}
		}
		const FPlan Plan = Then.BestPlan(Then.Units[Foe], Threat);
		return Plan.bValid ? Plan.Target : INDEX_NONE;
	}

	void FBattle::UpdateModes()
	{
		TArray<int32> Woken;
		for (FUnit& U : Units)
		{
			if (!U.IsActive() || U.Team != ETeam::Enemy)
			{
				continue;
			}
			const bool bHurt = U.HP < U.Stats.MaxHP;
			if (Round >= PatienceRound || (U.ChargeRound > 0 && Round >= U.ChargeRound) || (bHurt && (U.Mode == EMode::Hold || (U.Mode == EMode::Guard && U.Temper != ETemper::Steadfast))))
			{
				U.Mode = EMode::Charge;
			}
			if (U.Mode == EMode::Zone)
			{
				const int32 Range = MoveOf(U) + U.Weapon.MaxRange;
				const bool bHeroNear = Units.ContainsByPredicate([&](const FUnit& Hero)
				{
					return Hero.Team == ETeam::Player && Hero.IsActive() && Distance(Hero.Pos, U.Pos) <= Range;
				});
				if (bHeroNear || bHurt)
				{
					Woken.AddUnique(U.Group);
				}
			}
		}
		for (FUnit& U : Units)
		{
			if (U.Mode == EMode::Zone && Woken.Contains(U.Group))
			{
				U.Mode = EMode::Charge;
			}
		}
	}

	FBattle::FPlan FBattle::BestPlan(const FUnit& U, const TArray<TArray<bool>>& Threat) const
	{
		FPlan Best;
		const FReach Reach = ReachOf(U.Id);

		// Tiles, then targets, then stances are visited in a fixed order and only a strictly better
		// score replaces the best, so ties always resolve the same way.
		for (int32 I = 0; I < Grid.Tiles.Num(); ++I)
		{
			const FIntPoint Tile = Grid.Point(I);
			if (!CanStop(U.Id, Reach, Tile)
				|| (U.Mode == EMode::Hold && Tile != U.Pos)
				|| (U.Mode == EMode::Zone && Tile != U.Pos)
				|| (U.Mode == EMode::Guard && Distance(Tile, U.Post) > U.GuardRadius))
			{
				continue;
			}
			const FTerrainInfo& Ground = TerrainInfo(Grid.Tiles[I]);
			const bool bReads = U.Temper == ETemper::Cunning || U.Temper == ETemper::Drilled;
			const int32 Caution = U.Temper == ETemper::Bold ? 0 : U.Temper == ETemper::Wary ? 220 : U.Temper == ETemper::Cunning ? 150 : 80;

			for (const FUnit& Target : Units)
			{
				if (!Target.IsActive() || !U.IsHostileTo(Target) || !Grid.Strikes(U.Weapon, Tile, Target.Pos))
				{
					continue;
				}
				int32 Threats = 0;
				for (int32 H = 0; H < Threat.Num(); ++H)
				{
					Threats += H != Target.Id && Threat[H].Num() > 0 && Threat[H][I] ? 1 : 0;
				}

				int32 Liking = Target.bInGoal || (Goal.Type == EGoal::HoldGround && Goal.Tiles.Contains(Target.Pos)) ? 200 : 0;
				switch (U.Temper)
				{
				case ETemper::Cunning:
					Liking += Target.Weapon.bHeals || Target.bLeader ? 200 : 0;
					break;
				case ETemper::Steadfast:
					Liking -= 90 * Distance(U.Pos, Target.Pos);
					break;
				case ETemper::Bold:
					Liking += Units.ContainsByPredicate([&Target](const FUnit& X) { return X.IsActive() && X.Id != Target.Id && X.Team == Target.Team && Distance(X.Pos, Target.Pos) <= 2; }) ? 0 : 350;
					break;
				case ETemper::Wary:
					Liking += Grid.Strikes(Target.Weapon, Target.Pos, Tile) ? 0 : 300;
					break;
				case ETemper::Drilled:
					Liking += 500 * (Target.Stats.MaxHP - Target.HP) / Target.Stats.MaxHP;
					break;
				}

				for (int32 S = 0; S < 3; ++S)
				{
					if (!bReads && S != static_cast<int32>(U.Stance))
					{
						continue;
					}
					const FForecast F = Forecast(U.Id, Tile, Target.Id, static_cast<EStance>(S));
					const int32 Dealt = F.Attacker.Hit * F.Attacker.Damage * F.Attacker.Strikes;
					const int32 Taken = F.Defender.bCanStrike ? F.Defender.Hit * F.Defender.Damage * F.Defender.Strikes : 0;
					const bool bLethal = F.Attacker.Damage * F.Attacker.Strikes >= Target.HP;

					int32 Score = Dealt - Taken / 2 + 100 * Ground.Guard + 5 * Ground.Avoid - Caution * Threats + Liking;
					Score += bLethal ? 40 * F.Attacker.Hit : 0;
					Score += F.bSplash ? F.Attacker.Hit * SplashDamage(Target) : 0;
					if (!Best.bValid || Score > Best.Score)
					{
						Best = { true, bLethal, Score, Tile, Target.Id, static_cast<EStance>(S) };
					}
				}
			}
		}
		return Best;
	}

	FIntPoint FBattle::ApproachTile(const FUnit& U) const
	{
		const FReach Now = ReachOf(U.Id);

		if (U.Mode == EMode::Guard)
		{
			// Back to the post, or as near as it can get.
			FIntPoint Best = U.Pos;
			for (int32 I = 0; I < Grid.Tiles.Num(); ++I)
			{
				const FIntPoint P = Grid.Point(I);
				if (CanStop(U.Id, Now, P) && Distance(P, U.Post) < Distance(Best, U.Post))
				{
					Best = P;
				}
			}
			return Best;
		}
		if (U.Mode != EMode::Charge)
		{
			return U.Pos;
		}

		// Cheapest route to a tile next to the closest foe, then as far along it as this turn allows.
		const FReach Far = Grid.Search(U, Units, MAX_int32 / 2);
		const auto NearestBeside = [&](TFunctionRef<bool(const FUnit&)> Wanted)
		{
			int32 Best = INDEX_NONE;
			for (const FUnit& Foe : Units)
			{
				// Raiders march on the player's side; only the Unrested go looking for anyone.
				if (!Foe.IsActive() || !U.IsHostileTo(Foe) || (U.Team == ETeam::Enemy && Foe.Team != ETeam::Player) || !Wanted(Foe))
				{
					continue;
				}
				for (int32 I = 0; I < Grid.Tiles.Num(); ++I)
				{
					if (Far.Cost[I] != INDEX_NONE && Distance(Grid.Point(I), Foe.Pos) == 1 && (Best == INDEX_NONE || Far.Cost[I] < Far.Cost[Best]))
					{
						Best = I;
					}
				}
			}
			return Best;
		};
		// Raiders go for whoever the goal names, if there is a way to one.
		int32 Nearest = U.Team == ETeam::Enemy ? NearestBeside([this](const FUnit& Foe) { return Foe.bInGoal || (Goal.Type == EGoal::HoldGround && Goal.Tiles.Contains(Foe.Pos)); }) : INDEX_NONE;
		if (Nearest == INDEX_NONE)
		{
			Nearest = NearestBeside([](const FUnit&) { return true; });
		}
		return Nearest == INDEX_NONE ? U.Pos : Along(U, Grid.PathTo(Far, Grid.Point(Nearest)));
	}

	FIntPoint FBattle::Along(const FUnit& U, const TArray<FIntPoint>& Path) const
	{
		const FReach Now = ReachOf(U.Id);
		for (int32 I = Path.Num() - 1; I >= 0; --I)
		{
			if (CanStop(U.Id, Now, Path[I]) && !MustKeepClear(U, Path[I]))
			{
				return Path[I];
			}
		}
		return U.Pos;
	}

	FIntPoint FBattle::StepToward(const FUnit& U, TFunctionRef<bool(FIntPoint)> Wanted, int32& OutCost) const
	{
		OutCost = INDEX_NONE;
		for (const bool bOpen : { true, false })
		{
			const FReach Far = Grid.Search(U, bOpen ? Units : TArray<FUnit>(), MAX_int32 / 2);
			int32 Best = INDEX_NONE;
			for (int32 I = 0; I < Grid.Tiles.Num(); ++I)
			{
				const FIntPoint P = Grid.Point(I);
				if (Far.Cost[I] == INDEX_NONE || !Wanted(P) || (bOpen && P != U.Pos && UnitAt(P)))
				{
					continue;
				}
				if (Best == INDEX_NONE || Far.Cost[I] < Far.Cost[Best])
				{
					Best = I;
				}
			}
			if (Best != INDEX_NONE)
			{
				OutCost = Far.Cost[Best];
				const FIntPoint Step = Along(U, Grid.PathTo(Far, Grid.Point(Best)));
				if (Step != U.Pos || !U.bAlly || Wanted(U.Pos))
				{
					return Step;
				}
				// Friends stand wherever this one could stop. So go round them, if there is a way.
				TArray<FUnit> Solid = Units;
				for (FUnit& X : Solid)
				{
					X.Team = X.Id == U.Id ? X.Team : U.Team == ETeam::Player ? ETeam::Enemy : ETeam::Player;
				}
				const FReach Around = Grid.Search(U, Solid, MAX_int32 / 2);
				return Around.Cost[Best] == INDEX_NONE ? U.Pos : Along(U, Grid.PathTo(Around, Grid.Point(Best)));
			}
		}
		return U.Pos;
	}

	bool FBattle::MustKeepClear(const FUnit& U, FIntPoint P) const
	{
		return U.Team == ETeam::Player && !U.bInGoal && !Goal.TakesTiles() && Goal.Type != EGoal::HoldGround && Goal.Type != EGoal::Intercept && Goal.Tiles.Contains(P);
	}

	void FBattle::StepAllies(TArray<FBattleEvent>& Out)
	{
		if (Goal.Type != EGoal::Escort)
		{
			return; // everyone else holds where they are
		}
		TArray<int32> Waiting;
		for (const FUnit& U : Units)
		{
			if (U.bInGoal && U.IsActive())
			{
				Waiting.Add(U.Id);
			}
		}
		// The one closest to safety walks first and clears the way for the rest.
		while (Waiting.Num() > 0 && Outcome == EOutcome::Ongoing)
		{
			int32 First = INDEX_NONE;
			int32 FirstCost = MAX_int32;
			FIntPoint To = FIntPoint::ZeroValue;
			for (const int32 Id : Waiting)
			{
				int32 Cost = INDEX_NONE;
				const FIntPoint Step = StepToward(Units[Id], [this](FIntPoint P) { return Goal.Tiles.Contains(P); }, Cost);
				if (Cost != INDEX_NONE && Cost < FirstCost)
				{
					First = Id;
					FirstCost = Cost;
					To = Step;
				}
			}
			if (First == INDEX_NONE)
			{
				return;
			}
			Waiting.Remove(First);
			FUnit& U = Units[First];
			const bool bCompany = Units.ContainsByPredicate([&U](const FUnit& Hero) { return Hero.IsHero() && Hero.IsActive() && Distance(Hero.Pos, U.Pos) <= CompanyRange; });
			if (!bCompany || To == U.Pos)
			{
				continue;
			}
			Walk(U, ReachOf(First), To, Out);
			if (Goal.Tiles.Contains(U.Pos))
			{
				U.bArrived = true;
				FBattleEvent& E = Out.AddDefaulted_GetRef();
				E.Type = EEvent::Arrive;
				E.Unit = First;
				CheckOutcome(Out);
			}
		}
	}

	FIntPoint FBattle::LeaveRoom(const FUnit& Hero, FIntPoint Step) const
	{
		if (Goal.Type != EGoal::Reach && Goal.Type != EGoal::TakeAndEscape)
		{
			return Step;
		}
		const FUnit* Named = Units.FindByPredicate([](const FUnit& U) { return U.bInGoal && U.IsActive(); });
		if (!Named || Named->Id == Hero.Id)
		{
			return Step;
		}
		FBattle Then = *this;
		const auto Stuck = [&](FIntPoint P)
		{
			Then.Units[Hero.Id].Pos = P;
			int32 Cost = INDEX_NONE;
			const FUnit& Walker = Then.Units[Named->Id];
			return Then.StepToward(Walker, [this](FIntPoint T) { return Goal.Tiles.Contains(T); }, Cost) == Walker.Pos;
		};
		if (!Stuck(Step))
		{
			return Step;
		}
		const FReach Reach = ReachOf(Hero.Id);
		TArray<FIntPoint> Others;
		for (int32 I = 0; I < Grid.Tiles.Num(); ++I)
		{
			const FIntPoint P = Grid.Point(I);
			if (CanStop(Hero.Id, Reach, P) && !MustKeepClear(Hero, P))
			{
				Others.Add(P);
			}
		}
		Others.StableSort([Step](const FIntPoint& A, const FIntPoint& B) { return Distance(A, Step) < Distance(B, Step); });
		const FIntPoint* Clear = Others.FindByPredicate([&](const FIntPoint& P) { return !Stuck(P); });
		return Clear ? *Clear : Step; // if nothing this hero does helps, it is foes who are in the way
	}

	FIntPoint FBattle::AutoStep(const FUnit& Hero) const
	{
		const FReach Reach = ReachOf(Hero.Id);
		int32 Cost = INDEX_NONE;
		if (Goal.Type == EGoal::Reach)
		{
			return StepToward(Hero, [this](FIntPoint P) { return Goal.Tiles.Contains(P); }, Cost);
		}
		if (Goal.Type == EGoal::HoldGround)
		{
			// Against more foes than heroes, let them come, and go when they are fewer.
			int32 Balance = 0;
			for (const FUnit& U : Units)
			{
				Balance += !U.IsActive() ? 0 : U.IsHero() ? 1 : U.Team == ETeam::Player ? 0 : -1;
			}
			if (Balance < 0)
			{
				return Hero.Pos;
			}
			return Goal.Tiles.Contains(Hero.Pos) ? Hero.Pos : StepToward(Hero, [this](FIntPoint P) { return Goal.Tiles.Contains(P); }, Cost);
		}
		if (Goal.Type == EGoal::Intercept)
		{
			// After the nearest courier, or else to the way out.
			const FUnit* Prey = nullptr;
			for (const FUnit& U : Units)
			{
				Prey = IsCourier(U) && U.IsActive() && (!Prey || Distance(U.Pos, Hero.Pos) < Distance(Prey->Pos, Hero.Pos)) ? &U : Prey;
			}
			return Prey ? StepToward(Hero, [&](FIntPoint P) { return Grid.Strikes(Hero.Weapon, P, Prey->Pos); }, Cost) : Hero.Pos;
		}
		if (Goal.TakesTiles())
		{
			return StepToward(Hero, [this](FIntPoint P) { return Goal.Tiles.Contains(P) && !Lit.Contains(P); }, Cost);
		}
		if (Goal.Type == EGoal::TakeAndEscape && (Holder == INDEX_NONE || Holder == Hero.Id))
		{
			return StepToward(Hero, [this](FIntPoint P) { return Holder == INDEX_NONE ? P == ItemAt : Goal.Tiles.Contains(P); }, Cost);
		}
		if (Goal.Type == EGoal::DefeatLeader)
		{
			const FUnit* Leader = Units.FindByPredicate([](const FUnit& U) { return U.Team == ETeam::Enemy && U.bLeader && U.IsActive(); });
			FIntPoint Step = Hero.Pos;
			for (int32 I = 0; Leader && I < Grid.Tiles.Num(); ++I)
			{
				const FIntPoint P = Grid.Point(I);
				if (CanStop(Hero.Id, Reach, P) && Distance(P, Leader->Pos) < Distance(Step, Leader->Pos))
				{
					Step = P;
				}
			}
			if (Step == Hero.Pos && Leader && Distance(Step, Leader->Pos) > Hero.Weapon.MaxRange)
			{
				// Something is in the way of the straight line, so go round it.
				return StepToward(Hero, [&](FIntPoint P) { return Grid.Strikes(Hero.Weapon, P, Leader->Pos); }, Cost);
			}
			return Step;
		}
		if (Goal.Type == EGoal::DefeatTogether)
		{
			// Split up: the heroes still standing share the captains still standing.
			TArray<const FUnit*> Captains;
			int32 Order = 0;
			for (const FUnit& U : Units)
			{
				if (U.Team == ETeam::Enemy && U.bLeader && U.IsActive())
				{
					Captains.Add(&U);
				}
				Order += U.IsHero() && U.IsActive() && U.Id < Hero.Id ? 1 : 0;
			}
			if (Captains.IsEmpty())
			{
				return Hero.Pos;
			}
			const FIntPoint At = Captains[Order % Captains.Num()]->Pos;
			return StepToward(Hero, [&](FIntPoint P) { return Grid.Strikes(Hero.Weapon, P, At); }, Cost);
		}

		// Keep company with the nearest unit the goal names. In Survive there is none, so stand fast.
		const FUnit* Ward = nullptr;
		for (const FUnit& U : Units)
		{
			if (U.bInGoal && U.IsActive() && (!Ward || Distance(U.Pos, Hero.Pos) < Distance(Ward->Pos, Hero.Pos)))
			{
				Ward = &U;
			}
		}
		if (!Ward)
		{
			return Hero.Pos;
		}
		const auto IsNear = [Ward](FIntPoint P) { return Distance(P, Ward->Pos) < CompanyRange; };
		if (Goal.Type == EGoal::Escort)
		{
			// Walk ahead of the ward, on the side the goal is.
			int32 Best = INDEX_NONE;
			int32 BestLeft = MAX_int32;
			for (int32 I = 0; I < Grid.Tiles.Num(); ++I)
			{
				const FIntPoint P = Grid.Point(I);
				if (!IsNear(P) || !CanStop(Hero.Id, Reach, P) || MustKeepClear(Hero, P))
				{
					continue;
				}
				for (const FIntPoint& Tile : Goal.Tiles)
				{
					if (Distance(P, Tile) < BestLeft)
					{
						Best = I;
						BestLeft = Distance(P, Tile);
					}
				}
			}
			if (Best != INDEX_NONE)
			{
				return Grid.Point(Best);
			}
		}
		return IsNear(Hero.Pos) ? Hero.Pos : StepToward(Hero, IsNear, Cost);
	}

	bool FBattle::StepEnemyPhase(TArray<FBattleEvent>& Out)
	{
		if (Outcome != EOutcome::Ongoing || Phase != ETeam::Enemy)
		{
			return false;
		}
		UpdateModes();

		TArray<TArray<bool>> Threat;
		Threat.SetNum(Units.Num());
		for (const FUnit& Hero : Units)
		{
			if (Hero.IsHero() && Hero.IsActive())
			{
				Threat[Hero.Id] = ThreatOf(Hero);
			}
		}

		// Couriers run before anyone else does a thing, so that their friends cannot be in their way by accident.
		if (const FUnit* Courier = Units.FindByPredicate([this](const FUnit& U) { return IsCourier(U) && CanAct(U.Id); }))
		{
			RunCourier(Courier->Id, Out);
			return true;
		}

		// A captain with an announced art goes first, so that it helps the rest. Then units that can force a retreat, then ranged units, then the rest, then by id.
		int32 Actor = INDEX_NONE;
		int32 ActorRank = 0;
		FPlan Plan;
		for (const FUnit& U : Units)
		{
			if (!CanAct(U.Id))
			{
				continue;
			}
			const FPlan Candidate = BestPlan(U, Threat);
			const int32 Rank = U.bArtReady ? 4 : Candidate.bValid && Candidate.bLethal ? 3 : U.Weapon.MaxRange > 1 ? 2 : 1;
			if (Rank > ActorRank)
			{
				Actor = U.Id;
				ActorRank = Rank;
				Plan = Candidate;
			}
		}

		if (Actor == INDEX_NONE)
		{
			CheckOutcome(Out, true);
			if (Outcome != EOutcome::Ongoing)
			{
				return false;
			}
			EndPhaseFor(ETeam::Enemy);
			++Round;
			BeginPhase(ETeam::Player, Out);
			return false;
		}

		if (Units[Actor].bArtReady)
		{
			UseReadyArt(Actor, Out);
			Plan = BestPlan(Units[Actor], Threat);
		}
		if (Plan.bValid)
		{
			MoveUnit(Actor, Plan.Tile, Out);
			Attack(Actor, Plan.Target, Plan.Stance, Out);
		}
		else
		{
			MoveUnit(Actor, ApproachTile(Units[Actor]), Out);
			Wait(Actor);
		}
		ReadyArt(Actor, Out);
		return true;
	}

	bool FBattle::StepAutoPlay(TArray<FBattleEvent>& Out)
	{
		const FUnit* Hero = Units.FindByPredicate([this](const FUnit& U) { return U.IsHero() && CanAct(U.Id); });
		if (!Hero)
		{
			return false;
		}

		const int32 Id = Hero->Id;
		const FReach Reach = ReachOf(Id);
		if (Goal.Type == EGoal::Reach && Hero->bInGoal)
		{
			// Nothing is worth more than arriving.
			for (const FIntPoint& P : Goal.Tiles)
			{
				if (MoveUnit(Id, P, Out))
				{
					return true;
				}
			}
		}
		if (!Hero->bMoved && Goal.TakesTiles())
		{
			// A beacon or gate in reach comes first; the hero can still strike from there.
			for (const FIntPoint& P : Goal.Tiles)
			{
				if (!Lit.Contains(P) && MoveUnit(Id, P, Out))
				{
					return true;
				}
			}
		}
		// While there are not enough to hold the ground, whoever can stands on it, and whoever does stays. But only once enough of them
		// can be there together: whoever goes alone is soon carried home.
		bool bHolds = Goal.Type == EGoal::HoldGround && TilesHeld() - (Goal.Tiles.Contains(Hero->Pos) ? 1 : 0) < GoalNeed();
		if (bHolds)
		{
			int32 Could = 0;
			for (const FUnit& U : Units)
			{
				const FReach There = U.IsHero() && U.IsActive() ? Grid.Search(U, Units, MoveOf(U)) : FReach();
				Could += There.Cost.Num() > 0 && Goal.Tiles.ContainsByPredicate([&](const FIntPoint& P) { return U.Pos == P || (There.Cost[Grid.Index(P)] != INDEX_NONE && !UnitAt(P)); }) ? 1 : 0;
			}
			bHolds = Could >= GoalNeed();
		}
		if (bHolds && !Hero->bMoved && !Goal.Tiles.Contains(Hero->Pos))
		{
			for (const FIntPoint& P : Goal.Tiles)
			{
				if (MoveUnit(Id, P, Out))
				{
					return true;
				}
			}
		}
		if (!Hero->bMoved && Goal.Type == EGoal::TakeAndEscape)
		{
			// The same for the item, and whoever holds it keeps running.
			const FIntPoint To = Holder == INDEX_NONE ? ItemAt : Holder == Id ? AutoStep(*Hero) : Hero->Pos;
			if (To != Hero->Pos && MoveUnit(Id, To, Out))
			{
				return true;
			}
		}
		int32 BestScore = 0;
		int32 Target = INDEX_NONE;
		FIntPoint Tile = Hero->Pos;
		EStance Stance = Hero->Stance;
		for (int32 I = 0; I < Grid.Tiles.Num(); ++I)
		{
			const FIntPoint P = Grid.Point(I);
			if (!CanStop(Id, Reach, P) || (bHolds && Goal.Tiles.Contains(Hero->Pos) && !Goal.Tiles.Contains(P)) || (Hero->bMoved ? P != Hero->Pos : MustKeepClear(*Hero, P)))
			{
				continue;
			}
			for (const FUnit& Foe : Units)
			{
				if (!Foe.IsActive() || !Hero->IsHostileTo(Foe) || !Grid.Strikes(Hero->Weapon, P, Foe.Pos))
				{
					continue;
				}
				for (int32 S = 0; S < 3; ++S)
				{
					const FForecast F = Forecast(Id, P, Foe.Id, static_cast<EStance>(S));
					const int32 Score = F.Attacker.Hit * F.Attacker.Damage * F.Attacker.Strikes * (IsCourier(Foe) ? 3 : 1) * (Goal.Type == EGoal::HoldGround && Goal.Tiles.Contains(P) ? 3 : 1) + (F.bSplash ? F.Attacker.Hit * SplashDamage(Foe) : 0);
					if (Score > BestScore)
					{
						BestScore = Score;
						Target = Foe.Id;
						Tile = P;
						Stance = static_cast<EStance>(S);
					}
				}
			}
		}

		if (!Hero->bMoved)
		{
			MoveUnit(Id, Target != INDEX_NONE ? Tile : LeaveRoom(*Hero, AutoStep(*Hero)), Out);
		}
		if (Target == INDEX_NONE || !Attack(Id, Target, Stance, Out))
		{
			Wait(Id);
		}
		return true;
	}
}
