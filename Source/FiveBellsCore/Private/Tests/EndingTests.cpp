#include "Campaign.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace FiveBells;

#define FB_ENDING_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, "FiveBells.Campaign." Name, EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

namespace
{
	/** Kanae against a captain, with whatever else the chapter should say. */
	bool Load(const FString& Extra, FChapter& Out, FString& Error)
	{
		FString Units;
		FFileHelper::LoadFileToString(Units, *(FPaths::ProjectContentDir() / TEXT("Data/Units.json")));
		return LoadChapter(Units, TEXT("{\"title\":\"T\",\"map\":[\"....\"],\"heroes\":[{\"unit\":\"sayo\",\"at\":[0,0]}],\"foes\":[{\"unit\":\"kanbei\",\"at\":[3,0],\"leader\":true}]")
			+ Extra + TEXT("}"), 1, Out, Error);
	}

	void AddHero(FCampaign& C, const TCHAR* Key)
	{
		C.Heroes.AddDefaulted_GetRef().Key = Key;
	}
}

FB_ENDING_TEST(FJoinsTest, "Joins")
bool FJoinsTest::RunTest(const FString&)
{
	FChapter Ch;
	FString Error;
	// Someone may fight against the company and then join it.
	TestTrue(TEXT("Joins load"), Load(TEXT(",\"joins\":[{\"unit\":\"kanbei\",\"level\":4}]"), Ch, Error));
	TestEqual(TEXT("No error"), Error, FString());
	if (Ch.Joins.Num() != 1)
	{
		AddError(TEXT("Expected one hero to join"));
		return false;
	}
	FCampaign C;
	TestFalse(TEXT("Nobody joins an unfinished battle"), C.CompleteChapter(TEXT("One"), Ch.Battle, Ch.Joins) || C.Hero(TEXT("kanbei")));
	Ch.Battle.Outcome = EOutcome::Defeat;
	TestFalse(TEXT("or a lost one"), C.CompleteChapter(TEXT("One"), Ch.Battle, Ch.Joins) || C.Hero(TEXT("kanbei")));
	Ch.Battle.Outcome = EOutcome::Victory;
	TestTrue(TEXT("A win is banked"), C.CompleteChapter(TEXT("One"), Ch.Battle, Ch.Joins));
	const FHeroRecord* New = C.Hero(TEXT("kanbei"));
	TestTrue(TEXT("The new hero is in the company at that level, unhurt"), New && New->Level == 4 && New->XP == 0 && !New->bBruised);
	TestEqual(TEXT("beside the one who fought"), C.Heroes.Num(), 2);
	TestTrue(TEXT("and can train at this camp"), C.CanTrain(TEXT("kanbei")));

	FCampaign Back;
	bool bNewer = false;
	TestTrue(TEXT("The save keeps them"), CampaignFromJson(CampaignToJson(C), Back, bNewer) && Back.Hero(TEXT("kanbei")));
	Back.Heroes.Last().Level = 7;
	Back.CompleteChapter(TEXT("Two"), Ch.Battle, Ch.Joins);
	TestTrue(TEXT("Joining again changes nothing"), Back.Heroes.Num() == 2 && Back.Hero(TEXT("kanbei"))->Level == 7);

	TestFalse(TEXT("A stranger cannot join"), Load(TEXT(",\"joins\":[{\"unit\":\"nobody\"}]"), Ch, Error));
	TestTrue(TEXT("and the reason names them"), Error.Contains(TEXT("nobody")));
	TestFalse(TEXT("Nor someone already fighting for the company"), Load(TEXT(",\"joins\":[{\"unit\":\"sayo\"}]"), Ch, Error));
	TestFalse(TEXT("Nor the same hero twice"), Load(TEXT(",\"joins\":[{\"unit\":\"kanbei\"},{\"unit\":\"kanbei\"}]"), Ch, Error));
	return true;
}

