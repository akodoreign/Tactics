#include "Campaign.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace FiveBells;

#define FB_CAMPAIGN_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, "FiveBells.Campaign." Name, EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

namespace
{
	FChapter FirstChapter(FAutomationTestBase& Test)
	{
		FChapter Ch;
		FString Error;
		if (!LoadChapterFile(TEXT("Chapter01"), 1, Ch, Error))
		{
			Test.AddError(Error);
		}
		return Ch;
	}

	FCampaignData TwoChapters()
	{
		FCampaignData Data;
		Data.Chapters = { TEXT("One"), TEXT("Two") };
		Data.Talks = { { TEXT("sayo"), TEXT("gorou"), { { TEXT("x"), TEXT("first") } } }, { TEXT("gorou"), TEXT("sayo"), { { TEXT("x"), TEXT("second") } } },
			{ TEXT("sayo"), TEXT("nobody"), { { TEXT("x"), TEXT("never") } } } };
		return Data;
	}

	FHeroRecord Record(const TCHAR* Key, int32 Level = 1, int32 XP = 0, bool bBruised = false)
	{
		FHeroRecord H;
		H.Key = Key;
		H.Level = Level;
		H.XP = XP;
		H.bBruised = bBruised;
		return H;
	}

	FCampaign Camped(int32 Actions = 2)
	{
		FCampaign C;
		C.Completed = { TEXT("One") };
		C.Heroes = { Record(TEXT("sayo"), 3, 70), Record(TEXT("gorou"), 2, 10), Record(TEXT("fumi"), 2, 0, true) };
		C.Bonds = { { TEXT("sayo"), TEXT("gorou"), 16, 0, false } };
		C.bCamping = true;
		C.Actions = Actions;
		return C;
	}
}

FB_CAMPAIGN_TEST(FTravelerTest, "Travelers")
bool FTravelerTest::RunTest(const FString&)
{
	const FBattle Fresh = FirstChapter(*this).Battle;
	if (!TestTrue(TEXT("A chapter knows who could come along"), Fresh.Reserve.Num() > 0))
	{
		return false;
	}
	const FString Key = Fresh.Reserve[0].Key.ToString().ToLower();
	const int32 Before = Fresh.Units.Num();

	FCampaign C = Camped();
	TestFalse(TEXT("Nobody is asked who has not joined"), C.AskAlong(Key));
	TestFalse(TEXT("and heroes need no asking"), C.AskAlong(TEXT("gorou")));
	FBattle B = Fresh;
	C.Prepare(B);
	TestTrue(TEXT("Without a Traveler a chapter is as written"), B.Units.Num() == Before && B.Reserve.IsEmpty());

	B = Fresh;
	B.Outcome = EOutcome::Victory;
	TestTrue(TEXT("A Traveler joins"), C.CompleteChapter(TEXT("Two"), B, { Fresh.Reserve[0] }) && C.Hero(Key) && C.Hero(Key)->bTraveler);
	TestTrue(TEXT("and is asked along"), C.Companion == Key || C.AskAlong(Key));
	FCampaign Back;
	bool bNewer = false;
	TestTrue(TEXT("A save keeps it"), CampaignFromJson(CampaignToJson(C), Back, bNewer) && Back.Companion == Key && Back.Hero(Key)->bTraveler);

	B = Fresh;
	C.Prepare(B);
	TestTrue(TEXT("One more in the line"), B.Units.Num() == Before + 1 && B.Units.Last().Key == FName(*Key) && B.Units.Last().IsHero() && B.Units.Last().Id == Before);
	TestTrue(TEXT("on a tile of their own, near the others"), B.UnitAt(B.Units.Last().Pos) == &B.Units.Last() && Distance(B.Units.Last().Pos, B.Units[0].Pos) <= 4);
	C.Side = TEXT("Somewhere");
	B = Fresh;
	C.Prepare(B);
	TestEqual(TEXT("Side roads have their own company"), B.Units.Num(), Before);
	C.Side.Reset();
	TestTrue(TEXT("They can stay behind"), C.AskAlong(FString()) && C.Companion.IsEmpty());
	return true;
}

