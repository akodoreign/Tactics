#include "BattleController.h"
#include "GameSound.h"

using namespace FiveBells;

void ABattleController::PlayEnding(const FEnding& Ending)
{
	bPartOnly = Ending.After != Data.Ending.After;
	if (!LoadRoster(Campaign, Roster, LoadError))
	{
		return; // the HUD shows LoadError
	}
	// Loose rows in front of the bell, the closest places first.
	const FIntPoint Bell(5, 4);
	const FIntPoint Places[] = { { -1, 1 }, { 1, 1 }, { -2, 1 }, { 2, 1 }, { 0, 2 }, { -2, 0 }, { 2, 0 }, { -1, 2 }, { 1, 2 }, { -3, 1 }, { 3, 1 }, { -2, 2 }, { 2, 2 }, { -3, 0 },
		{ 3, 0 }, { -3, 2 }, { 3, 2 }, { 0, 3 }, { -1, 3 }, { 1, 3 }, { -2, 3 }, { 2, 3 }, { 3, 3 }, { -3, 3 }, { -4, 2 } };
	TArray<FUnit> Standing = Roster;
	Standing.SetNum(FMath::Min(Standing.Num(), static_cast<int32>(UE_ARRAY_COUNT(Places))));
	for (FUnit& U : Standing)
	{
		U.Pos = Bell + Places[U.Id];
	}
	ShowScene({ TEXT("FFFFFFFFFFF"), TEXT("FHFFFFFFFHF"), TEXT("FF.......FF"), TEXT("F...===...F"), TEXT("....===...."), TEXT("....===...."), TEXT("F...===...F"), TEXT("....===....") }, Standing);
	Stage->DressTitle(Bell, false);
	Stage->StepBack(Roster.Num() > 14 ? 1.15f : 1.f);
	bAtCamp = false;
	bAtEnding = true;
	BellRings = 0;
	Pages = EndingPages(Campaign, Ending, Roster);
	Story = Ending.Lines;
	Screen = EScreen::Story;
	RefreshMarks();
}

void ABattleController::RingNewBell()
{
	if (BellRings == 0)
	{
		++BellRings;
		UGameSound::Play(this, ESound::NewBell);
		Stage->Kick(9.f);
	}
}

void ABattleController::NextPage()
{
	if (Screen != EScreen::Ending)
	{
		return;
	}
	Pages.RemoveAt(0);
	UGameSound::Play(this, ESound::Page);
	if (Pages.IsEmpty())
	{
		bAtEnding = false;
		bPartOnly ? OpenCamp() : GoToTitle();
	}
}
