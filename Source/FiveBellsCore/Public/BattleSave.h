#pragma once

#include "Campaign.h"

namespace FiveBells
{
	/**
	 * A battle left in the middle: the whole state, its luck included, and the states a rewind could still go back to.
	 * It lies in a file of its own beside the campaign's save, and is only good together with that one.
	 */
	struct FBattleSave
	{
		FString Chapter;
		FBattle Battle;
		TArray<FBattle> History; // the state before each hero action, the latest last; no more than can still be rewound
		int32 RewindsLeft = 0;
		int32 StageShown = 1;    // the last stage of the goal whose opening words have been read
	};

	FIVEBELLSCORE_API TArray<uint8> BattleToBytes(const FBattleSave& Save, const FCampaign& Campaign);
	/** False, and Out as it was, for anything damaged, from another version of the game or from another campaign. */
	FIVEBELLSCORE_API bool BattleFromBytes(const TArray<uint8>& Bytes, const FCampaign& Campaign, FBattleSave& Out);
	/** Replaces the file at once, so a crash leaves the older one or the newer one. */
	FIVEBELLSCORE_API bool WriteBattle(const FString& Path, const FBattleSave& Save, const FCampaign& Campaign);
	/** A battle that cannot be read is no disaster: its chapter starts again. */
	FIVEBELLSCORE_API bool ReadBattle(const FString& Path, const FCampaign& Campaign, FBattleSave& Out);
	FIVEBELLSCORE_API void ForgetBattle(const FString& Path);
}
