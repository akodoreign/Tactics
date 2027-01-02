#pragma once

// Simulated players for the tests and for Scripts\Squirrels.ps1. Not part of the game.
#include "Campaign.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace FiveBells
{
	/** How well a simulated player plays. */
	struct FSkill
	{
		enum class EArts : uint8 { Never, Whim, Judged };

		float Noise = 0.f;     // how far a judgement can be off, measured in damage
		float Fear = 1.f;      // how much it minds being struck next turn; 0 does not look
		float Forgets = 0.f;   // the chance to overlook a hero, each turn
		bool bStances = true;  // picks the best stance, or never changes it
		EArts Arts = EArts::Never;
		bool bPresses = false; // forgets most of its fear once the company far outnumbers what is left
	};

	/**
	 * Plays the way a patient person might: strikes when it pays, heals, keeps out of reach of more foes than a hero can
	 * stand, and does what the goal asks. It sees only what the player sees. FSkill makes it
	 * worse, or teaches it arts; as it comes it makes no mistakes and uses none.
	 */
	struct FCarefulPlayer
	{
		FBattle& B;
		FSkill Skill;
		FRandomStream Dice;        // the player's own lapses; the battle's dice are not touched
		int32 Turn = 0;
		TSet<int32> Forgotten;     // heroes overlooked this turn
		bool bActed = false;       // the last step did something
		TArray<TArray<bool>> Threat; // by unit: tiles that foe could strike next turn
		TArray<int32> ToGoal;        // steps left to a goal tile, or empty
		TArray<const FUnit*> Captains;   // whom to force out, while they stand; only for late and shared goals
		TArray<TArray<int32>> ToCaptain; // steps left to each of them

		explicit FCarefulPlayer(FBattle& InBattle, const FSkill& InSkill = FSkill(), int32 Seed = 0) : B(InBattle), Skill(InSkill), Dice(Seed)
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
				const bool bRooted = B.IsRooted(Foe);
				for (int32 I = 0; I < Tiles.Num(); ++I)
				{
					const FIntPoint From = B.Grid.Point(I);
					if (Reach.Cost[I] == INDEX_NONE || (bRooted && From != Foe.Pos) || (Foe.Mode == EMode::Guard && Distance(From, Foe.Post) > Foe.GuardRadius))
					{
						continue;
					}
					for (int32 J = 0; J < Tiles.Num(); ++J)
					{
						Tiles[J] = Tiles[J] || B.Grid.Strikes(Foe.Weapon, From, B.Grid.Point(J));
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
			return B.Units.ContainsByPredicate([&](const FUnit& U) { return B.IsCourier(Foe) || (U.Team == ETeam::Player && U.bInGoal && U.IsActive() && !Threat[Foe.Id].IsEmpty() && Threat[Foe.Id][B.Grid.Index(U.Pos)]); });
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
			case EGoal::HoldGround:
			{
				const FIntPoint* Taken = nullptr; // one hero for each place
				float Nearest = MAX_flt;
				for (const FIntPoint& Tile : B.Goal.Tiles)
				{
					const FUnit* Who = B.UnitAt(Tile);
					if ((!Who || !Who->IsHero() || Who->Id == Hero.Id) && Distance(Tile, P) < Nearest)
					{
						Nearest = Distance(Tile, P);
						Taken = &Tile;
					}
				}
				return Taken ? (Nearest == 0.f ? 12.f : -1.5f * Nearest) : 0.f;
			}
			case EGoal::Intercept:
			{
				float Near = 30.f;
				for (const FUnit& U : B.Units)
				{
					Near = B.IsCourier(U) && U.IsActive() ? FMath::Min<float>(Near, Distance(U.Pos, P)) : Near;
				}
				return -2.f * Near;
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

		/** Uses one art if this seems the moment for it. */
		bool TryArt(TArray<FBattleEvent>& Out)
		{
			for (const FUnit& Hero : B.Units)
			{
				if (!Hero.IsHero() || !B.CanUseArt(Hero.Id) || Hero.Art.Kind == EArt::Swift) // Step sees to that one
				{
					continue;
				}
				const TArray<int32> Foes = B.ArtTargets(Hero.Id);
				if (Skill.Arts == FSkill::EArts::Whim)
				{
					if (Dice.FRand() < 0.12f)
					{
						return B.UseArt(Hero.Id, Foes.Num() > 0 ? Foes[Dice.RandRange(0, Foes.Num() - 1)] : INDEX_NONE, Out);
					}
					continue;
				}
				const auto Near = [&](const FUnit& X) { return X.IsActive() && X.Team == Hero.Team && Distance(X.Pos, Hero.Pos) <= Hero.Art.Range; };
				float Worth = 0.f;
				int32 Target = INDEX_NONE;
				for (const FUnit& X : B.Units)
				{
					switch (Hero.Art.Kind)
					{
					case EArt::Rally: // friends who are about to strike someone
						Worth += Near(X) && B.CanAct(X.Id) && B.Units.ContainsByPredicate([&](const FUnit& Foe) { return Foe.IsActive() && X.IsHostileTo(Foe) && Distance(Foe.Pos, X.Pos) <= B.MoveOf(X) + X.Weapon.MaxRange; }) ? 2.f : 0.f;
						break;
					case EArt::Brace: // friends who are about to be struck
						Worth += Near(X) ? FMath::Min(4.f, Danger(X, X.Pos, INDEX_NONE) * 0.3f) : 0.f;
						break;
					case EArt::Mend:
						Worth += Near(X) ? 0.7f * FMath::Min(Hero.Art.Amount, X.Stats.MaxHP - X.HP) : 0.f;
						break;
					case EArt::Keen: // a blow that would now force someone out
						if (X.IsActive() && Hero.IsHostileTo(X) && Distance(X.Pos, Hero.Pos) <= B.MoveOf(Hero) + Hero.Weapon.MaxRange)
						{
							const int32 Plain = B.Forecast(Hero.Id, Hero.Pos, X.Id, Hero.Stance).Attacker.Damage;
							const int32 Blow = FMath::Max(Plain, Hero.Stats.Power + Hero.Weapon.Might - X.Stats.Guard);
							Worth = X.HP > Blow && X.HP <= Blow + Hero.Art.Amount + 2 ? 10.f : FMath::Max(Worth, X.bLeader ? 8.f : 0.f);
						}
						break;
					case EArt::Pin: // the strongest foe who could reach someone, but is not beside anyone yet
						if (Foes.Contains(X.Id) && !Threat[X.Id].IsEmpty())
						{
							const bool bBeside = B.Units.ContainsByPredicate([&](const FUnit& F) { return F.IsHero() && F.IsActive() && B.Grid.Strikes(X.Weapon, X.Pos, F.Pos); });
							const bool bCould = B.Units.ContainsByPredicate([&](const FUnit& F) { return F.IsHero() && F.IsActive() && Threat[X.Id][B.Grid.Index(F.Pos)]; });
							const float Weight = bCould && !bBeside ? X.Stats.Power + X.Weapon.Might * 0.5f + (X.bLeader ? 4.f : 0.f) : 0.f;
							if (Weight > Worth)
							{
								Worth = Weight;
								Target = X.Id;
							}
						}
						break;
					case EArt::Shove: // get a foe off someone who could not take another blow
						if (Foes.Contains(X.Id) && Danger(Hero, Hero.Pos, INDEX_NONE) >= Hero.HP)
						{
							Worth = 10.f;
							Target = X.Id;
						}
						break;
					case EArt::Flood: // whoever is about to wade up to someone, and the more on dry ground the better
						if (Foes.Contains(X.Id) && !Threat[X.Id].IsEmpty() && !X.bWader)
						{
							const float Weight = 1.5f * B.Units.FilterByPredicate([&](const FUnit& Foe) { return Foe.IsActive() && Hero.IsHostileTo(Foe) && Distance(Foe.Pos, X.Pos) <= 1; }).Num() + 3.f;
							if (Weight > Worth)
							{
								Worth = Weight;
								Target = X.Id;
							}
						}
						break;
					case EArt::Offbeat: // a trait is worth taking away, and so is a captain's strength
						if (Foes.Contains(X.Id) && (X.Trait != ETrait::None ? 7.f : X.bLeader ? 4.5f : 2.f) > Worth)
						{
							Worth = X.Trait != ETrait::None ? 7.f : X.bLeader ? 4.5f : 2.f;
							Target = X.Id;
						}
						break;
					case EArt::Riddle: // a crowd
						Worth += X.IsActive() && Hero.IsHostileTo(X) && !X.bPinned && Distance(X.Pos, Hero.Pos) <= Hero.Art.Range ? 2.2f : 0.f;
						break;
					case EArt::Cure: // whoever has lost the most
						if (Foes.Contains(X.Id) && 0.5f * (X.Stats.MaxHP - X.HP) > Worth)
						{
							Worth = 0.5f * (X.Stats.MaxHP - X.HP);
							Target = X.Id;
						}
						break;
					case EArt::Parley: // whoever would still take the most blows
						if (Foes.Contains(X.Id) && X.HP >= 6 && 4.f + X.HP * 0.4f > Worth)
						{
							Worth = 4.f + X.HP * 0.4f;
							Target = X.Id;
						}
						break;
					case EArt::Lure: // a captain, or someone dangerous, into the middle of friends who can still strike
						if (Foes.Contains(X.Id))
						{
							int32 Ready = 0;
							for (const FUnit& F : B.Units)
							{
								Ready += F.IsHero() && B.CanAct(F.Id) && Distance(F.Pos, Hero.Pos) <= B.MoveOf(F) + F.Weapon.MaxRange ? 1 : 0;
							}
							const float Weight = Ready >= 3 ? Ready + (X.bLeader ? 6.f : 0.f) + (X.Weapon.MaxRange > 1 ? 2.f : 0.f) : 0.f;
							if (Weight > Worth)
							{
								Worth = Weight;
								Target = X.Id;
							}
						}
						break;
					case EArt::Hush: // at the last moment, when its tiles are known to matter
						Worth = B.NextToll()->Round == B.Round + 1 ? 7.f : 0.f;
						break;
					case EArt::Encore: // whoever hits hardest, if there is somebody left to hit and they are not about to fall
						if (Foes.Contains(X.Id) && X.HP > Danger(X, X.Pos, INDEX_NONE) * 0.6f
							&& B.Units.ContainsByPredicate([&](const FUnit& Foe) { return Foe.IsActive() && X.IsHostileTo(Foe) && Distance(Foe.Pos, X.Pos) <= X.Move + X.Weapon.MaxRange; }))
						{
							const float Weight = X.Stats.Power + X.Weapon.Might * 0.5f;
							if (Weight > Worth)
							{
								Worth = Weight;
								Target = X.Id;
							}
						}
						break;
					case EArt::Expose: // a foe whom several friends can still strike, or the captain
						if (Foes.Contains(X.Id))
						{
							float Weight = X.bLeader ? 3.f : 0.f;
							for (const FUnit& F : B.Units)
							{
								Weight += F.IsHero() && B.CanAct(F.Id) && Distance(F.Pos, X.Pos) <= B.MoveOf(F) + F.Weapon.MaxRange ? 2.5f : 0.f;
							}
							Weight = X.HP > 8 ? Weight : 0.f;
							if (Weight > Worth)
							{
								Worth = Weight;
								Target = X.Id;
							}
						}
						break;
					case EArt::Swap: // step in for someone who could not take what is coming, if this hero can
						if (Foes.Contains(X.Id))
						{
							const float Here = Danger(X, X.Pos, INDEX_NONE);
							if (Here >= X.HP && Danger(X, Hero.Pos, INDEX_NONE) < X.HP && Here * 0.7f < Hero.HP)
							{
								Worth = 10.f;
								Target = X.Id;
							}
						}
						break;
					default:
						break;
					}
				}
				if (Worth >= 6.f)
				{
					return B.UseArt(Hero.Id, Target, Out);
				}
			}
			return false;
		}

		bool Step(TArray<FBattleEvent>& Out)
		{
			bActed = false;
			if (Turn != B.Round)
			{
				Turn = B.Round;
				Forgotten.Reset();
				for (const FUnit& Hero : B.Units)
				{
					if (Skill.Forgets > 0.f && Hero.IsHero() && Dice.FRand() < Skill.Forgets)
					{
						Forgotten.Add(Hero.Id);
					}
				}
			}
			Look();
			if (Skill.Arts != FSkill::EArts::Never && TryArt(Out))
			{
				bActed = true;
				return true;
			}
			int32 Ours = 0;
			int32 Theirs = 0;
			for (const FUnit& U : B.Units)
			{
				Ours += U.IsHero() && U.IsActive() ? 1 : 0;
				Theirs += U.Team != ETeam::Player && U.IsActive() ? 1 : 0;
			}
			const float Fear = Skill.Fear * (Skill.bPresses && Ours >= 3 * Theirs ? 0.25f : 1.f) * (B.Round > 2 * FBattle::PatienceRound ? 0.f : 1.f); // nobody hides for ever
			int32 Who = INDEX_NONE;
			int32 Target = INDEX_NONE;
			bool bHeal = false;
			FIntPoint To = FIntPoint::ZeroValue;
			EStance Stance = EStance::Stone;
			float Best = -MAX_flt;
			for (const FUnit& Hero : B.Units)
			{
				if (!Hero.IsHero() || !B.CanAct(Hero.Id) || Forgotten.Contains(Hero.Id))
				{
					continue;
				}
				const FReach Reach = B.ReachOf(Hero.Id);
				const auto Stand = [&](FIntPoint P, int32 Gone)
				{
					const float D = Danger(Hero, P, Gone);
					return Place(Hero, P) - Fear * (0.4f * D + (D >= Hero.HP ? 15.f + (Hero.bInGoal ? 15.f : 0.f) : 0.f)) + TerrainInfo(B.Grid.At(P)).Heal * (Hero.HP < Hero.Stats.MaxHP ? 1.f : 0.f);
				};
				const float Now = Stand(Hero.Pos, INDEX_NONE);
				const auto Consider = [&](float Score, FIntPoint P, int32 At, bool bHealing, EStance S)
				{
					const float Felt = Score - Now + (Skill.Noise > 0.f && Score < 900.f ? Dice.FRandRange(-Skill.Noise, Skill.Noise) : 0.f);
					if (Felt > Best)
					{
						Best = Felt;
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
					const bool bGoal = !B.Goal.TakesTiles() && B.Goal.Type != EGoal::HoldGround && B.Goal.Type != EGoal::Intercept && B.Goal.Tiles.Contains(P);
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
						if (!Other.IsActive() || Other.Id == Hero.Id || !(Hero.IsHostileTo(Other) ? B.Grid.Strikes(Hero.Weapon, P, Other.Pos) : Hero.Weapon.Reaches(Distance(P, Other.Pos))))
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
							if (!Skill.bStances && S != static_cast<int32>(Hero.Stance))
							{
								continue;
							}
							const FForecast F = B.Forecast(Hero.Id, P, Other.Id, static_cast<EStance>(S));
							const int32 Full = F.Attacker.Damage * F.Attacker.Strikes;
							const bool bOut = Full >= Other.HP;
							const float Sure = F.Attacker.Hit / 100.f;
							const float Taken = F.Defender.bCanStrike ? F.Defender.Hit * F.Defender.Damage * F.Defender.Strikes / 100.f * (bOut && !F.bDefenderFirst ? 1.f - Sure : 1.f) : 0.f;
							const float Score = Sure * FMath::Min(Full, Other.HP) + (bOut ? 14.f * Sure : 0.f) + (Stalks(Other) ? 5.f * Sure : 0.f) + (Other.Trait == ETrait::Drum ? 4.f * Sure : 0.f) + (F.bSplash && !bOut ? Sure * FMath::Min(Other.HP - Full, FBattle::SplashDamage(Other)) : 0.f) - FMath::Min(1.f, Fear + 0.2f) * Taken - (Fear > 0.5f && Taken > 0.f && F.Defender.Damage >= Hero.HP ? 10.f : 0.f) - (bOut && TooSoon(Other) ? 40.f : 0.f);
							Consider(Gain + Score + Stand(P, bOut && Sure > 0.7f ? Other.Id : INDEX_NONE), P, Other.Id, false, static_cast<EStance>(S));
						}
					}
				}
			}
			if (Who == INDEX_NONE)
			{
				return false;
			}
			bActed = true;
			B.MoveUnit(Who, To, Out);
			if (Target == INDEX_NONE && Skill.Arts != FSkill::EArts::Never && B.Units[Who].Art.Kind == EArt::Swift && B.UseArt(Who, INDEX_NONE, Out))
			{
				return true; // on they go
			}
			if (B.Outcome == EOutcome::Ongoing && (Target == INDEX_NONE || !(bHeal ? B.Heal(Who, Target, Out) : B.Attack(Who, Target, Stance, Out))))
			{
				B.Wait(Who);
			}
			return B.Outcome == EOutcome::Ongoing;
		}
	};
}

#endif
