// Five simulated players of rising skill. Each plays whole campaigns alone and writes down everything that happened.
// They are slow and prove nothing by themselves, so the normal check leaves them out: run Scripts\Squirrels.ps1.
#include "Async/ParallelFor.h"
#include "CarefulPlayer.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace FiveBells;

namespace
{
	struct FSquirrel
	{
		const TCHAR* Name;
		FSkill Skill;
		float Rewinds = 0.f;    // the chance to take a bad turn back, while there are rewinds left
		int32 Plans = 1;        // whole turns it thinks through before choosing one
		bool bPlansCamp = false; // rests and trains sensibly, or does whatever
	};

	FSquirrel Make(int32 Which)
	{
		using EArts = FSkill::EArts;
		switch (Which)
		{
		case 1:  return { TEXT("1-Acorn"),    { 14.f, 0.f,  0.15f, false, EArts::Whim },  0.f,  1, false };  // has just picked up the pad
		case 2:  return { TEXT("2-Scamper"),  { 6.f,  0.3f, 0.04f, true,  EArts::Whim },  0.25f, 1, false }; // quick, and sorry afterwards
		case 3:  return { TEXT("3-Forager"),  { 3.f,  0.8f, 0.01f, true,  EArts::Judged, true }, 0.6f, 1, true };  // knows the rules, slips now and then
		case 4:  return { TEXT("4-Hoarder"),  { 0.f,  1.f,  0.f,   true,  EArts::Judged, true }, 1.f,  1, true };  // careful, and wastes nothing
		default: return { TEXT("5-OldGrey"),  { 0.f,  1.f,  0.f,   true,  EArts::Judged, true }, 1.f,  6, true };  // thinks the enemy's turn through as well
		}
	}

	/** Everything one campaign leaves behind, as lines of CSV. */
	struct FLog
	{
		TArray<FString> Battles, Blows, Foes, Falls;
		FString Where; // squirrel, difficulty, run, chapter, try
	};

	/** Lines from a turn that may yet be taken back. */
	struct FDraft
	{
		TArray<FString> Blows, Foes, Falls;

		void Keep(FLog& Log, bool bUndone, int32 From = 0)
		{
			const auto Move = [&](TArray<FString>& Lines, TArray<FString>& To, int32 First)
			{
				for (int32 I = First; I < Lines.Num(); ++I)
				{
					To.Add(Lines[I] + (bUndone ? TEXT(",1") : TEXT(",0")));
				}
				Lines.SetNum(FMath::Min(First, Lines.Num()));
			};
			Move(Blows, Log.Blows, From);
			Move(Foes, Log.Foes, 0);
			Move(Falls, Log.Falls, 0);
		}
	};

	const TCHAR* Letter(EStance S) { return StanceName(S); }
	const TCHAR* ModeName(EMode M) { return M == EMode::Charge ? TEXT("charge") : M == EMode::Zone ? TEXT("zone") : M == EMode::Guard ? TEXT("guard") : TEXT("hold"); }
	FString KeyOf(const FUnit& U) { return U.Key.ToString().ToLower() + (U.Team == ETeam::Enemy && U.bLeader ? TEXT("*") : TEXT("")); }

	int32 HeroesDown(const FBattle& B)
	{
		int32 Down = 0;
		for (const FUnit& U : B.Units)
		{
			Down += U.IsHero() && U.bRetreated ? 1 : 0;
		}
		return Down;
	}

