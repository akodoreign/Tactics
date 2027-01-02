#include "BattleTypes.h"
#include "Guide.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace FiveBells;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGuideTest, "FiveBells.Guide.Complete", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FGuideTest::RunTest(const FString&)
{
	const TArray<FGuidePage> Pages = GuidePages();
	FString All;
	for (const FGuidePage& Page : Pages)
	{
		TestTrue(Page.Title + TEXT(" fits on a page"), !Page.Title.IsEmpty() && Page.Entries.Num() >= 3 && Page.Entries.Num() <= 9);
		for (const FGuideEntry& Entry : Page.Entries)
		{
			TestTrue(Entry.What + TEXT(" is explained"), !Entry.What.IsEmpty() && Entry.How.Len() >= 10 && Entry.How.Len() <= 290);
			All += Entry.What + TEXT(" ") + Entry.How + TEXT(" ");
		}
	}
	for (const EToll T : { EToll::RisingTide, EToll::GraveFog, EToll::RestlessRising, EToll::Turning, EToll::DeepRing })
	{
		TestTrue(FString(TollName(T)) + TEXT(" is there"), All.Contains(TollName(T)));
	}
	TestTrue(TEXT("The version is named in the credits"), All.Contains(GameVersion));
	// Words that the screens use must be explained somewhere.
	for (const TCHAR* Word : { TEXT("Stone"), TEXT("Wind"), TEXT("Tide"), TEXT("bruised"), TEXT("Rewind"), TEXT("Pinned"), TEXT("braced"), TEXT("exposed"), TEXT("Resolve"), TEXT("critical"), TEXT("temper"), TEXT("Side roads"), TEXT("Travelers"), TEXT("Bonds"), TEXT("Arts") })
	{
		TestTrue(FString(Word) + TEXT(" is explained"), All.Contains(Word));
	}
	return true;
}

#endif
