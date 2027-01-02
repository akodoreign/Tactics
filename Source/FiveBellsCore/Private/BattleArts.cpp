// Signature arts: one for each hero and each enemy captain, once in a battle, and free to use before acting.
// A hero uses theirs at once. A captain has to announce it a round ahead, so that there is time to answer.
#include "Battle.h"

namespace FiveBells
{
	bool FArt::NeedsTarget() const
	{
		return Kind == EArt::Pin || Kind == EArt::Shove || Kind == EArt::Swap || Kind == EArt::Expose || Kind == EArt::Encore || Kind == EArt::Lure || Kind == EArt::Parley || Kind == EArt::Cure || Kind == EArt::Flood || Kind == EArt::Offbeat;
	}

	bool FBattle::CanUseArt(int32 Id) const
	{
		if (!CanAct(Id) || Units[Id].bArtUsed || !(Units[Id].IsHero() || Units[Id].bArtReady))
		{
			return false;
		}
		const FUnit& U = Units[Id];
		switch (U.Art.Kind)
		{
		case EArt::None:
			return false;
		case EArt::Hush:
			return NextToll() != nullptr;
		case EArt::Riddle:
			return Units.ContainsByPredicate([&U](const FUnit& X) { return X.IsActive() && U.IsHostileTo(X) && !X.bPinned && Distance(X.Pos, U.Pos) <= U.Art.Range; });
		case EArt::Swift:
			return U.bMoved; // there is nothing to give back before the first move
		case EArt::Mend:
			return Units.ContainsByPredicate([&U](const FUnit& X) { return X.IsActive() && X.Team == U.Team && X.HP < X.Stats.MaxHP && Distance(X.Pos, U.Pos) <= U.Art.Range; });
		case EArt::Pin:
		case EArt::Flood:
		case EArt::Offbeat:
		case EArt::Shove:
		case EArt::Swap:
		case EArt::Expose:
		case EArt::Encore:
		case EArt::Lure:
		case EArt::Parley:
		case EArt::Cure:
			return ArtTargets(Id).Num() > 0;
		default:
			return true;
		}
	}

	TArray<int32> FBattle::ArtTargets(int32 Id) const
	{
		TArray<int32> Out;
		const FUnit& U = Units[Id];
		if (U.Art.Kind == EArt::Swap)
		{
			// Each must be able to stand where the other is.
			const auto Fits = [this](const FUnit& X, FIntPoint P)
			{
				const FTerrainInfo& Ground = TerrainInfo(Grid.At(P));
				return (X.bMounted ? Ground.MountedCost : Ground.FootCost) > 0;
			};
			for (const FUnit& X : Units)
			{
				if (X.Id != Id && X.IsActive() && X.Team == U.Team && X.Move > 0 && Distance(X.Pos, U.Pos) <= U.Art.Range && Fits(X, U.Pos) && Fits(U, X.Pos))
				{
					Out.Add(X.Id);
				}
			}
			return Out;
		}
		if (U.Art.Kind == EArt::Cure)
		{
			for (const FUnit& X : Units)
			{
				if (X.IsActive() && X.Team == U.Team && X.Move > 0 && X.HP < X.Stats.MaxHP && Distance(X.Pos, U.Pos) <= U.Art.Range)
				{
					Out.Add(X.Id);
				}
			}
			return Out;
		}
		if (U.Art.Kind == EArt::Encore)
		{
			for (const FUnit& X : Units)
			{
				if (X.Id != Id && X.IsActive() && X.Team == U.Team && !X.bAlly && X.bActed && Distance(X.Pos, U.Pos) <= U.Art.Range)
				{
					Out.Add(X.Id);
				}
			}
			return Out;
		}
		for (const FUnit& Foe : Units)
		{
			if (!Foe.IsActive() || !U.IsHostileTo(Foe) || Distance(Foe.Pos, U.Pos) > U.Art.Range)
			{
				continue;
			}
			if ((U.Art.Kind == EArt::Pin && !Foe.bPinned) || U.Art.Kind == EArt::Expose || (U.Art.Kind == EArt::Offbeat && !Foe.bOffbeat) || (U.Art.Kind == EArt::Flood && FloodedBy(Foe.Pos).Num() > 0) || (U.Art.Kind == EArt::Lure && LureTile(U, Foe) != Foe.Pos)
				|| (U.Art.Kind == EArt::Parley && Foe.Team != ETeam::Unrested && !Foe.bLeader && Foe.HP * 2 <= Foe.Stats.MaxHP) || (U.Art.Kind == EArt::Shove && ShovePath(U, Foe).Num() > 0))
			{
				Out.Add(Foe.Id);
			}
		}
		return Out;
	}

