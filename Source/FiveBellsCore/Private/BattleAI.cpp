#include "Battle.h"

namespace FiveBells
{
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
			const int32 R = U.Weapon.MaxRange;
			for (int32 Y = From.Y - R; Y <= From.Y + R; ++Y)
			{
				for (int32 X = From.X - R; X <= From.X + R; ++X)
				{
					const FIntPoint P(X, Y);
					if (Grid.Contains(P) && U.Weapon.Reaches(Distance(From, P)))
					{
						Threat[Grid.Index(P)] = true;
					}
				}
			}
		}
		return Threat;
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
			if (U.ChargeRound > 0 && Round >= U.ChargeRound)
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
				if (bHeroNear || U.HP < U.Stats.MaxHP)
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

			for (const FUnit& Target : Units)
			{
				if (!Target.IsActive() || !U.IsHostileTo(Target) || !U.Weapon.Reaches(Distance(Tile, Target.Pos)))
				{
					continue;
				}
				int32 Threats = 0;
				for (int32 H = 0; H < Threat.Num(); ++H)
				{
					Threats += H != Target.Id && Threat[H].Num() > 0 && Threat[H][I] ? 1 : 0;
				}

				for (int32 S = 0; S < 3; ++S)
				{
					const FForecast F = Forecast(U.Id, Tile, Target.Id, static_cast<EStance>(S));
					const int32 Dealt = F.Attacker.Hit * F.Attacker.Damage * F.Attacker.Strikes;
					const int32 Taken = F.Defender.bCanStrike ? F.Defender.Hit * F.Defender.Damage * F.Defender.Strikes : 0;
					const bool bLethal = F.Attacker.Damage * F.Attacker.Strikes >= Target.HP;

					int32 Score = Dealt - Taken / 2 + 100 * Ground.Guard + 5 * Ground.Avoid - 150 * Threats;
					Score += bLethal ? 40 * F.Attacker.Hit : 0;
					Score += Target.Weapon.bHeals || Target.bLeader ? 200 : 0;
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
		int32 Goal = INDEX_NONE;
		for (const FUnit& Foe : Units)
		{
			// Raiders march on the heroes; only the Unrested go looking for anyone.
			if (!Foe.IsActive() || !U.IsHostileTo(Foe) || (U.Team == ETeam::Enemy && Foe.Team != ETeam::Player))
			{
				continue;
			}
			for (int32 I = 0; I < Grid.Tiles.Num(); ++I)
			{
				if (Far.Cost[I] != INDEX_NONE && Distance(Grid.Point(I), Foe.Pos) == 1 && (Goal == INDEX_NONE || Far.Cost[I] < Far.Cost[Goal]))
				{
					Goal = I;
				}
			}
		}
		if (Goal == INDEX_NONE)
		{
			return U.Pos;
		}
		const TArray<FIntPoint> Path = Grid.PathTo(Far, Grid.Point(Goal));
		for (int32 I = Path.Num() - 1; I >= 0; --I)
		{
			if (CanStop(U.Id, Now, Path[I]))
			{
				return Path[I];
			}
		}
		return U.Pos;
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
			if (Hero.Team == ETeam::Player && Hero.IsActive())
			{
				Threat[Hero.Id] = ThreatOf(Hero);
			}
		}

		// Units that can force a retreat go first, then ranged units, then the rest, then by id.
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
			const int32 Rank = Candidate.bValid && Candidate.bLethal ? 3 : U.Weapon.MaxRange > 1 ? 2 : 1;
			if (Rank > ActorRank)
			{
				Actor = U.Id;
				ActorRank = Rank;
				Plan = Candidate;
			}
		}

		if (Actor == INDEX_NONE)
		{
			EndPhaseFor(ETeam::Enemy);
			++Round;
			BeginPhase(ETeam::Player, Out);
			return false;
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
		return true;
	}

	bool FBattle::StepAutoPlay(TArray<FBattleEvent>& Out)
	{
		const FUnit* Hero = Units.FindByPredicate([this](const FUnit& U) { return U.Team == ETeam::Player && CanAct(U.Id); });
		const FUnit* Leader = Units.FindByPredicate([](const FUnit& U) { return U.Team == ETeam::Enemy && U.bLeader && U.IsActive(); });
		if (!Hero || !Leader)
		{
			return false;
		}

		const int32 Id = Hero->Id;
		const FReach Reach = ReachOf(Id);
		int32 BestScore = 0;
		int32 Target = INDEX_NONE;
		FIntPoint Tile = Hero->Pos;
		FIntPoint Step = Hero->Pos;
		EStance Stance = Hero->Stance;
		for (int32 I = 0; I < Grid.Tiles.Num(); ++I)
		{
			const FIntPoint P = Grid.Point(I);
			if (!CanStop(Id, Reach, P) || (Hero->bMoved && P != Hero->Pos))
			{
				continue;
			}
			if (Distance(P, Leader->Pos) < Distance(Step, Leader->Pos))
			{
				Step = P;
			}
			for (const FUnit& Foe : Units)
			{
				if (!Foe.IsActive() || !Hero->IsHostileTo(Foe) || !Hero->Weapon.Reaches(Distance(P, Foe.Pos)))
				{
					continue;
				}
				for (int32 S = 0; S < 3; ++S)
				{
					const FForecast F = Forecast(Id, P, Foe.Id, static_cast<EStance>(S));
					const int32 Score = F.Attacker.Hit * F.Attacker.Damage * F.Attacker.Strikes;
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
			MoveUnit(Id, Target != INDEX_NONE ? Tile : Step, Out);
		}
		if (Target == INDEX_NONE || !Attack(Id, Target, Stance, Out))
		{
			Wait(Id);
		}
		return true;
	}
}