FB_CAMPAIGN_TEST(FScrollCampTest, "Scrolls")
bool FScrollCampTest::RunTest(const FString&)
{
	FCampaign C = Camped(1);
	FBattle Won = FirstChapter(*this).Battle;
	Won.Outcome = EOutcome::Victory;
	Won.Prize = EScroll::Fire;
	TestTrue(TEXT("A battle can be won for a scroll"), C.CompleteChapter(TEXT("Two"), Won) && C.Scrolls.Num() == 1 && C.Scrolls[0].Bearer.IsEmpty());
	Won.Prize = EScroll::Earth;
	C.CompleteChapter(TEXT("Three"), Won);
	C.CompleteChapter(TEXT("Four"), Won);
	TestEqual(TEXT("Each is found once"), C.Scrolls.Num(), 2);

	const int32 Before = C.Actions;
	TestTrue(TEXT("Given"), C.GiveScroll(EScroll::Fire, TEXT("sayo")) && C.ScrollOf(TEXT("sayo")) == EScroll::Fire);
	TestTrue(TEXT("Two bearers swap"), C.GiveScroll(EScroll::Earth, TEXT("gorou")) && C.GiveScroll(EScroll::Earth, TEXT("sayo")) && C.ScrollOf(TEXT("gorou")) == EScroll::Fire);
	TestEqual(TEXT("It costs nothing"), C.Actions, Before);
	TestFalse(TEXT("Not to a stranger"), C.GiveScroll(EScroll::Fire, TEXT("nobody")));
	TestFalse(TEXT("nor what was never found"), C.GiveScroll(EScroll::Void, TEXT("sayo")));

	FBattle Next = FirstChapter(*this).Battle;
	C.Prepare(Next);
	TestEqual(TEXT("It goes into battle"), Next.Units[0].Scroll, EScroll::Earth);
	FCampaign Back;
	bool bNewer = false;
	TestTrue(TEXT("A save keeps them"), CampaignFromJson(CampaignToJson(C), Back, bNewer) && Back.ScrollOf(TEXT("sayo")) == EScroll::Earth && Back.ScrollOf(TEXT("gorou")) == EScroll::Fire);
	TestTrue(TEXT("They can be put away"), C.GiveScroll(EScroll::Earth, FString()) && C.ScrollOf(TEXT("sayo")) == EScroll::None);
	return true;
}

FB_CAMPAIGN_TEST(FSideRoadTest, "SideRoads")
bool FSideRoadTest::RunTest(const FString&)
{
	FCampaignData Data = TwoChapters();
	Data.Sides = { { TEXT("Near"), TEXT("One"), TEXT("x") }, { TEXT("Far"), TEXT("Two"), TEXT("x") } };
	TestEqual(TEXT("The whole road"), FString::Join(Data.Road(), TEXT(" ")), FString(TEXT("One Near Two Far")));

	FCampaign C = Camped(1);
	TestEqual(TEXT("Only what follows a won chapter is open"), C.OpenSides(Data), TArray<int32>{ 0 });
	TestFalse(TEXT("The other cannot be taken"), C.TakeSide(Data, 1));
	TestTrue(TEXT("This one can"), C.TakeSide(Data, 0));
	TestEqual(TEXT("and is the next battle"), C.NextChapter(Data), FString(TEXT("Near")));
	TestTrue(TEXT("The camp waits"), C.bCamping && C.Actions == 1);
	TestFalse(TEXT("One at a time"), C.TakeSide(Data, 0));
	FCampaign Back;
	bool bNewer = false;
	TestTrue(TEXT("A save keeps it"), CampaignFromJson(CampaignToJson(C), Back, bNewer) && Back.Side == TEXT("Near"));

	TestTrue(TEXT("It can be given up"), C.LeaveSide() && C.NextChapter(Data) == TEXT("Two") && C.OpenSides(Data).Num() == 1);
	TestFalse(TEXT("once"), C.LeaveSide());

	C.TakeSide(Data, 0);
	FBattle Won = FirstChapter(*this).Battle;
	Won.Outcome = EOutcome::Victory;
	Won.Round = 99; // too late for the bonus
	TestTrue(TEXT("Won, it makes another evening"), C.CompleteChapter(TEXT("Near"), Won) && C.bCamping && C.Side.IsEmpty());
	TestEqual(TEXT("on top of what was left"), C.Actions, 3);
	TestTrue(TEXT("It is over, and the road goes on"), C.OpenSides(Data).IsEmpty() && C.NextChapter(Data) == TEXT("Two"));

	FCampaignData Read;
	FString Error;
	TestFalse(TEXT("A side road after nothing is refused"), ReadCampaignData(TEXT("{\"chapters\":[\"A\"],\"sides\":[{\"chapter\":\"B\",\"after\":\"C\",\"text\":\"x\"}]}"), Read, Error));
	return true;
}