	/** Every strike and miss, and every hero who had to go. Before is the battle as it was. */
	void WriteBlows(const FLog& Log, const FBattle& Before, const FBattle& After, const TArray<FBattleEvent>& Events, FDraft& Draft)
	{
		for (const FBattleEvent& E : Events)
		{
			if (E.Type == EEvent::Art)
			{
				Draft.Blows.Add(FString::Printf(TEXT("%s,%d,%s,art,%s,%s,,,,0"), *Log.Where, Before.Round, *KeyOf(After.Units[E.Unit]), *E.Text, E.Target == INDEX_NONE ? TEXT("") : *KeyOf(After.Units[E.Target])));
			}
			if (E.Type != EEvent::Strike && E.Type != EEvent::Miss)
			{
				continue;
			}
			const FUnit& From = After.Units[E.Unit];
			const FUnit& To = After.Units[E.Target];
			const bool bOut = To.bRetreated && Events.ContainsByPredicate([&](const FBattleEvent& R) { return &R > &E && R.Type == EEvent::Retreat && R.Unit == To.Id; })
				&& !Events.ContainsByPredicate([&](const FBattleEvent& S) { return &S > &E && S.Type == EEvent::Strike && S.Target == To.Id; });
			const bool bAnswer = Before.Phase == ETeam::Player ? !From.IsHero() : From.Team == ETeam::Player;
			Draft.Blows.Add(FString::Printf(TEXT("%s,%d,%s,%s,,%s,%s,%s,%d,%d"), *Log.Where, Before.Round, *KeyOf(From), E.Type == EEvent::Miss ? TEXT("miss") : bAnswer ? TEXT("answer") : TEXT("strike"),
				*KeyOf(To), Letter(From.Stance), Letter(To.Stance), E.Amount, bOut ? 1 : 0));
			if (bOut && To.IsHero())
			{
				int32 Beset = 0;
				for (const FUnit& U : After.Units)
				{
					Beset += U.IsActive() && U.IsHostileTo(To) && Distance(U.Pos, To.Pos) <= 2 ? 1 : 0;
				}
				int32 Friends = 0;
				for (const FUnit& U : After.Units)
				{
					Friends += U.IsHero() && U.IsActive() && Distance(U.Pos, To.Pos) <= 2 ? 1 : 0;
				}
				Draft.Falls.Add(FString::Printf(TEXT("%s,%d,%s,%s,%s,%s,%d,%d,%s"), *Log.Where, Before.Round, *KeyOf(To), *KeyOf(From), ModeName(From.Mode), TerrainInfo(After.Grid.At(To.Pos)).Name, Beset, Friends,
					Before.Phase == ETeam::Player ? TEXT("own") : TEXT("enemy")));
			}
		}
	}

	/** What each foe did with its turn, and what it had to choose from. */
	void WriteFoe(const FLog& Log, const FBattle& Before, const FBattle& After, const TArray<FBattleEvent>& Events, FDraft& Draft)
	{
		int32 Who = INDEX_NONE;
		for (int32 I = 0; I < Before.Units.Num(); ++I)
		{
			Who = !Before.Units[I].bActed && After.Units[I].bActed && Before.Units[I].Team != ETeam::Player ? I : Who;
		}
		if (Who == INDEX_NONE)
		{
			return;
		}
		const FUnit& Was = Before.Units[Who];
		const FUnit& Is = After.Units[Who];
		int32 Nearest = 99;
		int32 InReach = 0;
		const FReach Reach = Before.ReachOf(Who);
		for (const FUnit& Hero : Before.Units)
		{
			if (Hero.Team != ETeam::Player || !Hero.IsActive())
			{
				continue;
			}
			Nearest = FMath::Min(Nearest, Distance(Hero.Pos, Was.Pos));
			bool bCould = false;
			for (int32 T = 0; T < Before.Grid.Tiles.Num() && !bCould; ++T)
			{
				const FIntPoint P = Before.Grid.Point(T);
				bCould = Reach.Cost[T] != INDEX_NONE && Before.Grid.Strikes(Was.Weapon, P, Hero.Pos) && Before.CanStop(Who, Reach, P);
			}
			InReach += bCould ? 1 : 0;
		}
		int32 Target = INDEX_NONE;
		int32 Dealt = 0;
		int32 Taken = 0;
		for (const FBattleEvent& E : Events)
		{
			if (E.Type == EEvent::Strike || E.Type == EEvent::Miss)
			{
				Target = E.Unit == Who ? E.Target : Target;
				Dealt += E.Unit == Who ? E.Amount : 0;
				Taken += E.Target == Who ? E.Amount : 0;
			}
		}
		const TCHAR* Did = Target != INDEX_NONE ? TEXT("attack") : Was.Pos != Is.Pos ? TEXT("walk") : TEXT("stand");
		Draft.Foes.Add(FString::Printf(TEXT("%s,%d,%s,%d,%s,%d,%d,%s,%d,%d,%d,%s,%s,%d,%d,%d,%s,%d"), *Log.Where, Before.Round, *KeyOf(Was), Who, ModeName(Is.Mode), Was.HP, Was.Stats.MaxHP, Did, Distance(Was.Pos, Is.Pos), Nearest, InReach,
			Target == INDEX_NONE ? TEXT("") : *KeyOf(After.Units[Target]), Letter(Is.Stance), Dealt, Taken, Target != INDEX_NONE && After.Units[Target].bRetreated ? 1 : 0, TerrainInfo(After.Grid.At(Is.Pos)).Name, Is.bRetreated ? 1 : 0));
	}

	struct FMoment
	{
		FBattle Battle;
		int32 Blows = 0; // lines written before it
	};