FB_ENDING_TEST(FMetalsTest, "Metals")
bool FMetalsTest::RunTest(const FString&)
{
	FCampaign C;
	for (const TCHAR* Key : { TEXT("sayo"), TEXT("gorou"), TEXT("nagi"), TEXT("fumi"), TEXT("kanbei") })
	{
		AddHero(C, Key);
	}
	C.Bonds = {
		{ TEXT("nagi"), TEXT("fumi"), 25, 0, false },      // rank 2 across houses: both give
		{ TEXT("gorou"), TEXT("kanbei"), 45, 0, false },   // the same house
		{ TEXT("sayo"), TEXT("gorou"), 24, 0, false },     // one short of rank 2
		{ TEXT("kanbei"), TEXT("removed"), 45, 0, false }, // a hero this version does not know
	};
	FEnding Ending;
	Ending.Title = TEXT("Title");
	Ending.Last = TEXT("Last");
	Ending.Metals = { { TEXT("Arai"), TEXT("bronze"), TEXT("") }, { TEXT("Ishigane"), TEXT("iron"), TEXT("no iron") },
		{ TEXT("Shiomi"), TEXT("tin"), TEXT("no tin") }, { TEXT("Tomoshibi"), TEXT("brass"), TEXT("no brass") }, { TEXT("Nobori"), TEXT("steel"), TEXT("no steel") } };
	for (const TCHAR* Key : { TEXT("sayo"), TEXT("gorou"), TEXT("orie"), TEXT("nagi"), TEXT("fumi"), TEXT("kanbei") })
	{
		Ending.Epilogues.Add({ Key, FString(Key) + TEXT(" goes home") });
	}

	TArray<FUnit> Roster;
	FString Error;
	TestTrue(TEXT("Roster"), LoadRoster(C, Roster, Error));
	TArray<FEndingPage> Pages = EndingPages(C, Ending, Roster);
	if (Pages.Num() != 3)
	{
		AddError(FString::Printf(TEXT("Expected 3 pages, not %d"), Pages.Num()));
		return false;
	}
	TestEqual(TEXT("Only houses bound to another give metal"), FString::Join(Pages[0].Lines, TEXT(",")), FString(TEXT("bronze,no iron,tin,brass,no steel")));
	TestEqual(TEXT("Everyone in the company has an epilogue"), Pages[1].Lines.Num(), 5);
	TestFalse(TEXT("and nobody else has"), Pages[1].Lines.Contains(TEXT("orie goes home")));
	TestTrue(TEXT("The last line comes last"), Pages[2].Heading == TEXT("Title") && Pages[2].Lines == TArray<FString>{ TEXT("Last") });

	C.Bonds[2].Points = 25;
	AddHero(C, TEXT("orie"));
	LoadRoster(C, Roster, Error);
	Pages = EndingPages(C, Ending, Roster);
	TestEqual(TEXT("One more point brings the iron"), Pages[0].Lines[1], FString(TEXT("iron")));
	TestEqual(TEXT("A sixth epilogue needs a second page"), Pages.Num(), 4);

	Ending.Together = { { TEXT("gorou"), TEXT("sayo"), TEXT("close") }, { TEXT("sayo"), TEXT("orie"), TEXT("not close") }, { TEXT("sayo"), TEXT("removed"), TEXT("gone") } };
	Pages = EndingPages(C, Ending, Roster);
	TestTrue(TEXT("Only a pair who grew close has a line together, whoever is named first"), Pages.Num() == 5 && Pages[3].Heading == TEXT("Together") && Pages[3].Lines == TArray<FString>{ TEXT("close") });
	return true;
}