FB_CAMPAIGN_TEST(FCampaignCarryTest, "CarriesProgress")
bool FCampaignCarryTest::RunTest(const FString&)
{
	FBattle Won = FirstChapter(*this).Battle;
	if (Won.Units.Num() < 6)
	{
		return false;
	}
	FCampaign C;
	TestFalse(TEXT("An unfinished battle is not banked"), C.CompleteChapter(TEXT("One"), Won));
	Won.Outcome = EOutcome::Defeat;
	TestFalse(TEXT("Nor is a lost one"), C.CompleteChapter(TEXT("One"), Won));
	TestTrue(TEXT("and it changes nothing"), C.Heroes.IsEmpty() && C.Completed.IsEmpty() && !C.bCamping);

	Won.Outcome = EOutcome::Victory;
	Won.Units[0].LevelUp();
	Won.Units[0].LevelUp();
	Won.Units[0].XP = 35;
	Won.Units[1].bRetreated = true;
	TestTrue(TEXT("A win is banked"), C.CompleteChapter(TEXT("One"), Won));
	TestFalse(TEXT("once"), C.CompleteChapter(TEXT("One"), Won));
	TestEqual(TEXT("Only heroes join the company"), C.Heroes.Num(), 6);
	TestEqual(TEXT("A retreat costs the bonus action"), C.Actions, 2);
	TestEqual(TEXT("The next chapter follows"), C.NextChapter(TwoChapters()), FString(TEXT("Two")));

	FBattle Next = FirstChapter(*this).Battle;
	const FStats Fresh = Next.Units[1].Stats;
	Next.Bonds.Reset();
	C.Prepare(Next);
	TestEqual(TEXT("Level"), Next.Units[0].Level, 3);
	TestEqual(TEXT("XP"), Next.Units[0].XP, 35);
	for (int32 I = 0; I < FStats::Num; ++I)
	{
		TestEqual(TEXT("Stats match the battle they were earned in"), Next.Units[0].Stats[I], Won.Units[0].Stats[I]);
		TestEqual(TEXT("and so does the growth carried over"), Next.Units[0].GrowthAcc[I], Won.Units[0].GrowthAcc[I]);
	}
	TestTrue(TEXT("A retreat bruises"), Next.Units[1].bBruised && !Next.Units[1].bRetreated);
	TestEqual(TEXT("which lowers max HP"), Next.Units[1].Stats.MaxHP, Fresh.MaxHP - 2);
	TestEqual(TEXT("and HP with it"), Next.Units[1].HP, Next.Units[1].Stats.MaxHP);
	TestEqual(TEXT("Bonds carry over"), Next.BondRank(0, 1), 1);
	TestEqual(TEXT("The per-battle limit starts again"), Next.Bonds[0].GainedThisBattle, 0);
	TestEqual(TEXT("Big heroes bruise harder"), BruisePenalty(35), 3);

	// Retreating while bruised is still one bruise.
	Next.Units[1].bRetreated = true;
	Next.Outcome = EOutcome::Victory;
	C.CompleteChapter(TEXT("Two"), Next);
	FBattle Third = FirstChapter(*this).Battle;
	Third.Bonds[0].Points = 45;
	C.Prepare(Third);
	TestEqual(TEXT("Bruises do not stack"), Third.Units[1].Stats.MaxHP, Fresh.MaxHP - 2);
	TestEqual(TEXT("A chapter can raise a bond"), Third.BondRank(0, 1), 3);
	TestTrue(TEXT("The road ends for now"), C.NextChapter(TwoChapters()).IsEmpty());
	FCampaignData Longer = TwoChapters();
	Longer.Chapters.Add(TEXT("Three"));
	TestEqual(TEXT("and goes on when a chapter is added"), C.NextChapter(Longer), FString(TEXT("Three")));

	FBattle Clean = FirstChapter(*this).Battle;
	Clean.Outcome = EOutcome::Victory;
	FCampaign D;
	D.CompleteChapter(TEXT("One"), Clean);
	TestEqual(TEXT("A clean, quick win earns a third action"), D.Actions, 3);
	return true;
}

