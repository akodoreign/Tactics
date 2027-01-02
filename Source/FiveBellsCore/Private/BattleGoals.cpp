// Goals with more to them than a count: gates, captains who come back, and stages.
#include "Battle.h"

namespace FiveBells
{
	TArray<FString> HousesBound(const TArray<FUnit>& Company, const TArray<FBond>& Bonds)
	{
		TArray<FString> Houses;
		for (const FBond& Bond : Bonds)
		{
			if (Bond.Rank() >= 2 && Company.IsValidIndex(Bond.A) && Company.IsValidIndex(Bond.B) && Company[Bond.A].House != Company[Bond.B].House)
			{
				Houses.AddUnique(Company[Bond.A].House);
				Houses.AddUnique(Company[Bond.B].House);
			}
		}
		return Houses;
	}

	TArray<FString> FBattle::MetalsGiven(const TArray<FString>& Houses) const
	{
		TArray<FString> Bound = HousesBound(Units, Bonds);
		if (const FUnit* Founder = Units.FindByPredicate([](const FUnit& U) { return U.IsHero() && U.bLeader; }))
		{
			Bound.AddUnique(Founder->House);
		}
		return Houses.FilterByPredicate([&Bound](const FString& House) { return Bound.Contains(House); });
	}

	bool FBattle::FloodTile(FIntPoint P)
	{
		const int32 I = Grid.Index(P);
		const ETerrain Was = Grid.Tiles[I];
		if (Was == ETerrain::DeepWater || Was == ETerrain::Wall)
		{
			return false;
		}
		Floods.Add({ Round + 2, I, Was });
		Grid.Tiles[I] = Was == ETerrain::Shallows ? ETerrain::DeepWater : ETerrain::Shallows;
		return true;
	}

	TArray<FIntPoint> FBattle::FloodedBy(FIntPoint Middle) const
	{
		TArray<FIntPoint> Out;
		for (const FIntPoint& Step : { FIntPoint(0, 0), FIntPoint(0, -1), FIntPoint(-1, 0), FIntPoint(1, 0), FIntPoint(0, 1) })
		{
			const FIntPoint P = Middle + Step;
			const ETerrain Ground = Grid.Contains(P) ? Grid.At(P) : ETerrain::Wall;
			if (Ground != ETerrain::Wall && Ground != ETerrain::DeepWater && Ground != ETerrain::Shallows && Ground != ETerrain::Tower && Ground != ETerrain::Bridge)
			{
				Out.Add(P);
			}
		}
		return Out;
	}

	void FBattle::OpenGate(FIntPoint Gate, TArray<FBattleEvent>& Out)
	{
		const int32 Which = Goal.Tiles.Find(Gate);
		if (!Goal.Drains.IsValidIndex(Which) || Goal.Drains[Which].IsEmpty())
		{
			return;
		}
		for (const FIntPoint& P : Goal.Drains[Which])
		{
			const int32 Tile = Grid.Index(P);
			// A tide that is in just now goes out at once.
			const int32 Flood = Floods.IndexOfByPredicate([Tile](const FFlood& F) { return F.Tile == Tile; });
			if (Flood != INDEX_NONE)
			{
				Grid.Tiles[Tile] = Floods[Flood].Was;
				Floods.RemoveAt(Flood);
			}
			ETerrain& Ground = Grid.Tiles[Tile];
			Ground = Ground == ETerrain::DeepWater ? ETerrain::Shallows : Ground == ETerrain::Shallows ? ETerrain::Plain : Ground;
		}
		Out.AddDefaulted_GetRef().Type = EEvent::TilesChanged;
	}

	int32 FBattle::Stopped() const
	{
		int32 Count = 0;
		for (const FUnit& U : Units)
		{
			Count += U.bInGoal && U.bRetreated ? 1 : 0;
		}
		return Count;
	}

	int32 FBattle::TilesHeld() const
	{
		int32 Count = 0;
		for (const FUnit& U : Units)
		{
			Count += U.IsHero() && U.IsActive() && Goal.Tiles.Contains(U.Pos) ? 1 : 0;
		}
		return Count;
	}

	bool FBattle::IsCourier(const FUnit& U) const
	{
		return Goal.Type == EGoal::Intercept && U.bInGoal && U.Team == ETeam::Enemy;
	}

	void FBattle::RunCourier(int32 Id, TArray<FBattleEvent>& Out)
	{
		FUnit& U = Units[Id];
		int32 Cost = INDEX_NONE;
		const FIntPoint To = U.Mode == EMode::Charge ? StepToward(U, [this](FIntPoint P) { return Goal.Tiles.Contains(P); }, Cost) : U.Pos;
		if (To != U.Pos)
		{
			Walk(U, ReachOf(Id), To, Out);
		}
		if (Goal.Tiles.Contains(U.Pos))
		{
			U.bArrived = true;
			FBattleEvent& E = Out.AddDefaulted_GetRef();
			E.Type = EEvent::Arrive;
			E.Unit = Id;
			CheckOutcome(Out);
			return;
		}
		// Whoever stands next to them gets a blow in passing.
		const FUnit* Beside = Units.FindByPredicate([&](const FUnit& X) { return X.IsActive() && U.IsHostileTo(X) && Grid.Strikes(U.Weapon, U.Pos, X.Pos); });
		if (!Beside || !Attack(Id, Beside->Id, U.Stance, Out))
		{
			Wait(Id);
		}
	}

