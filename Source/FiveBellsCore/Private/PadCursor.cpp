#include "PadCursor.h"

namespace FiveBells
{
	FIntPoint StepTile(const FGrid& Grid, FIntPoint From, FIntPoint Direction)
	{
		return FIntPoint(FMath::Clamp(From.X + Direction.X, 0, Grid.Width - 1), FMath::Clamp(From.Y + Direction.Y, 0, Grid.Height - 1));
	}

	int32 NextReadyHero(const FBattle& Battle, FIntPoint From, int32 Direction)
	{
		const int32 Num = Battle.Units.Num();
		const int32 Way = Direction < 0 ? -1 : 1;
		const FUnit* Here = Battle.UnitAt(From);
		// With nobody there, one step either way lands on the first or the last unit.
		const int32 Start = Here ? Here->Id : Way > 0 ? -1 : Num;
		for (int32 I = 1; I <= Num; ++I)
		{
			const int32 Id = ((Start + Way * I) % Num + Num) % Num;
			if (Battle.Units[Id].Team == ETeam::Player && Battle.CanAct(Id))
			{
				return Id;
			}
		}
		return INDEX_NONE;
	}

	int32 StepChoice(const TArray<bool>& Usable, int32 From, int32 Direction)
	{
		const int32 Num = Usable.Num();
		if (Num == 0)
		{
			return INDEX_NONE;
		}
		From = FMath::Clamp(From, 0, Num - 1);
		if (Direction == 0)
		{
			for (int32 Away = 0; Away < Num; ++Away)
			{
				for (const int32 I : { From + Away, From - Away })
				{
					if (Usable.IsValidIndex(I) && Usable[I])
					{
						return I;
					}
				}
			}
			return INDEX_NONE;
		}
		const int32 Way = Direction < 0 ? -1 : 1;
		for (int32 I = 1; I <= Num; ++I)
		{
			const int32 At = ((From + Way * I) % Num + Num) % Num;
			if (Usable[At])
			{
				return At;
			}
		}
		return INDEX_NONE;
	}
}