FB_CAMPAIGN_TEST(FCampaignCampTest, "Camp")
bool FCampaignCampTest::RunTest(const FString&)
{
	const FCampaignData Data = TwoChapters();
	FCampaign C = Camped();
	TestFalse(TEXT("The bruised cannot train"), C.Train(TEXT("fumi")));
	TestEqual(TEXT("The leader trains for less"), C.TrainXP(TEXT("sayo")), 40);
	TestEqual(TEXT("than those behind"), C.TrainXP(TEXT("gorou")), 60);
	TestTrue(TEXT("Rest"), C.Rest());
	TestFalse(TEXT("heals everyone"), C.Hero(TEXT("fumi"))->bBruised);
	TestFalse(TEXT("Rest needs a bruise"), C.CanRest());
	TestTrue(TEXT("Train"), C.Train(TEXT("sayo")));
	TestEqual(TEXT("70 + 40 is a level"), C.Hero(TEXT("sayo"))->Level, 4);
	TestEqual(TEXT("and 10 over"), C.Hero(TEXT("sayo"))->XP, 10);
	TestFalse(TEXT("There is no third action"), C.CanTrain(TEXT("gorou")) || C.Talk(Data, 0));

	C = Camped(3);
	C.Train(TEXT("gorou"));
	TestFalse(TEXT("A hero trains once per camp"), C.Train(TEXT("gorou")));
	TestTrue(TEXT("Only the first scene is open, and none for strangers"), C.OpenTalks(Data) == TArray<int32>{ 0 });
	TestFalse(TEXT("The second scene waits"), C.Talk(Data, 1));
	TestTrue(TEXT("Talk"), C.Talk(Data, 0));
	TestEqual(TEXT("brings them closer"), C.BondPoints(TEXT("gorou"), TEXT("sayo")), 26);
	TestEqual(TEXT("A pair talks once per camp"), C.OpenTalks(Data).Num(), 0);
	TestEqual(TEXT("Refused actions cost nothing"), C.Actions, 1);

	TestTrue(TEXT("Break camp"), C.BreakCamp());
	TestFalse(TEXT("Nothing happens on the road"), C.BreakCamp() || C.Rest() || C.Train(TEXT("sayo")) || C.Talk(Data, 1));

	FBattle Won = FirstChapter(*this).Battle;
	Won.Outcome = EOutcome::Victory;
	C.CompleteChapter(TEXT("Two"), Won);
	TestTrue(TEXT("The next camp opens the next scene"), C.OpenTalks(Data) == TArray<int32>{ 1 });
	TestTrue(TEXT("and everyone can train again"), C.CanTrain(TEXT("gorou")));
	return true;
}