	/** The heroes' turn and the foes' answer. Moments collects the state before each step, for taking back. */
	void PlayRound(FBattle& B, const FSkill& Skill, int32 Seed, const FLog* Log, FDraft* Draft, TArray<FMoment>* Moments)
	{
		FCarefulPlayer Player(B, Skill, Seed);
		for (bool bMore = true; bMore;)
		{
			TArray<FBattleEvent> Out;
			const FBattle Before = B;
			bMore = Player.Step(Out);
			if (Player.bActed && Moments)
			{
				Moments->Add({ Before, Draft->Blows.Num() });
			}
			if (Draft)
			{
				WriteBlows(*Log, Before, B, Out, *Draft);
			}
		}
		TArray<FBattleEvent> Ended;
		B.EndPlayerPhase(Ended);
		for (bool bMore = B.Outcome == EOutcome::Ongoing; bMore;)
		{
			TArray<FBattleEvent> Out;
			const FBattle Before = Draft ? B : FBattle();
			bMore = B.StepEnemyPhase(Out);
			if (Draft && bMore)
			{
				WriteBlows(*Log, Before, B, Out, *Draft);
				WriteFoe(*Log, Before, B, Out, *Draft);
			}
		}
	}

	/** How good a position looks: who is standing and how well, and how far the goal has come. */
	float Judge(const FBattle& B)
	{
		if (B.Outcome != EOutcome::Ongoing)
		{
			return B.Outcome == EOutcome::Victory ? 5000.f - 25.f * HeroesDown(B) : -5000.f;
		}
		FBattle Copy = B;
		FCarefulPlayer Eyes(Copy);
		Eyes.Look();
		float Sum = 0.f;
		for (const FUnit& U : B.Units)
		{
			if (U.Team == ETeam::Player)
			{
				Sum += U.IsActive() ? 30.f + 0.8f * U.HP + (U.bInGoal ? 25.f : 0.f) : 0.f;
				Sum += U.bArrived ? 90.f : 0.f;
				Sum += U.IsHero() && U.IsActive() ? 0.35f * FMath::Max(-60.f, Eyes.Place(U, U.Pos)) - (U.bArtUsed ? 3.f : 0.f) : 0.f;
			}
			else if (U.IsActive())
			{
				Sum -= 12.f + 0.7f * U.HP + (U.bLeader ? 10.f : 0.f);
			}
		}
		return Sum + 45.f * B.Lit.Num() + (B.Holder != INDEX_NONE ? 45.f : 0.f) + 60.f * B.Stage;
	}

	/** Thinks a few ways of playing the turn through to the end of the enemy's, with other luck than will really fall. */
	FSkill Choose(const FBattle& B, const FSquirrel& Who, int32 Seed)
	{
		const TPair<float, float> Ways[] = { { 1.f, 0.f }, { 0.55f, 0.f }, { 1.7f, 0.f }, { 1.f, 3.f }, { 0.3f, 2.f }, { 2.6f, 1.f } }; // fear, noise
		FSkill Best = Who.Skill;
		float Most = -MAX_flt;
		for (int32 I = 0; I < FMath::Min(Who.Plans, static_cast<int32>(UE_ARRAY_COUNT(Ways))); ++I)
		{
			FSkill Way = Who.Skill;
			Way.Fear = Ways[I].Key;
			Way.Noise = Ways[I].Value;
			float Sum = 0.f;
			for (int32 Luck = 0; Luck < 2; ++Luck)
			{
				FBattle Then = B;
				Then.Random.Initialize(Seed * 31 + Luck * 977 + 5);
				PlayRound(Then, Way, Seed, nullptr, nullptr, nullptr);
				Sum += Judge(Then);
			}
			if (Sum > Most)
			{
				Most = Sum;
				Best = Way;
			}
		}
		return Best;
	}

	void PlayBattle(FBattle& B, const FSquirrel& Who, int32 Rewinds, int32 Seed, FLog& Log, int32& Used)
	{
		FRandomStream Mood(Seed * 7 + 3);
		while (B.Outcome == EOutcome::Ongoing && B.Round <= 60)
		{
			const int32 Turn = Seed * 100 + B.Round;
			const int32 Down = HeroesDown(B);
			FSkill Way = Who.Plans > 1 ? Choose(B, Who, Turn) : Who.Skill;
			FDraft Draft;
			TArray<FMoment> Moments;
			PlayRound(B, Way, Turn, &Log, &Draft, &Moments);
			// As in the game, a rewind takes back one hero's step, and whatever is played next is played for good.
			while (Used < Rewinds && Moments.Num() > 0 && (B.Outcome == EOutcome::Defeat || HeroesDown(B) > Down) && Mood.FRand() < Who.Rewinds)
			{
				++Used;
				const FMoment Back = Moments.Pop();
				Draft.Keep(Log, true, Back.Blows);
				B = Back.Battle;
				Way.Noise = FMath::Max(Way.Noise, 5.f);
				Way.Fear *= 1.5f;
				PlayRound(B, Way, Turn + 50 * Used, &Log, &Draft, &Moments);
			}
			Draft.Keep(Log, false);
		}
	}