	bool FBattle::BringAlong(FName Key)
	{
		const FUnit* Who = Reserve.FindByPredicate([Key](const FUnit& U) { return U.Key == Key; });
		const FUnit* First = Units.FindByPredicate([](const FUnit& U) { return U.IsHero() && U.IsActive(); });
		const int32 Tile = Who && First ? FreeTileNear(First->Pos) : INDEX_NONE;
		if (Tile == INDEX_NONE || Units.ContainsByPredicate([Key](const FUnit& U) { return U.Key == Key; }))
		{
			return false;
		}
		FUnit New = *Who;
		New.Id = Units.Num();
		New.Pos = New.Post = Grid.Point(Tile);
		Units.Add(New);
		return true;
	}

	int32 FBattle::FreeTileNear(FIntPoint P) const
	{
		int32 Best = INDEX_NONE;
		for (int32 I = 0; I < Grid.Tiles.Num(); ++I)
		{
			const FIntPoint At = Grid.Point(I);
			if (TerrainInfo(Grid.Tiles[I]).FootCost > 0 && !UnitAt(At) && (Best == INDEX_NONE || Distance(At, P) < Distance(Grid.Point(Best), P)))
			{
				Best = I;
			}
		}
		return Best;
	}

	void FBattle::Enter(FUnit& U, bool bBack, TArray<FBattleEvent>& Out)
	{
		const int32 Tile = FreeTileNear(U.Post);
		if (Tile == INDEX_NONE)
		{
			return; // no room on the whole board
		}
		U.Pos = Grid.Point(Tile);
		U.bWaiting = U.bRetreated = false;
		U.bMoved = U.bCarrying = U.bCarryNext = false;
		U.bActed = true; // until the next enemy phase begins
		U.ResolvePhases = U.Braced = U.Keen = 0;
		U.bPinned = U.bArtReady = false;
		if (bBack)
		{
			U.HP = FMath::Max(1, U.Stats.MaxHP / 2);
			U.bReturned = true;
		}
		FBattleEvent& E = Out.AddDefaulted_GetRef();
		E.Type = EEvent::Enter;
		E.Unit = U.Id;
		E.Amount = bBack ? 1 : 0;
	}

	void FBattle::LetIn(TArray<FBattleEvent>& Out)
	{
		for (FUnit& U : Units)
		{
			if (U.bWaiting && U.ArriveStage <= Stage && U.ArriveRound <= Round)
			{
				Enter(U, false, Out);
			}
		}
	}

	int32 FBattle::NextArrival() const
	{
		int32 Next = 0;
		for (const FUnit& U : Units)
		{
			Next = U.bWaiting && U.ArriveStage <= Stage && U.ArriveRound > Round && (Next == 0 || U.ArriveRound < Next) ? U.ArriveRound : Next;
		}
		return Next;
	}

	void FBattle::BringBack(TArray<FBattleEvent>& Out)
	{
		FirstOut = 0;
		for (FUnit& U : Units)
		{
			if (U.Team == ETeam::Enemy && U.bLeader && U.bRetreated)
			{
				Enter(U, true, Out);
			}
		}
	}

	void FBattle::NextStage(TArray<FBattleEvent>& Out)
	{
		Goal = Later[0];
		Later.RemoveAt(0);
		++Stage;
		FirstOut = 0;
		Lit.Reset();
		for (FUnit& U : Units)
		{
			U.bInGoal = false;
		}
		FBattleEvent& E = Out.AddDefaulted_GetRef();
		E.Type = EEvent::Stage;
		E.Amount = Stage;
		E.Text = Goal.Objective;

		if (Goal.Metals.Num() > 0)
		{
			const int32 Given = MetalsGiven(Goal.Metals).Num();
			FBattleEvent& M = Out.AddDefaulted_GetRef();
			M.Type = EEvent::Metals;
			M.Amount = Given;
			M.Text = FString::Printf(TEXT("%d of %d metals"), Given, Goal.Metals.Num());
			for (FUnit& U : Units)
			{
				const int32 Amount = U.IsHero() && U.IsActive() ? FMath::Min(Given * MetalHeal, U.Stats.MaxHP - U.HP) : 0;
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
			if (Given == Goal.Metals.Num())
			{
				Tolls.RemoveAll([this](const FTollEvent& Toll) { return Toll.Round > Round; }); // the cracked bell is answered
			}
		}
		LetIn(Out);
	}
}
