#pragma once

#include "CoreMinimal.h"

namespace FiveBells
{
	/** What the title screen calls this version. 1.0 is for when its owner has played it and is content. */
	inline constexpr const TCHAR* GameVersion = TEXT("0.9");

	/** One thing worth knowing: what it is, and how it works in a sentence or two. */
	struct FGuideEntry
	{
		FString What;
		FString How;
	};

	struct FGuidePage
	{
		FString Title;
		TArray<FGuideEntry> Entries;
	};

	/** The rules, to look things up in. Whatever the rules say in a table of their own is taken from there, so it cannot go stale. */
	FIVEBELLSCORE_API TArray<FGuidePage> GuidePages();
}
