#include "BattleGrid.h"

namespace FiveBells
{
	const FTerrainInfo& TerrainInfo(ETerrain Terrain)
	{
		// Order matches ETerrain.
		static const FTerrainInfo Table[] = {
			//  name                  foot mounted avoid guard heal
			{ TEXT("Plain"),            1,   1,     0,    0,   0 },
			{ TEXT("Road"),             1,   1,     0,    0,   0 },
			{ TEXT("Bridge"),           1,   1,     0,    0,   0 },
			{ TEXT("Forest"),           2,   3,    20,    1,   0 },
			{ TEXT("Hill"),             2,   3,    10,    2,   0 },
			{ TEXT("Shallows"),         3,   4,   -10,    0,   0 },
			{ TEXT("Shrine"),           1,   1,    10,    1,   5 },
			{ TEXT("Grave"),            1,   1,     0,    0,   0 },
			{ TEXT("Wall"),             0,   0,     0,    0,   0 },
			{ TEXT("Deep water"),       0,   0,     0,    0,   0 },
			{ TEXT("Tall reeds"),       2,   2,     0,    0,   0 },
			{ TEXT("Ice"),              1,   1,   -10,    0,   0 },
			{ TEXT("Watchtower"),       2,   0,    10,    1,   0 },
		};
		return Table[static_cast<int32>(Terrain)];
	}

	const TCHAR* TerrainNote(ETerrain Terrain)
	{
		switch (Terrain)
		{
		case ETerrain::Reeds: return TEXT(" Whoever stands here can only be struck from the next tile.");
		case ETerrain::Ice:   return TEXT(" Whoever is struck here from the next tile, or shoved onto it, slides until something stops them. Falling into deep water costs half of their health.");
		case ETerrain::Tower: return TEXT(" Bows and rituals reach one tile further from up here.");
		default:              return TEXT("");
		}
	}

	const TCHAR* StanceName(EStance Stance)
	{
		switch (Stance)
		{
		case EStance::Stone: return TEXT("Stone");
		case EStance::Wind:  return TEXT("Wind");
		default:             return TEXT("Tide");
		}
	}

	int32 StanceEdge(EStance A, EStance B)
	{
		if (A == B)
		{
			return 0;
		}
		// Each stance beats the next one in enum order.
		return (static_cast<int32>(A) + 1) % 3 == static_cast<int32>(B) ? 1 : -1;
	}

	EStance StanceBeating(EStance S)
	{
		return static_cast<EStance>((static_cast<int32>(S) + 2) % 3);
	}

	const TCHAR* TollName(EToll Toll)
	{
		switch (Toll)
		{
		case EToll::RisingTide:     return TEXT("Rising Tide");
		case EToll::GraveFog:       return TEXT("Grave Fog");
		case EToll::RestlessRising: return TEXT("Restless Rising");
		case EToll::Turning:        return TEXT("Turning");
		default:                    return TEXT("Deep Ring");
		}
	}

	const TCHAR* TollText(EToll Toll)
	{
		switch (Toll)
		{
		case EToll::RisingTide:     return TEXT("Marked tiles flood for 3 rounds.");
		case EToll::GraveFog:       return TEXT("Ranged attacks have -25 hit for 3 rounds.");
		case EToll::RestlessRising: return TEXT("The dead climb from the marked graves and attack everyone.");
		case EToll::Turning:        return TEXT("Every stance changes to the one that beat it.");
		default:                    return TEXT("This round: -2 move, and +3 defence for units that hold still.");
		}
	}

	bool FGrid::Strikes(const FWeapon& Weapon, FIntPoint From, FIntPoint To) const
	{
		const int32 Range = Distance(From, To);
		if (Range > 1 && At(To) == ETerrain::Reeds)
		{
			return false;
		}
		return Weapon.Reaches(Range) || (Weapon.MaxRange > 1 && Range == Weapon.MaxRange + 1 && At(From) == ETerrain::Tower);
	}

	FReach FGrid::Search(const FUnit& Mover, const TArray<FUnit>& Units, int32 Budget) const
	{
		FReach Out;
		Out.Cost.Init(INDEX_NONE, Tiles.Num());
		Out.Parent.Init(INDEX_NONE, Tiles.Num());

		TArray<bool> Blocked;
		Blocked.Init(false, Tiles.Num());
		for (const FUnit& Other : Units)
		{
			if (Other.IsActive() && Other.IsHostileTo(Mover))
			{
				Blocked[Index(Other.Pos)] = true;
			}
		}

		// Boards are a few hundred tiles, so a linear scan for the nearest open tile is fast enough.
		TArray<bool> Closed;
		Closed.Init(false, Tiles.Num());
		Out.Cost[Index(Mover.Pos)] = 0;
		static const FIntPoint Steps[] = { { 0, -1 }, { -1, 0 }, { 1, 0 }, { 0, 1 } };

		for (;;)
		{
			int32 Best = INDEX_NONE;
			for (int32 I = 0; I < Tiles.Num(); ++I)
			{
				if (!Closed[I] && Out.Cost[I] != INDEX_NONE && (Best == INDEX_NONE || Out.Cost[I] < Out.Cost[Best]))
				{
					Best = I;
				}
			}
			if (Best == INDEX_NONE)
			{
				return Out;
			}
			Closed[Best] = true;

			for (const FIntPoint& Step : Steps)
			{
				const FIntPoint Next = Point(Best) + Step;
				if (!Contains(Next) || Blocked[Index(Next)])
				{
					continue;
				}
				const FTerrainInfo& Info = TerrainInfo(At(Next));
				const bool bWades = Mover.bWader && At(Next) == ETerrain::Shallows;
				const int32 StepCost = bWades ? 1 : Mover.bMounted ? Info.MountedCost : Info.FootCost;
				const int32 Total = Out.Cost[Best] + StepCost;
				const int32 N = Index(Next);
				if (StepCost > 0 && Total <= Budget && (Out.Cost[N] == INDEX_NONE || Total < Out.Cost[N]))
				{
					Out.Cost[N] = Total;
					Out.Parent[N] = Best;
				}
			}
		}
	}

	TArray<FIntPoint> FGrid::PathTo(const FReach& Reach, FIntPoint Goal) const
	{
		TArray<FIntPoint> Path;
		if (!Contains(Goal) || Reach.Cost[Index(Goal)] == INDEX_NONE)
		{
			return Path;
		}
		for (int32 I = Index(Goal); Reach.Parent[I] != INDEX_NONE; I = Reach.Parent[I])
		{
			Path.Insert(Point(I), 0);
		}
		return Path;
	}
}