	void Camp(FCampaign& Company, const FCampaignData& Data, const FSquirrel& Who, FRandomStream& Mood)
	{
		for (const FScrollRecord& S : TArray<FScrollRecord>(Company.Scrolls))
		{
			// The sensible give each to someone it suits, the others to anyone.
			const TCHAR* const Suits[] = { TEXT(""), TEXT("gorou"), TEXT("sayo"), TEXT("itsuki"), TEXT("fumi"), TEXT("haruka") };
			Company.GiveScroll(S.Kind, Who.bPlansCamp ? FString(Suits[static_cast<int32>(S.Kind)]) : Company.Heroes[Mood.RandRange(0, Company.Heroes.Num() - 1)].Key);
		}
		while (Company.Actions > 0)
		{
			int32 Bruised = 0;
			TArray<FString> Trainable;
			for (const FHeroRecord& H : Company.Heroes)
			{
				Bruised += H.bBruised ? 1 : 0;
				if (Company.CanTrain(H.Key))
				{
					Trainable.Add(H.Key);
				}
			}
			const TArray<int32> Talks = Company.OpenTalks(Data);
			if (Who.bPlansCamp)
			{
				Trainable.StableSort([&](const FString& A, const FString& B) { return Company.Hero(A)->Level * 100 + Company.Hero(A)->XP < Company.Hero(B)->Level * 100 + Company.Hero(B)->XP; });
				if ((Bruised > 0 && Company.Rest()) || (Talks.Num() > 0 && Company.Actions == 1 && Company.Talk(Data, Talks[0])) || (Trainable.Num() > 0 && Company.Train(FString(Trainable[0]))))
				{
					continue;
				}
				break;
			}
			const int32 Roll = Mood.RandRange(0, 3);
			if (Roll == 0 ? Company.Rest() : Roll == 1 && Talks.Num() > 0 ? Company.Talk(Data, Talks[Mood.RandRange(0, Talks.Num() - 1)])
				: Trainable.Num() > 0 && Company.Train(FString(Trainable[Mood.RandRange(0, Trainable.Num() - 1)])))
			{
				continue;
			}
			if (Mood.FRand() < 0.2f)
			{
				break; // marches on with something left to do
			}
		}
		Company.BreakCamp();
	}

