#include "Campaign.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace FiveBells;

/** Whoever can be in the company has a face, and every foe has at least one of its kind. The pictures are made by Scripts\MakePortraits.ps1. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPortraitTest, "FiveBells.Data.EveryHeroHasAFace", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FPortraitTest::RunTest(const FString&)
{
	FCampaignData Data;
	FString Error;
	TestTrue(TEXT("The campaign loads"), LoadCampaignData(Data, Error));
	TSet<FString> Names = { TEXT("Chancellor Uzen") };
	TSet<FString> Kinds;
	for (const FString& Name : Data.Chapters)
	{
		FChapter Ch;
		TestTrue(Name, LoadChapterFile(Name, 1, Ch, Error));
		Kinds.Add(Ch.Battle.UnrestedTemplate.Key.ToString().ToLower());
		for (const TArray<FUnit>* Units : { &Ch.Battle.Units, &Ch.Joins })
		{
			for (const FUnit& U : *Units)
			{
				if (U.IsHero())
				{
					Names.Add(U.Name);
				}
				else if (U.Team == ETeam::Enemy && !Names.Contains(U.Name))
				{
					Kinds.Add(U.Key.ToString().ToLower());
				}
			}
		}
	}
	TestTrue(TEXT("There are heroes to look for"), Names.Num() >= 15);
	for (const FString& Name : Names)
	{
		// The same file name as PortraitOf uses.
		TestTrue(Name, FPaths::FileExists(FPaths::ProjectContentDir() / TEXT("Data/Portraits") / Name.ToLower().Replace(TEXT(" "), TEXT("_")) + TEXT(".png")));
	}
	TestTrue(TEXT("There are foes to look for"), Kinds.Num() >= 12);
	for (const FString& Kind : Kinds)
	{
		TestTrue(Kind, FPaths::FileExists(FPaths::ProjectContentDir() / TEXT("Data/Portraits") / Kind + TEXT(".png")));
	}
	return true;
}

#endif
