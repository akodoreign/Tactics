#pragma once

#include "Battle.h"

/** Where a gamepad's cursor goes. The presentation asks; nothing here changes a battle. */
namespace FiveBells
{
	/** One tile over, stopping at the edge of the board. */
	FIVEBELLSCORE_API FIntPoint StepTile(const FGrid& Grid, FIntPoint From, FIntPoint Direction);
	/**
	 * The next hero who can still act, in either direction round the company. Counts from the unit standing
	 * on From, or from the start of the company if nobody is there. INDEX_NONE when no hero is ready.
	 */
	FIVEBELLSCORE_API int32 NextReadyHero(const FBattle& Battle, FIntPoint From, int32 Direction);
	/** Moves through a list of buttons, past the disabled ones and round the ends. A zero Direction finds the nearest usable one. */
	FIVEBELLSCORE_API int32 StepChoice(const TArray<bool>& Usable, int32 From, int32 Direction);
}