	bool Play(FAutomationTestBase& Test, int32 Which)
	{
		FCampaignData Data;
		FString Error;
		if (!LoadCampaignData(Data, Error))
		{
			Test.AddError(Error);
			return false;
		}
		int32 Runs = 10;
		int32 Tries = 6;
		FParse::Value(FCommandLine::Get(), TEXT("SquirrelRuns="), Runs);
		// A sweep plays Harsh at many strengths instead of every difficulty once, to see how many levels each chapter needs.
		int32 Strengths = 0;
		FParse::Value(FCommandLine::Get(), TEXT("SquirrelSweep="), Strengths);
		int32 First = 0;
		FParse::Value(FCommandLine::Get(), TEXT("SquirrelFrom="), First);
		Tries = Strengths > 0 ? 2 : Tries; // only the first try is counted, so do not linger on what is hopeless
		const FSquirrel Who = Make(Which);
		const int32 Kinds = Strengths > 0 ? Strengths : static_cast<int32>(EDifficulty::Num);
		TArray<FLog> Logs;
		TArray<FString> Errors;
		Logs.SetNum(Runs * Kinds);
		Errors.SetNum(Runs * Kinds);
		ParallelFor(Logs.Num(), [&](int32 I)
		{
			FLog& Log = Logs[I];
			const EDifficulty Difficulty = Strengths > 0 ? EDifficulty::Harsh : static_cast<EDifficulty>(I / Runs);
			const int32 Extra = First + I / Runs;
			const FString Kind = Strengths > 0 ? FString::Printf(TEXT("+%02d"), Extra) : FString(DifficultyInfo(Difficulty).Name);
			const int32 Run = I % Runs + 1;
			FCampaign Company;
			Company.Difficulty = Difficulty;
			FRandomStream Mood(Run * 1009 + Which);
			for (const FString& Name : Data.Road())
			{
				bool bWon = false;
				for (int32 Try = 1; Try <= Tries && !bWon; ++Try)
				{
					FChapter Ch;
					const int32 Seed = Run + 1000 * Try;
					if (!LoadChapterFile(Name, Seed, Ch, Errors[I]))
					{
						return;
					}
					FBattle& B = Ch.Battle;
					B.HarshLevels = Strengths > 0 ? Extra : B.HarshLevels;
					Company.Prepare(B);
					int32 Sum = 0;
					int32 Heroes = 0;
					for (const FUnit& U : B.Units)
					{
						Sum += U.IsHero() ? U.Level : 0;
						Heroes += U.IsHero() ? 1 : 0;
					}
					Log.Where = FString::Printf(TEXT("%s,%s,%d,%s,%d"), Who.Name, *Kind, Run, *Name.Replace(TEXT("Chapter"), TEXT("")).Replace(TEXT("Side0"), TEXT("S")), Try);
					int32 Used = 0;
					PlayBattle(B, Who, DifficultyInfo(Difficulty).Rewinds, Seed, Log, Used);
					bWon = B.Outcome == EOutcome::Victory;
					int32 Arts = 0;
					for (const FUnit& U : B.Units)
					{
						Arts += U.bArtUsed ? 1 : 0;
					}
					Log.Battles.Add(FString::Printf(TEXT("%s,%s,%d,%d,%d,%d,%d,%d,%.2f,%d"), *Log.Where, bWon ? TEXT("won") : B.Outcome == EOutcome::Defeat ? TEXT("lost") : TEXT("stalled"), B.Round, Heroes, HeroesDown(B),
						B.EarnedReward() ? 1 : 0, Used, Arts, static_cast<float>(Sum) / Heroes, HeroesDown(B) == Heroes ? 1 : 0));
					if (!bWon && Try == Tries)
					{
						// A person would stop here. The chapters after it still have something to tell, so let it pass.
						B.Outcome = EOutcome::Victory;
						Log.Battles.Last().ReplaceInline(TEXT(",lost,"), TEXT(",gave-up,"));
						Log.Battles.Last().ReplaceInline(TEXT(",stalled,"), TEXT(",gave-up,"));
					}
					Company.CompleteChapter(Name, B, Ch.Joins);
				}
				Camp(Company, Data, Who, Mood);
			}
		}, EParallelForFlags::Unbalanced);

		for (const FString& Why : Errors)
		{
			if (!Why.IsEmpty())
			{
				Test.AddError(Why);
				return false;
			}
		}
		const FString Folder = FPaths::ProjectSavedDir() / (Strengths > 0 ? TEXT("Squirrels/Sweep") : TEXT("Squirrels")) / Who.Name;
		const auto Write = [&](const TCHAR* Name, const TCHAR* Columns, TArray<FString> FLog::* Lines)
		{
			FString Text = FString(TEXT("squirrel,difficulty,run,chapter,try,")) + Columns + TEXT("\n");
			for (const FLog& Log : Logs)
			{
				Text += FString::Join(Log.*Lines, TEXT("\n")) + ((Log.*Lines).Num() > 0 ? TEXT("\n") : TEXT(""));
			}
			Test.TestTrue(FString(TEXT("Writes ")) + Name, FFileHelper::SaveStringToFile(Text, *(Folder + TEXT("-") + Name + TEXT(".csv")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM));
		};
		Write(TEXT("battles"), TEXT("result,rounds,heroes,retreats,bonus,rewinds,arts,level,all_out"), &FLog::Battles);
		Write(TEXT("blows"), TEXT("round,from,kind,art,to,from_stance,to_stance,damage,forced_out,undone"), &FLog::Blows);
		Write(TEXT("foes"), TEXT("round,foe,id,mode,hp,max_hp,did,walked,nearest,targets,target,stance,dealt,taken,forced_out,terrain,went_out,undone"), &FLog::Foes);
		Write(TEXT("falls"), TEXT("round,hero,by,mode,terrain,foes_near,friends_near,phase,undone"), &FLog::Falls);
		return true;
	}
}

#define SQUIRREL(Class, Name, Which) \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, "Squirrels." Name, EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter) \
	bool Class::RunTest(const FString&) { return Play(*this, Which); }

SQUIRREL(FSquirrel1, "Acorn", 1)
SQUIRREL(FSquirrel2, "Scamper", 2)
SQUIRREL(FSquirrel3, "Forager", 3)
SQUIRREL(FSquirrel4, "Hoarder", 4)
SQUIRREL(FSquirrel5, "OldGrey", 5)

#endif
