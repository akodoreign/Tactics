#pragma once

#include "Battle.h"

namespace FiveBells
{
	struct FLine
	{
		FString Who;
		FString Text;
	};

	struct FChapter
	{
		FString Title;
		FString Objective;
		FString Hour; // of the day, for the light: dawn, noon, dusk, night, or nothing for a late afternoon
		FBattle Battle;
		TArray<FLine> Intro;
		TArray<FLine> Victory;
		TArray<FLine> Defeat;
		/** By stage of the goal, what is said as it begins. The first is always empty: that is what Intro is for. */
		TArray<TArray<FLine>> StageIntros;
		/** Heroes who did not fight here but are in the company once the chapter is won. */
		TArray<FUnit> Joins;
	};

	/**
	 * Builds a chapter from Units.json and a chapter file. Returns false with a readable reason in
	 * OutError if anything in the data is missing or wrong, so bad data never becomes a strange battle.
	 */
	FIVEBELLSCORE_API bool LoadChapter(const FString& UnitsJson, const FString& ChapterJson, int32 Seed, FChapter& Out, FString& OutError);
	/** Same, reading Content/Data. Name is a file name without extension, e.g. "Chapter01". */
	FIVEBELLSCORE_API bool LoadChapterFile(const FString& Name, int32 Seed, FChapter& Out, FString& OutError);
}