FB_CAMPAIGN_TEST(FCampaignSaveTest, "SaveText")
bool FCampaignSaveTest::RunTest(const FString&)
{
	FCampaign C = Camped();
	C.Heroes.Add(Record(TEXT("someone_removed"), 5, 1));
	C.Heroes[1].bTrained = true;
	C.Bonds[0].TalksSeen = 1;
	C.Bonds[0].bTalked = true;
	const FString Json = CampaignToJson(C);
	FCampaign Back;
	bool bNewer = false;
	TestTrue(TEXT("Reads back"), CampaignFromJson(Json, Back, bNewer));
	TestEqual(TEXT("unchanged, unknown heroes included"), CampaignToJson(Back), Json);

	TArray<FUnit> Roster;
	FString Error;
	TestTrue(TEXT("The roster loads"), LoadRoster(Back, Roster, Error));
	TestEqual(TEXT("without heroes this version does not know"), Roster.Num(), 3);

	for (int32 Length = 0; Length < Json.Len(); ++Length)
	{
		if (CampaignFromJson(Json.Left(Length), Back, bNewer))
		{
			AddError(FString::Printf(TEXT("A save cut off after %d characters was accepted"), Length));
			break;
		}
	}

	const auto Refused = [&](const TCHAR* What, const TCHAR* From, const TCHAR* To)
	{
		const FString Changed = Json.Replace(From, To, ESearchCase::CaseSensitive);
		TestNotEqual(FString(What) + TEXT(" was changed"), Changed, Json);
		TestFalse(What, CampaignFromJson(Changed, Back, bNewer));
	};
	Refused(TEXT("Level 0"), TEXT("\"level\": 3"), TEXT("\"level\": 0"));
	Refused(TEXT("Level 5000"), TEXT("\"level\": 3"), TEXT("\"level\": 5000"));
	Refused(TEXT("XP over 99"), TEXT("\"xp\": 70"), TEXT("\"xp\": 100"));
	Refused(TEXT("Half a point"), TEXT("\"xp\": 70"), TEXT("\"xp\": 7.5"));
	Refused(TEXT("Text for a number"), TEXT("\"xp\": 70"), TEXT("\"xp\": \"70\""));
	Refused(TEXT("Too many actions"), TEXT("\"actions\": 2"), TEXT("\"actions\": 9"));
	Refused(TEXT("The same hero twice"), TEXT("\"fumi\""), TEXT("\"sayo\""));
	Refused(TEXT("A missing field"), TEXT("\"camping\""), TEXT("\"camped\""));
	TestFalse(TEXT("Damage is not called newer"), bNewer);
	Refused(TEXT("A later version"), TEXT("\"version\": 2"), TEXT("\"version\": 3"));
	TestTrue(TEXT("is called newer"), bNewer);
	return true;
}

