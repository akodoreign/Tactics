#include "Async/ParallelFor.h"
#include "BattleSave.h"
#include "CarefulPlayer.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace FiveBells;

namespace
{
	void PlayRound(FBattle& B)
	{
		TArray<FBattleEvent> Out;
		FSkill Skill;
		Skill.Arts = FSkill::EArts::Judged;
		FCarefulPlayer Player(B, Skill);
		while (Player.Step(Out)) {}
		B.EndPlayerPhase(Out);
		while (B.StepEnemyPhase(Out)) {}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleSaveTest, "FiveBells.Campaign.LeaveInBattle", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FBattleSaveTest::RunTest(const FString&)
{
	FCampaignData Data;
	FString Error;
	if (!LoadCampaignData(Data, Error))
	{
		AddError(Error);
		return false;
	}

	const TArray<FString> Road = Data.Road();
	// Left and taken up again before every round, each battle still goes exactly as it would have gone.
	struct FResult { FString Error; int32 Rounds = 0; };
	TArray<FResult> Results;
	Results.SetNum(Road.Num() * 3);
	ParallelFor(Results.Num(), [&](int32 I)
	{
		FResult& Result = Results[I];
		FChapter Ch;
		if (!LoadChapterFile(Road[I / 3], I % 3 + 1, Ch, Result.Error))
		{
			return;
		}
		FCampaign Campaign;
		Campaign.Difficulty = static_cast<EDifficulty>(I % 3 + 1);
		Campaign.Prepare(Ch.Battle);
		FBattle Straight = Ch.Battle;
		FBattleSave Left;
		Left.Chapter = Road[I / 3];
		Left.Battle = Ch.Battle;
		while (Straight.Outcome == EOutcome::Ongoing && Straight.Round <= 60)
		{
			const TArray<uint8> Bytes = BattleToBytes(Left, Campaign);
			FBattleSave Back;
			if (!BattleFromBytes(Bytes, Campaign, Back) || BattleToBytes(Back, Campaign) != Bytes)
			{
				Result.Error = FString::Printf(TEXT("round %d does not come back as it was"), Straight.Round);
				return;
			}
			Left = Back;
			Left.History = { Left.Battle };
			PlayRound(Straight);
			PlayRound(Left.Battle);
			FBattleSave Same = Left;
			Same.Battle = Straight;
			if (BattleToBytes(Same, Campaign) != BattleToBytes(Left, Campaign))
			{
				Result.Error = FString::Printf(TEXT("the battle goes another way from round %d"), Straight.Round);
				return;
			}
			++Result.Rounds;
		}
	}, EParallelForFlags::Unbalanced);
	for (int32 I = 0; I < Results.Num(); ++I)
	{
		TestEqual(Road[I / 3], Results[I].Error, FString());
		TestTrue(TEXT("There were rounds to leave in"), Results[I].Rounds > 1);
	}

	FChapter Ch;
	LoadChapterFile(Data.Chapters[0], 1, Ch, Error);
	FCampaign Campaign;
	FBattleSave Save;
	Save.Chapter = TEXT("Chapter01");
	Save.Battle = Ch.Battle;
	Save.History = { Ch.Battle, Ch.Battle };
	Save.RewindsLeft = 2;
	Save.StageShown = 4;
	TArray<uint8> Bytes = BattleToBytes(Save, Campaign);
	FBattleSave Back;
	TestTrue(TEXT("It comes back"), BattleFromBytes(Bytes, Campaign, Back) && Back.Chapter == Save.Chapter && Back.History.Num() == 2 && Back.RewindsLeft == 2 && Back.StageShown == 4);

	FCampaign Other;
	Other.Difficulty = EDifficulty::Harsh;
	TestFalse(TEXT("but not into another campaign"), BattleFromBytes(Bytes, Other, Back));
	Back.Chapter = TEXT("as it was");
	int32 Taken = 0;
	for (int32 I = 0; I < Bytes.Num(); I += 37)
	{
		TArray<uint8> Torn = Bytes;
		Torn[I] ^= 0x41;
		Taken += BattleFromBytes(Torn, Campaign, Back) ? 1 : 0;
		Torn = Bytes;
		Torn.SetNum(I);
		Taken += BattleFromBytes(Torn, Campaign, Back) ? 1 : 0;
	}
	TestEqual(TEXT("Nothing damaged or cut short is taken"), Taken, 0);
	TestEqual(TEXT("and it changes nothing"), Back.Chapter, FString(TEXT("as it was")));

	const FString Path = FPaths::AutomationTransientDir() / TEXT("FiveBellsBattle/Battle.sav");
	TestTrue(TEXT("Written and read"), WriteBattle(Path, Save, Campaign) && WriteBattle(Path, Save, Campaign) && ReadBattle(Path, Campaign, Back) && Back.Chapter == Save.Chapter);
	TestFalse(TEXT("Nothing half done is left"), IFileManager::Get().FileExists(*(Path + TEXT(".tmp"))));
	ForgetBattle(Path);
	TestFalse(TEXT("and gone when it is over"), ReadBattle(Path, Campaign, Back));
	return true;
}

#endif