	FIntPoint FBattle::LureTile(const FUnit& From, const FUnit& Foe) const
	{
		FIntPoint Best = Foe.Pos;
		if (Foe.Move == 0 || Distance(From.Pos, Foe.Pos) <= 1)
		{
			return Best;
		}
		int32 Least = MAX_int32;
		for (const FIntPoint& Way : { FIntPoint(0, -1), FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0) })
		{
			const FIntPoint P = From.Pos + Way;
			if (!Grid.Contains(P) || UnitAt(P))
			{
				continue;
			}
			const FTerrainInfo& Ground = TerrainInfo(Grid.At(P));
			if ((Foe.bMounted ? Ground.MountedCost : Ground.FootCost) > 0 && Distance(P, Foe.Pos) < Least)
			{
				Least = Distance(P, Foe.Pos);
				Best = P;
			}
		}
		return Best;
	}

	TArray<FIntPoint> FBattle::SlidePath(const FUnit& Who, FIntPoint From, FIntPoint Way, int32 Steps, bool& bSplash) const
	{
		TArray<FIntPoint> Path;
		bSplash = false;
		if (Who.Move == 0)
		{
			return Path;
		}
		FIntPoint At = From;
		for (int32 I = 1; I <= Steps || Grid.At(At) == ETerrain::Ice; ++I) // nobody stops on ice
		{
			const FIntPoint P = At + Way;
			if (!Grid.Contains(P))
			{
				break;
			}
			if (Grid.At(P) == ETerrain::DeepWater)
			{
				bSplash = Grid.At(At) == ETerrain::Ice;
				break;
			}
			const FUnit* There = UnitAt(P);
			if (TerrainInfo(Grid.At(P)).FootCost == 0 || Grid.At(P) == ETerrain::Tower || (There && There->Id != Who.Id))
			{
				break;
			}
			Path.Add(P);
			At = P;
		}
		return Path;
	}

	TArray<FIntPoint> FBattle::ShovePath(const FUnit& From, const FUnit& Foe) const
	{
		bool bSplash = false;
		return Distance(From.Pos, Foe.Pos) == 1 ? SlidePath(Foe, Foe.Pos, Foe.Pos - From.Pos, From.Art.Amount, bSplash) : TArray<FIntPoint>();
	}

	void FBattle::Slide(int32 Id, FIntPoint Way, int32 Steps, TArray<FBattleEvent>& Out)
	{
		FUnit& U = Units[Id];
		bool bSplash = false;
		const TArray<FIntPoint> Path = SlidePath(U, U.Pos, Way, Steps, bSplash);
		if (Path.Num() > 0)
		{
			FBattleEvent& M = Out.AddDefaulted_GetRef();
			M.Type = EEvent::Move;
			M.Unit = Id;
			M.Path = Path;
			M.Amount = 1; // not on their own feet
			U.Pos = Path.Last();
		}
		if (bSplash)
		{
			FBattleEvent& E = Out.AddDefaulted_GetRef();
			E.Type = EEvent::Splash;
			E.Unit = Id;
			E.Amount = FMath::Min(U.HP, SplashDamage(U));
			U.HP -= E.Amount;
			if (U.HP <= 0)
			{
				Retreat(U, Out);
			}
		}
	}

	bool FBattle::UseArt(int32 Id, int32 Target, TArray<FBattleEvent>& Out)
	{
		if (!CanUseArt(Id) || (Units[Id].Art.NeedsTarget() && !ArtTargets(Id).Contains(Target)))
		{
			return false;
		}
		FUnit& U = Units[Id];
		const FArt& Art = U.Art;
		U.bArtUsed = true;
		U.bArtReady = false;
		FBattleEvent& E = Out.AddDefaulted_GetRef();
		E.Type = EEvent::Art;
		E.Unit = Id;
		E.Target = Art.NeedsTarget() ? Target : INDEX_NONE;
		E.Text = Art.Name;

		const auto Near = [&U, &Art](const FUnit& X) { return X.IsActive() && X.Team == U.Team && Distance(X.Pos, U.Pos) <= Art.Range; };
		switch (Art.Kind)
		{
		case EArt::Rally:
			for (FUnit& X : Units)
			{
				X.ResolvePhases = Near(X) ? FMath::Max(1, X.ResolvePhases) : X.ResolvePhases; // to the end of this phase
			}
			break;
		case EArt::Brace:
			for (FUnit& X : Units)
			{
				X.Braced = Near(X) ? FMath::Max(X.Braced, Art.Amount) : X.Braced;
			}
			break;
		case EArt::Keen:
			U.Keen = Art.Amount;
			break;
		case EArt::Swift:
			U.bMoved = false;
			break;
		case EArt::Mend:
			for (FUnit& X : Units)
			{
				const int32 Amount = Near(X) ? FMath::Min(Art.Amount, X.Stats.MaxHP - X.HP) : 0;
				if (Amount > 0)
				{
					X.HP += Amount;
					FBattleEvent& H = Out.AddDefaulted_GetRef();
					H.Type = EEvent::Heal;
					H.Unit = Id;
					H.Target = X.Id;
					H.Amount = Amount;
				}
			}
			break;
		case EArt::Pin:
			Units[Target].bPinned = true;
			break;
		case EArt::Shove:
		{
			Slide(Target, Units[Target].Pos - U.Pos, Art.Amount, Out);
			CheckOutcome(Out);
			break;
		}
		case EArt::Riddle:
			for (FUnit& X : Units)
			{
				X.bPinned |= X.IsActive() && U.IsHostileTo(X) && Distance(X.Pos, U.Pos) <= Art.Range;
			}
			break;
		case EArt::Cure:
		{
			FUnit& X = Units[Target];
			FBattleEvent& H = Out.AddDefaulted_GetRef();
			H.Type = EEvent::Heal;
			H.Unit = Id;
			H.Target = Target;
			H.Amount = X.Stats.MaxHP - X.HP;
			X.HP = X.Stats.MaxHP;
			X.bPinned = false;
			break;
		}
		case EArt::Parley:
			Retreat(Units[Target], Out);
			break;
		case EArt::Lure:
		{
			FBattleEvent& M = Out.AddDefaulted_GetRef();
			M.Type = EEvent::Move;
			M.Unit = Target;
			M.Path = { LureTile(U, Units[Target]) };
			Units[Target].Pos = M.Path.Last();
			break;
		}
		case EArt::Hush:
		{
			const FTollEvent* Next = NextToll();
			Tolls[static_cast<int32>(Next - Tolls.GetData())].Round += Art.Amount;
			break;
		}
		case EArt::Encore:
			Units[Target].bMoved = Units[Target].bActed = false;
			break;
		case EArt::Offbeat:
			Units[Target].bOffbeat = true;
			break;
		case EArt::Flood:
			for (const FIntPoint& P : FloodedBy(Units[Target].Pos))
			{
				FloodTile(P);
			}
			Out.AddDefaulted_GetRef().Type = EEvent::TilesChanged;
			break;
		case EArt::Expose:
			Units[Target].Braced -= Art.Amount;
			break;
		case EArt::Swap:
			Swap(U.Pos, Units[Target].Pos);
			U.Braced = FMath::Max(U.Braced, Art.Amount);
			for (const int32 Who : { Id, Target })
			{
				FBattleEvent& M = Out.AddDefaulted_GetRef();
				M.Type = EEvent::Move;
				M.Unit = Who;
				M.Path = { Units[Who].Pos };
			}
			break;
		default:
			break;
		}
		return true;
	}

	void FBattle::ReadyArt(int32 Id, TArray<FBattleEvent>& Out)
	{
		FUnit& U = Units[Id];
		constexpr int32 Near = 5;
		if (U.Team != ETeam::Enemy || !U.bLeader || !U.IsActive() || U.Art.Kind == EArt::None || U.bArtUsed || U.bArtReady
			|| (U.HP >= U.Stats.MaxHP && !Units.ContainsByPredicate([&U](const FUnit& X) { return X.IsActive() && U.IsHostileTo(X) && Distance(X.Pos, U.Pos) <= Near; })))
		{
			return;
		}
		U.bArtReady = true;
		FBattleEvent& E = Out.AddDefaulted_GetRef();
		E.Type = EEvent::ArtReady;
		E.Unit = Id;
		E.Text = U.Art.Name;
	}

	void FBattle::UseReadyArt(int32 Id, TArray<FBattleEvent>& Out)
	{
		const FUnit& U = Units[Id];
		if (!U.bArtReady || !CanUseArt(Id))
		{
			return;
		}
		int32 Target = INDEX_NONE;
		if (U.Art.NeedsTarget())
		{
			// Whoever matters most to the company, or else whoever is nearest.
			int32 Best = MIN_int32;
			for (const int32 Hero : ArtTargets(Id))
			{
				const FUnit& X = Units[Hero];
				const int32 Worth = (X.bLeader || X.Weapon.bHeals || X.bInGoal ? 10 : 0) - Distance(X.Pos, U.Pos);
				if (Worth > Best)
				{
					Best = Worth;
					Target = Hero;
				}
			}
		}
		else if (!Units.ContainsByPredicate([&U, this](const FUnit& X) { return X.IsActive() && U.IsHostileTo(X) && Distance(X.Pos, U.Pos) <= MoveOf(U) + U.Weapon.MaxRange; }))
		{
			return; // nobody is there to feel it, so it can wait
		}
		UseArt(Id, Target, Out);
	}
}