FB_CAMPAIGN_TEST(FCampaignFileTest, "SaveFile")
bool FCampaignFileTest::RunTest(const FString&)
{
	const FString Dir = FPaths::AutomationTransientDir() / TEXT("FiveBellsSaves");
	const FString Path = Dir / TEXT("Campaign.json");
	const FString Temp = Path + TEXT(".tmp");
	const FString Backup = Path + TEXT(".bak");
	IFileManager& Files = IFileManager::Get();
	Files.DeleteDirectory(*Dir, false, true);

	FCampaign Read;
	FString Error;
	TestEqual(TEXT("No save yet"), ReadSave(Path, Read, Error), ELoad::None);
	FCampaign First = Camped(2);
	FCampaign Second = Camped(1);
	TestTrue(TEXT("Write"), WriteSave(Path, First) && WriteSave(Path, Second));
	TestEqual(TEXT("Read"), ReadSave(Path, Read, Error), ELoad::Loaded);
	TestEqual(TEXT("the latest"), Read.Actions, 1);

	// Stopped between the two moves: the new save is only under its temporary name.
	Files.Move(*Temp, *Path);
	TestTrue(TEXT("A finished write is found"), ReadSave(Path, Read, Error) == ELoad::Loaded && Read.Actions == 1);
	// Stopped while writing, before anything moved.
	FFileHelper::SaveStringToFile(CampaignToJson(Second).Left(40), *Temp);
	TestTrue(TEXT("Half a write falls back to the older save"), ReadSave(Path, Read, Error) == ELoad::Loaded && Read.Actions == 2);
	FFileHelper::SaveStringToFile(TEXT("junk"), *Path);
	TestTrue(TEXT("So does a damaged save"), ReadSave(Path, Read, Error) == ELoad::Loaded && Read.Actions == 2);
	FFileHelper::SaveStringToFile(TEXT("junk"), *Backup);
	TestEqual(TEXT("With no good copy it says so"), ReadSave(Path, Read, Error), ELoad::Unreadable);
	TestTrue(TEXT("in words"), Error.Contains(TEXT("damaged")));

	WriteSave(Path, First);
	FFileHelper::SaveStringToFile(CampaignToJson(First).Replace(TEXT("\"version\": 2"), TEXT("\"version\": 3")), *Path);
	FFileHelper::SaveStringToFile(CampaignToJson(First), *Backup);
	TestTrue(TEXT("A newer save is not replaced by an old copy"), ReadSave(Path, Read, Error) == ELoad::Unreadable && Error.Contains(TEXT("newer")));

	TestTrue(TEXT("A new game sets the save aside"), SetSaveAside(Path));
	TestEqual(TEXT("leaving none"), ReadSave(Path, Read, Error), ELoad::None);
	TestTrue(TEXT("but not deleting it"), Files.FileExists(*(Path + TEXT(".old"))));
	Files.DeleteDirectory(*Dir, false, true);
	return true;
}

FB_CAMPAIGN_TEST(FCampaignDataTest, "Data")
bool FCampaignDataTest::RunTest(const FString&)
{
	FCampaignData Data;
	FString Error;
	if (!LoadCampaignData(Data, Error))
	{
		AddError(Error);
		return false;
	}
	FCampaign Everyone;
	TArray<FUnit> Known;
	for (const FTalk& Scene : Data.Talks)
	{
		for (const FString& Key : { Scene.A, Scene.B })
		{
			if (!Everyone.Hero(Key))
			{
				Everyone.Heroes.Add(Record(*Key));
			}
		}
	}
	TestTrue(TEXT("Roster"), LoadRoster(Everyone, Known, Error));
	TestEqual(TEXT("Every talk is between real heroes"), Known.Num(), Everyone.Heroes.Num());
	for (const FTalk& Scene : Data.Talks)
	{
		for (const FLine& Line : Scene.Lines)
		{
			TestTrue(TEXT("Only the pair speaks: ") + Line.Who, Known.ContainsByPredicate([&](const FUnit& U)
			{
				return U.Name == Line.Who && (U.Key == FName(*Scene.A) || U.Key == FName(*Scene.B));
			}));
		}
	}
	TSet<FString> Arts;
	for (const FUnit& U : Known)
	{
		TestTrue(U.Name + TEXT(" has an art, with words for it"), U.Art.Kind != EArt::None && !U.Art.Text.IsEmpty());
		Arts.Add(U.Art.Name);
	}
	TestEqual(TEXT("No two arts share a name"), Arts.Num(), Known.Num());
	for (const FString& Name : Data.Chapters)
	{
		FChapter Ch;
		TestTrue(Name + TEXT(" loads"), LoadChapterFile(Name, 1, Ch, Error));
	}
	TestFalse(TEXT("A talk with oneself is refused"),
		ReadCampaignData(TEXT("{\"chapters\":[\"A\"],\"talks\":[{\"pair\":[\"x\",\"x\"],\"lines\":[{\"who\":\"X\",\"text\":\"?\"}]}]}"), Data, Error));
	return true;
}

#endif