FB_ENDING_TEST(FPartsTest, "Parts")
bool FPartsTest::RunTest(const FString&)
{
	const auto Read = [](const TCHAR* PartAfter, FCampaignData& Data, FString& Error)
	{
		const TCHAR* Scene = TEXT("\"title\":\"T\",\"lines\":[{\"who\":\"X\",\"text\":\"Y\"}],\"last\":\"L\"}");
		return ReadCampaignData(FString::Printf(TEXT("{\"chapters\":[\"A\",\"B\"],\"parts\":[{\"after\":\"%s\",%s],\"ending\":{\"after\":\"B\",%s}"), PartAfter, Scene, Scene), Data, Error);
	};
	FCampaignData Data;
	FString Error;
	TestTrue(TEXT("A part may close before the end"), Read(TEXT("A"), Data, Error));
	TestTrue(TEXT("It is found by its chapter, and only by that"), Data.PartAfter(TEXT("A")) && !Data.PartAfter(TEXT("B")));
	FCampaign C;
	C.Completed = { TEXT("A") };
	TestTrue(TEXT("and the story goes on"), !C.HasEnded(Data) && C.NextChapter(Data) == TEXT("B"));
	TestEqual(TEXT("Without metals there is only its last page"), EndingPages(C, *Data.PartAfter(TEXT("A")), {}).Num(), 1);
	TestFalse(TEXT("A part cannot close with the last chapter"), Read(TEXT("B"), Data, Error));
	return true;
}

FB_ENDING_TEST(FEndingTest, "Ending")
bool FEndingTest::RunTest(const FString&)
{
	FCampaignData Data;
	FString Error;
	if (!LoadCampaignData(Data, Error))
	{
		AddError(Error);
		return false;
	}
	FCampaign C;
	TestFalse(TEXT("A new game has not ended"), C.HasEnded(Data));
	C.Completed = Data.Chapters;
	C.Completed.Remove(Data.Ending.After);
	TestFalse(TEXT("nor has one that waits for the last chapter"), C.HasEnded(Data));
	C.Completed.Add(Data.Ending.After);
	TestTrue(TEXT("Winning the last chapter ends the story"), C.HasEnded(Data));
	FCampaign Back;
	bool bNewer = false;
	TestTrue(TEXT("and the save remembers"), CampaignFromJson(CampaignToJson(C), Back, bNewer) && Back.HasEnded(Data));

	if (!TestEqual(TEXT("One part closes before the end"), Data.Parts.Num(), 1))
	{
		return false;
	}
	int32 Always = 0;
	for (const FMetal& Metal : Data.Parts[0].Metals)
	{
		Always += Metal.Kept.IsEmpty() ? 1 : 0;
	}
	TestEqual(TEXT("Seven metals"), Data.Parts[0].Metals.Num(), 7);
	TestEqual(TEXT("of which one is certain"), Always, 1);
	for (int32 I = 0; I < Data.Ending.Epilogues.Num(); ++I)
	{
		for (int32 J = 0; J < I; ++J)
		{
			TestNotEqual(TEXT("One epilogue each"), Data.Ending.Epilogues[I].Who, Data.Ending.Epilogues[J].Who);
		}
	}

	TestTrue(TEXT("Many pairs have a line"), Data.Ending.Together.Num() >= 30);
	for (const FTogether& Two : Data.Ending.Together)
	{
		TestTrue(Two.A + TEXT(" and ") + Two.B + TEXT(" can talk at camp"), Data.Talks.ContainsByPredicate([&Two](const FTalk& T) { return (T.A == Two.A && T.B == Two.B) || (T.A == Two.B && T.B == Two.A); }));
	}

	const TCHAR* Whole = TEXT("{\"chapters\":[\"A\",\"B\"],\"ending\":{\"after\":\"B\",\"title\":\"T\",\"last\":\"L\",\"lines\":[{\"who\":\"X\",\"text\":\"?\"}]}}");
	TestTrue(TEXT("A small ending reads"), ReadCampaignData(Whole, Data, Error));
	TestFalse(TEXT("One in the middle of the story is refused"), ReadCampaignData(FString(Whole).Replace(TEXT("\"after\":\"B\""), TEXT("\"after\":\"A\"")), Data, Error));
	TestFalse(TEXT("So is one without a last line"), ReadCampaignData(FString(Whole).Replace(TEXT("\"last\":\"L\","), TEXT("")), Data, Error));
	TestTrue(TEXT("No ending at all is fine"), ReadCampaignData(TEXT("{\"chapters\":[\"A\"]}"), Data, Error));
	C.Completed = { TEXT("A"), TEXT("") };
	TestFalse(TEXT("and never plays"), C.HasEnded(Data));
	return true;
}

#endif
