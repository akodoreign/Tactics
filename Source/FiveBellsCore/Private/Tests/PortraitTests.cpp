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
	TSet<FString> Kinds, Bodies;
	for (const FString& Name : Data.Road())
	{
		FChapter Ch;
		TestTrue(Name, LoadChapterFile(Name, 1, Ch, Error));
		Kinds.Add(Ch.Battle.UnrestedTemplate.Key.ToString().ToLower());
		for (const TArray<FUnit>* Units : { &Ch.Battle.Units, &Ch.Joins })
		{
			for (const FUnit& U : *Units)
			{
				if (U.Move > 0 && U.Role != TEXT("Boat") && !U.bAlly)
				{
					Bodies.Add(U.Key.ToString().ToLower());
				}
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
		TestTrue(Name + TEXT(" has a map of loose hair"), FPaths::FileExists(FPaths::ProjectContentDir() / TEXT("Data/Portraits") / Name.ToLower().Replace(TEXT(" "), TEXT("_")) + TEXT("_loose.png")));
		TestTrue(Name + TEXT(" has guides for that hair"), FPaths::FileExists(FPaths::ProjectContentDir() / TEXT("Data/Portraits") / Name.ToLower().Replace(TEXT(" "), TEXT("_")) + TEXT("_hair.json")));
		for (const TCHAR* Sheet : { TEXT("_bare.png"), TEXT("_front.png"), TEXT("_back.png") })
		{
			TestTrue(Name + Sheet, FPaths::FileExists(FPaths::ProjectContentDir() / TEXT("Data/Portraits") / Name.ToLower().Replace(TEXT(" "), TEXT("_")) + Sheet));
		}
		TestTrue(Name + TEXT(" can blink"), FPaths::FileExists(FPaths::ProjectContentDir() / TEXT("Data/Portraits") / Name.ToLower().Replace(TEXT(" "), TEXT("_")) + TEXT("_blink.png")));
	}
	TestTrue(TEXT("There are foes to look for"), Kinds.Num() >= 12);
	TestTrue(TEXT("and people to stand on the board"), Bodies.Num() >= 28);
	for (const FString& Body : Bodies)
	{
		// Made by Scripts\MakeFigures.ps1.
		for (const TCHAR* Kind : { TEXT(".fig"), TEXT(".png") })
		{
			TestTrue(Body + Kind, FPaths::FileExists(FPaths::ProjectContentDir() / TEXT("Data/Figures") / Body + Kind));
		}
		// Every point must lie somewhere near the person: "FIG1", two counts, then three floats a point.
		TArray<uint8> Bytes;
		FFileHelper::LoadFileToArray(Bytes, *(FPaths::ProjectContentDir() / TEXT("Data/Figures") / Body + TEXT(".fig")));
		int32 Points = 0;
		if (Bytes.Num() >= 12)
		{
			FMemory::Memcpy(&Points, &Bytes[4], 4);
		}
		if (!TestTrue(Body + TEXT(" has points"), Points > 1000 && Points < 100000 && Bytes.Num() > 12 + Points * 12))
		{
			continue;
		}
		int32 Lost = 0;
		for (int32 I = 0; I < Points * 3; ++I)
		{
			float At;
			FMemory::Memcpy(&At, &Bytes[12 + I * 4], 4);
			Lost += !(FMath::Abs(At) < 200.f); // true for a point that is not a number as well
		}
		TestEqual(Body + TEXT(" has no lost points"), Lost, 0);
	}
	for (const FString& Kind : Kinds)
	{
		TestTrue(Kind, FPaths::FileExists(FPaths::ProjectContentDir() / TEXT("Data/Portraits") / Kind + TEXT(".png")));
		TestTrue(Kind + TEXT(" can blink"), FPaths::FileExists(FPaths::ProjectContentDir() / TEXT("Data/Portraits") / Kind + TEXT("_blink.png")));
	}
	return true;
}

#endif
