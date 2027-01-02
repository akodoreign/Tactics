#pragma once

#include "BattleTypes.h"

namespace FiveBells
{
	/** Result of a movement search from one unit's tile. */
	struct FReach
	{
		TArray<int32> Cost;   // per tile; INDEX_NONE = unreachable
		TArray<int32> Parent; // per tile; index of the previous tile
	};

	struct FIVEBELLSCORE_API FGrid
	{
		int32 Width = 0;
		int32 Height = 0;
		TArray<ETerrain> Tiles;

		bool Contains(FIntPoint P) const { return P.X >= 0 && P.Y >= 0 && P.X < Width && P.Y < Height; }
		int32 Index(FIntPoint P) const { return P.Y * Width + P.X; }
		FIntPoint Point(int32 I) const { return FIntPoint(I % Width, I / Width); }
		ETerrain At(FIntPoint P) const { return Tiles[Index(P)]; }

		/** Whether a blow struck at one tile lands on another. Reeds hide whoever stands in them from all but the next tile, and a tower lets bows and rituals reach one tile further. */
		bool Strikes(const FWeapon& Weapon, FIntPoint From, FIntPoint To) const;

		/**
		 * Cheapest cost to every tile within Budget. Foes block the way and friends can be passed through.
		 * Ties resolve by tile index, so the same state always gives the same paths.
		 */
		FReach Search(const FUnit& Mover, const TArray<FUnit>& Units, int32 Budget) const;

		/** Tiles from the mover's tile (exclusive) to Goal (inclusive); empty if unreachable. */
		TArray<FIntPoint> PathTo(const FReach& Reach, FIntPoint Goal) const;
	};
}
