#include "Chapter.h"

#include "JsonData.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace FiveBells
{
	FUnit ReadUnit(FReader& R, const FObj& Units, const FString& Key)
	{
		FUnit U;
		const FObj* Found = nullptr;
		if (!Units->TryGetObjectField(Key, Found))
		{
			R.Fail(FString::Printf(TEXT("Unknown unit \"%s\""), *Key));
			return U;
		}
		const FObj& Obj = *Found;
		U.Key = FName(*Key);
		U.Name = R.Str(Obj, TEXT("name"), *Key);
		// Family names come first. Someone known by theirs says so with "short".
		int32 Space = INDEX_NONE;
		U.Name.FindLastChar(TEXT(' '), Space);
		U.Short = R.Str(Obj, TEXT("short"), *U.Name.Mid(Space + 1));
		U.Role = R.Str(Obj, TEXT("role"));
		U.House = R.Str(Obj, TEXT("house"));
		U.bMounted = R.Bool(Obj, TEXT("mounted"));
		U.bWader = R.Bool(Obj, TEXT("wader"));
		U.bTraveler = R.Bool(Obj, TEXT("traveler"));
		U.Temper = Pick<ETemper>(R, R.Str(Obj, TEXT("temper")), { { TEXT("cunning"), ETemper::Cunning }, { TEXT("steadfast"), ETemper::Steadfast }, { TEXT("bold"), ETemper::Bold },
			{ TEXT("wary"), ETemper::Wary }, { TEXT("drilled"), ETemper::Drilled } }, ETemper::Cunning);
		U.Trait = Pick<ETrait>(R, R.Str(Obj, TEXT("trait")), { { TEXT("shield"), ETrait::Shield }, { TEXT("duel"), ETrait::Duel }, { TEXT("drum"), ETrait::Drum } }, ETrait::None);

		const TArray<int32> Stats = R.Ints(R.Array(Obj, TEXT("stats")), FStats::Num + 1, Key + TEXT(" stats"));
		const TArray<int32> Growth = R.Ints(R.Array(Obj, TEXT("growth")), FStats::Num, Key + TEXT(" growth"));
		for (int32 I = 0; I < FStats::Num; ++I)
		{
			U.Stats[I] = Stats[I];
			U.Growth[I] = Growth[I];
			U.GrowthAcc[I] = 50;
		}
		U.Move = Stats[FStats::Num];
		U.HP = U.Stats.MaxHP;

		const FObj* Art = nullptr;
		if (Obj->TryGetObjectField(TEXT("art"), Art))
		{
			U.Art.Name = R.Str(*Art, TEXT("name"));
			U.Art.Text = R.Str(*Art, TEXT("text"));
			U.Art.Kind = Pick<EArt>(R, R.Str(*Art, TEXT("kind")), { { TEXT("rally"), EArt::Rally }, { TEXT("brace"), EArt::Brace }, { TEXT("keen"), EArt::Keen },
				{ TEXT("swift"), EArt::Swift }, { TEXT("mend"), EArt::Mend }, { TEXT("pin"), EArt::Pin }, { TEXT("shove"), EArt::Shove }, { TEXT("swap"), EArt::Swap }, { TEXT("expose"), EArt::Expose }, { TEXT("encore"), EArt::Encore }, { TEXT("hush"), EArt::Hush }, { TEXT("lure"), EArt::Lure }, { TEXT("parley"), EArt::Parley }, { TEXT("cure"), EArt::Cure }, { TEXT("riddle"), EArt::Riddle }, { TEXT("flood"), EArt::Flood }, { TEXT("offbeat"), EArt::Offbeat } }, EArt::None);
			U.Art.Amount = R.Int(*Art, TEXT("amount"));
			U.Art.Range = R.Int(*Art, TEXT("range"));
			const bool bAmount = U.Art.Kind == EArt::Brace || U.Art.Kind == EArt::Keen || U.Art.Kind == EArt::Mend || U.Art.Kind == EArt::Shove || U.Art.Kind == EArt::Swap || U.Art.Kind == EArt::Expose || U.Art.Kind == EArt::Hush;
			const bool bRange = U.Art.Kind != EArt::Keen && U.Art.Kind != EArt::Swift && U.Art.Kind != EArt::Hush;
			if (U.Art.Kind == EArt::None || U.Art.Name.IsEmpty() || U.Art.Text.IsEmpty() || (bAmount ? U.Art.Amount < 1 : U.Art.Amount != 0)
				|| (bRange ? U.Art.Range < 1 : U.Art.Range != 0) || (U.Art.Kind == EArt::Shove && U.Art.Range != 1))
			{
				R.Fail(Key + TEXT(" has an art with a missing, unused or wrong field"));
			}
		}

		if (R.Bool(Obj, TEXT("unarmed")))
		{
			U.Weapon.Name = TEXT("Unarmed");
			U.Weapon.MinRange = U.Weapon.MaxRange = 0; // reaches nobody
			return U;
		}
		const FObj* Weapon = nullptr;
		if (!Obj->TryGetObjectField(TEXT("weapon"), Weapon))
		{
			R.Fail(Key + TEXT(" has no weapon"));
			return U;
		}
		U.Weapon.Name = R.Str(*Weapon, TEXT("name"));
		U.Weapon.Might = R.Int(*Weapon, TEXT("might"));
		U.Weapon.Hit = R.Int(*Weapon, TEXT("hit"));
		U.Weapon.Crit = R.Int(*Weapon, TEXT("crit"));
		U.Weapon.bRitual = R.Bool(*Weapon, TEXT("ritual"));
		U.Weapon.bHeals = R.Bool(*Weapon, TEXT("heals"));
		if ((*Weapon)->HasField(TEXT("range")))
		{
			const TArray<int32> Range = R.Ints(R.Array(*Weapon, TEXT("range")), 2, Key + TEXT(" range"));
			U.Weapon.MinRange = Range[0];
			U.Weapon.MaxRange = Range[1];
		}
		return U;
	}

	TArray<FLine> ReadLines(FReader& R, const FObj& Obj, const TCHAR* Field)
	{
		TArray<FLine> Lines;
		for (const TSharedPtr<FJsonValue>& Value : R.Array(Obj, Field))
		{
			const FObj Line = R.Object(Value);
			Lines.Add({ R.Str(Line, TEXT("who")), R.Str(Line, TEXT("text")) });
		}
		return Lines;
	}

	namespace
	{
		void ReadMap(FReader& R, const FObj& Obj, FGrid& Grid)
		{
			static const FString Symbols = TEXT(".=BFH~Sg#WriT"); // order matches ETerrain
			for (const TSharedPtr<FJsonValue>& Value : R.Array(Obj, TEXT("map")))
			{
				const FString Row = Value->AsString();
				if (Grid.Height == 0)
				{
					Grid.Width = Row.Len();
				}
				if (Row.Len() != Grid.Width)
				{
					R.Fail(FString::Printf(TEXT("Map row %d has a different length"), Grid.Height));
					return;
				}
				for (const TCHAR C : Row)
				{
					int32 Terrain = INDEX_NONE;
					if (!Symbols.FindChar(C, Terrain))
					{
						R.Fail(FString::Printf(TEXT("Unknown map symbol '%c' in row %d"), C, Grid.Height));
						Terrain = 0;
					}
					Grid.Tiles.Add(static_cast<ETerrain>(Terrain));
				}
				++Grid.Height;
			}
			if (Grid.Tiles.IsEmpty())
			{
				R.Fail(TEXT("The map is empty"));
			}
		}

		/** A whole number of at least 1, or 0 if the field is absent. Anything else is refused. */
		int32 ReadCount(FReader& R, const FObj& Obj, const TCHAR* Field)
		{
			double Value = 0;
			if (Obj->HasField(Field) && (!Obj->HasTypedField<EJson::Number>(Field) || !Obj->TryGetNumberField(Field, Value)
				|| Value < 1 || Value > 1000 || Value != FMath::FloorToDouble(Value)))
			{
				R.Fail(FString::Printf(TEXT("The goal's \"%s\" must be a whole number of at least 1"), Field));
				return 0;
			}
			return static_cast<int32>(Value);
		}

		/** Reads one goal into B.Goal and marks the units it names. Stage counts from 1; Stages is 0 for a goal that has none. */
		void ReadOneGoal(FReader& R, const FObj& Chapter, const FObj& Obj, FBattle& B, TFunctionRef<FIntPoint(const FArr&, const FString&)> ReadTile, int32 Stage, int32 Stages)
		{
			const FString Type = R.Str(Obj, TEXT("type"));
			if (Type.IsEmpty())
			{
				R.Fail(TEXT("The goal has no type"));
				return;
			}
			FGoal& Goal = B.Goal;
			Goal.Type = Pick<EGoal>(R, Type, { { TEXT("defeat_leader"), EGoal::DefeatLeader }, { TEXT("escort"), EGoal::Escort }, { TEXT("reach"), EGoal::Reach },
				{ TEXT("survive"), EGoal::Survive }, { TEXT("protect"), EGoal::Protect },
				{ TEXT("beacons"), EGoal::Beacons }, { TEXT("take_and_escape"), EGoal::TakeAndEscape },
				{ TEXT("seize"), EGoal::Seize }, { TEXT("defeat_together"), EGoal::DefeatTogether },
				{ TEXT("intercept"), EGoal::Intercept }, { TEXT("hold_ground"), EGoal::HoldGround } }, EGoal::DefeatLeader);
			if (Stage > 1 && !Goal.CountsLeaders() && Goal.Type != EGoal::Survive && Goal.Type != EGoal::Seize)
			{
				R.Fail(FString::Printf(TEXT("A \"%s\" goal can only be the first stage"), *Type));
			}
			const bool bTimed = Goal.Type == EGoal::Survive || Goal.Type == EGoal::Protect;
			const bool bTiles = Goal.Type == EGoal::Escort || Goal.Type == EGoal::Reach;
			const bool bBeacons = Goal.Type == EGoal::Beacons;
			const bool bSeize = Goal.Type == EGoal::Seize;
			const bool bTogether = Goal.Type == EGoal::DefeatTogether;
			const bool bTake = Goal.Type == EGoal::TakeAndEscape;
			const bool bIntercept = Goal.Type == EGoal::Intercept;
			const bool bHold = Goal.Type == EGoal::HoldGround;
			const bool bAllies = Goal.Type == EGoal::Escort || Goal.Type == EGoal::Protect;

			// A field the goal does not use is a mistake in the data, not something to pass over.
			const auto Uses = [&](const TCHAR* Field, bool bUsed, bool bRequired = true)
			{
				const bool bHas = Obj->HasField(Field);
				if ((bHas && !bUsed) || (!bHas && bUsed && bRequired))
				{
					R.Fail(FString::Printf(TEXT("A \"%s\" goal %s \"%s\""), *Type, bUsed ? TEXT("needs") : TEXT("does not use"), Field));
				}
			};
			Uses(TEXT("rounds"), bTimed || bBeacons || bHold, bTimed || bHold);
			Uses(TEXT("tiles"), bTiles || bBeacons || bTake || bSeize || bIntercept || bHold);
			Uses(TEXT("within"), bTogether);
			Uses(TEXT("drains"), bSeize, false);
			Uses(TEXT("clues"), bSeize && !Obj->HasField(TEXT("drains")), false);
			Uses(TEXT("objective"), Stages > 0);
			Uses(TEXT("metals"), Stage > 1, false);
			Uses(TEXT("intro"), Stage > 1, false);
			Uses(TEXT("item"), bTake);
			Uses(TEXT("name"), bTake);
			Uses(TEXT("units"), bAllies || bIntercept);
			Uses(TEXT("unit"), Goal.Type == EGoal::Reach);
			Uses(TEXT("need"), bAllies || bBeacons || bIntercept || bHold || Goal.Type == EGoal::DefeatLeader, false);
			Goal.Need = ReadCount(R, Obj, TEXT("need"));
			Goal.Rounds = ReadCount(R, Obj, TEXT("rounds"));
			Goal.Within = ReadCount(R, Obj, TEXT("within"));
			Goal.Objective = R.Str(Obj, TEXT("objective"));
			if (Stages > 0 && Goal.Objective.IsEmpty())
			{
				R.Fail(TEXT("Every stage needs an objective in words"));
			}
			for (const TSharedPtr<FJsonValue>& Value : R.Array(Obj, TEXT("metals")))
			{
				FString House;
				if (!Value->TryGetString(House) || House.IsEmpty() || Goal.Metals.Contains(House))
				{
					R.Fail(TEXT("The metals must be the names of different houses"));
				}
				Goal.Metals.Add(House);
			}

			const auto OpenTile = [&](const TSharedPtr<FJsonValue>& Value, const TCHAR* What)
			{
				const FArr* XY = nullptr;
				const FIntPoint P = ReadTile(Value.IsValid() && Value->TryGetArray(XY) ? *XY : FArr(), What);
				if (B.Grid.Contains(P) && TerrainInfo(B.Grid.At(P)).FootCost == 0)
				{
					R.Fail(FString::Printf(TEXT("%s (%d,%d) is blocked"), What, P.X, P.Y));
				}
				return P;
			};
			for (const TSharedPtr<FJsonValue>& Value : R.Array(Obj, TEXT("tiles")))
			{
				Goal.Tiles.AddUnique(OpenTile(Value, TEXT("Goal tile")));
			}
			for (const TSharedPtr<FJsonValue>& Value : R.Array(Obj, TEXT("clues")))
			{
				if (!Value->TryGetString(Goal.Clues.AddDefaulted_GetRef()) || Goal.Clues.Last().IsEmpty())
				{
					R.Fail(TEXT("A clue needs words"));
				}
			}
			if (Goal.Clues.Num() > 0 && Goal.Clues.Num() != Goal.Tiles.Num())
			{
				R.Fail(TEXT("The goal needs one clue for each tile"));
			}
			const FArr Drains = R.Array(Obj, TEXT("drains"));
			if (Drains.Num() > 0 && Drains.Num() != Goal.Tiles.Num())
			{
				R.Fail(TEXT("The goal's drains need one list for each gate"));
			}
			for (const TSharedPtr<FJsonValue>& Value : Drains)
			{
				TArray<FIntPoint>& List = Goal.Drains.AddDefaulted_GetRef();
				const FArr* Wet = nullptr;
				for (const TSharedPtr<FJsonValue>& Tile : Value->TryGetArray(Wet) ? *Wet : FArr())
				{
					const FArr* XY = nullptr;
					const FIntPoint P = ReadTile(Tile->TryGetArray(XY) ? *XY : FArr(), TEXT("Drained tile"));
					if (B.Grid.Contains(P) && B.Grid.At(P) != ETerrain::DeepWater && B.Grid.At(P) != ETerrain::Shallows)
					{
						R.Fail(FString::Printf(TEXT("Drained tile (%d,%d) is dry already"), P.X, P.Y));
					}
					List.AddUnique(P);
				}
			}
			if (bTake)
			{
				B.ItemAt = OpenTile(Obj->TryGetField(TEXT("item")), TEXT("Item tile"));
				Goal.ItemName = R.Str(Obj, TEXT("name"));
				if (Goal.ItemName.IsEmpty())
				{
					R.Fail(TEXT("The goal's item needs a name"));
				}
			}

			const FArr Names = Goal.Type == EGoal::Reach ? FArr{ Obj->TryGetField(TEXT("unit")) } : R.Array(Obj, TEXT("units"));
			for (const TSharedPtr<FJsonValue>& Value : Names)
			{
				FString Key;
				bool bFound = false;
				if (Value.IsValid() && Value->TryGetString(Key) && !Key.IsEmpty())
				{
					for (FUnit& U : B.Units)
					{
						if (U.Key == FName(*Key) && (bAllies ? U.bAlly : bIntercept ? U.Team == ETeam::Enemy && !U.bLeader && !U.bWaiting : U.IsHero()))
						{
							U.bInGoal = bFound = true;
						}
					}
				}
				if (!bFound)
				{
					R.Fail(FString::Printf(TEXT("The goal names \"%s\", who is not one of this chapter's %s"), *Key, bAllies ? TEXT("allies") : bIntercept ? TEXT("foes") : TEXT("heroes")));
				}
			}

			if ((bTiles || bBeacons || bTake || bSeize || bIntercept || bHold) && Goal.Tiles.IsEmpty())
			{
				R.Fail(TEXT("The goal has no tiles"));
			}
			if (!R.Error.IsEmpty())
			{
				return; // the checks below need sound data
			}
			if (bBeacons || bTake || bSeize || bHold)
			{
				// Any hero may do these, so ask what the company as a whole can get to.
				TArray<FIntPoint> Wanted = Goal.Tiles;
				if (bTake)
				{
					Wanted.Insert(B.ItemAt, 0);
				}
				int32 Open = 0;
				for (const FIntPoint& P : Wanted)
				{
					bool bOpen = false;
					for (const FUnit& U : B.Units)
					{
						if (U.IsHero() && U.Pos == P && !bHold)
						{
							R.Fail(U.Name + TEXT(" already stands on a goal tile"));
						}
						bOpen |= U.IsHero() && B.Grid.Search(U, TArray<FUnit>(), MAX_int32 / 2).Cost[B.Grid.Index(P)] != INDEX_NONE;
					}
					Open += bOpen ? 1 : 0;
					if (bTake && !bOpen)
					{
						R.Fail(FString::Printf(TEXT("No hero can get to (%d,%d)"), P.X, P.Y));
					}
				}
				if (bTake && Goal.Tiles.Contains(B.ItemAt))
				{
					R.Fail(TEXT("The item already lies on an exit"));
				}
				if (!bTake && Open < B.GoalNeed())
				{
					R.Fail(FString::Printf(TEXT("The goal needs %d but only %d can be reached"), B.GoalNeed(), Open));
				}
				if (bHold && B.RewardRounds < Goal.Rounds)
				{
					R.Fail(TEXT("The bonus cannot be earned: reward_rounds is less than the rounds to hold"));
				}
				if (!bHold && Goal.Rounds > 0 && B.RewardRounds > Goal.Rounds)
				{
					R.Fail(TEXT("reward_rounds is later than the goal's last round"));
				}
				return;
			}
			int32 Able = 0;
			for (const FUnit& U : B.Units)
			{
				if (Goal.CountsLeaders() ? U.Team != ETeam::Enemy || !U.bLeader || U.bWaiting : !U.bInGoal)
				{
					continue;
				}
				if (bTiles || bIntercept)
				{
					if (Goal.Tiles.Contains(U.Pos))
					{
						R.Fail(U.Name + TEXT(" already stands on a goal tile"));
					}
					const FReach Reach = B.Grid.Search(U, TArray<FUnit>(), MAX_int32 / 2);
					if (U.Move == 0 || !Goal.Tiles.ContainsByPredicate([&](const FIntPoint& P) { return Reach.Cost[B.Grid.Index(P)] != INDEX_NONE; }))
					{
						continue; // could never get there
					}
				}
				++Able;
			}
			const int32 Need = FMath::Max(bTogether ? 2 : 1, B.GoalNeed());
			if (Goal.Type != EGoal::Survive && Able < Need)
			{
				R.Fail(FString::Printf(TEXT("The goal needs %d but only %d can meet it"), Need, Able));
			}

			if (bTimed)
			{
				// These are always won in the last round, so by default only retreats decide the bonus.
				if (!Chapter->HasField(TEXT("reward_rounds")) && Stage >= Stages)
				{
					B.RewardRounds = Goal.Rounds;
				}
				if (B.RewardRounds < Goal.Rounds + (Stage < Stages ? 1 : 0))
				{
					R.Fail(TEXT("The bonus cannot be earned: reward_rounds is less than the rounds to hold"));
				}
			}
		}
	}

	namespace
	{
		/** Reads the goal, in stages or not. Everyone must be placed already. */
		void ReadGoal(FReader& R, const FObj& Chapter, FBattle& B, TArray<TArray<FLine>>& Intros, TFunctionRef<FIntPoint(const FArr&, const FString&)> ReadTile)
		{
			// Who has not come yet decides who can be asked for.
			const auto WaitFor = [&B](int32 Stage)
			{
				for (FUnit& U : B.Units)
				{
					U.bWaiting = U.ArriveStage > Stage || U.ArriveRound > 1;
				}
			};
			WaitFor(1);
			if (!Chapter->HasField(TEXT("goal")))
			{
				if (B.GoalNeed() == 0)
				{
					R.Fail(TEXT("The chapter has no enemy leader"));
				}
			}
			else
			{
				const FObj Obj = R.Object(Chapter->TryGetField(TEXT("goal")));
				if (R.Str(Obj, TEXT("type")) != TEXT("stages"))
				{
					ReadOneGoal(R, Chapter, Obj, B, ReadTile, 1, 0);
				}
				else
				{
					const FArr Stages = R.Array(Obj, TEXT("stages"));
					if (Stages.Num() < 2)
					{
						R.Fail(TEXT("A goal in stages needs at least 2 \"stages\""));
						return;
					}
					TArray<FGoal> Goals;
					int32 Rounds = 0;
					for (int32 I = 0; I < Stages.Num(); ++I)
					{
						const FObj One = R.Object(Stages[I]);
						B.Goal = FGoal();
						WaitFor(I + 1);
						ReadOneGoal(R, Chapter, One, B, ReadTile, I + 1, Stages.Num());
						if (B.Goal.Rounds > 0 && B.Goal.Rounds <= Rounds)
						{
							R.Fail(TEXT("Rounds count from the start of the battle, so a later stage needs a later round"));
						}
						Rounds = FMath::Max(Rounds, B.Goal.Rounds);
						Intros.Add(ReadLines(R, One, TEXT("intro")));
						Goals.Add(B.Goal);
					}
					B.Goal = Goals[0];
					Goals.RemoveAt(0);
					B.Later = Goals;
					WaitFor(1);
				}
			}
			for (const FUnit& U : B.Units)
			{
				if (U.ArriveStage > B.Later.Num() + 1)
				{
					R.Fail(FString::Printf(TEXT("%s comes with stage %d, but there are only %d"), *U.Name, U.ArriveStage, B.Later.Num() + 1));
				}
			}
		}
	}

	bool LoadChapter(const FString& UnitsJson, const FString& ChapterJson, int32 Seed, FChapter& Out, FString& OutError)
	{
		FReader R;
		const FObj Units = R.Parse(UnitsJson, TEXT("Units.json"));
		const FObj Obj = R.Parse(ChapterJson, TEXT("The chapter file"));

		Out = FChapter();
		Out.Title = R.Str(Obj, TEXT("title"));
		Out.Objective = R.Str(Obj, TEXT("objective"));
		Out.Intro = ReadLines(R, Obj, TEXT("intro"));
		Out.Victory = ReadLines(R, Obj, TEXT("victory"));
		Out.Defeat = ReadLines(R, Obj, TEXT("defeat"));

		FBattle& B = Out.Battle;
		B.Random.Initialize(Seed);
		B.RewardRounds = R.Int(Obj, TEXT("reward_rounds"));
		B.RewardRetreats = R.Int(Obj, TEXT("reward_retreats"));
		if (B.RewardRetreats < 0 || B.RewardRetreats > 9)
		{
			R.Fail(TEXT("\"reward_retreats\" must be from 0 to 9"));
		}
		ReadMap(R, Obj, B.Grid);

		const auto ReadTile = [&](const FArr& Values, const FString& What)
		{
			const TArray<int32> XY = R.Ints(Values, 2, What);
			const FIntPoint P(XY[0], XY[1]);
			if (!B.Grid.Contains(P))
			{
				R.Fail(FString::Printf(TEXT("%s is off the map"), *What));
				return FIntPoint::ZeroValue;
			}
			return P;
		};

		const auto Place = [&](const TCHAR* Field, ETeam Team, bool bAlly = false)
		{
			for (const TSharedPtr<FJsonValue>& Value : R.Array(Obj, Field))
			{
				const FObj Spot = R.Object(Value);
				const FString Key = R.Str(Spot, TEXT("unit"));
				FUnit U = ReadUnit(R, Units, Key);
				U.Id = B.Units.Num();
				U.Team = Team;
				U.bAlly = bAlly;
				if (bAlly && B.Units.ContainsByPredicate([&U](const FUnit& X) { return X.IsHero() && X.Key == U.Key; }))
				{
					R.Fail(FString::Printf(TEXT("\"%s\" is both a hero and an ally"), *Key));
				}
				U.Name = R.Str(Spot, TEXT("name"), *U.Name);
				U.Pos = U.Post = ReadTile(R.Array(Spot, TEXT("at")), Key + TEXT(" position"));
				for (int32 Level = R.Int(Spot, TEXT("level"), 1); U.Level < Level;)
				{
					U.LevelUp();
				}
				U.bLeader = R.Bool(Spot, TEXT("leader"));
				U.Temper = U.bLeader && Team == ETeam::Enemy ? ETemper::Cunning : U.Temper;
				U.Group = R.Int(Spot, TEXT("group"));
				U.GuardRadius = R.Int(Spot, TEXT("radius"));
				U.ChargeRound = R.Int(Spot, TEXT("charge_round"));
				U.Stance = Pick<EStance>(R, R.Str(Spot, TEXT("stance")),
					{ { TEXT("stone"), EStance::Stone }, { TEXT("wind"), EStance::Wind }, { TEXT("tide"), EStance::Tide } }, EStance::Stone);
				U.Mode = Pick<EMode>(R, R.Str(Spot, TEXT("mode")),
					{ { TEXT("charge"), EMode::Charge }, { TEXT("zone"), EMode::Zone }, { TEXT("guard"), EMode::Guard }, { TEXT("hold"), EMode::Hold } }, EMode::Charge);
				if (Spot->HasField(TEXT("stage")))
				{
					U.ArriveStage = R.Int(Spot, TEXT("stage"));
					U.bWaiting = true;
					if (Team != ETeam::Enemy || U.ArriveStage < 2)
					{
						R.Fail(FString::Printf(TEXT("%s: only foes can come with a stage, and only from the second on"), *U.Name));
					}
				}
				if (Spot->HasField(TEXT("round")))
				{
					U.ArriveRound = R.Int(Spot, TEXT("round"));
					U.bWaiting = true;
					if (Team != ETeam::Enemy || U.ArriveRound < 2 || U.ArriveRound >= FBattle::PatienceRound)
					{
						R.Fail(FString::Printf(TEXT("%s: only foes can come in a later round, and not after round %d"), *U.Name, FBattle::PatienceRound - 1));
					}
				}
				if (B.Grid.Tiles.IsValidIndex(B.Grid.Index(U.Pos)) && ((!U.bWaiting && B.UnitAt(U.Pos)) || TerrainInfo(B.Grid.At(U.Pos)).FootCost == 0))
				{
					R.Fail(FString::Printf(TEXT("%s stands on a blocked tile (%d,%d)"), *Key, U.Pos.X, U.Pos.Y));
				}
				B.Units.Add(U);
			}
		};
		Place(TEXT("heroes"), ETeam::Player);
		Place(TEXT("allies"), ETeam::Player, true);
		Place(TEXT("foes"), ETeam::Enemy);

		for (const TSharedPtr<FJsonValue>& Value : R.Array(Obj, TEXT("bonds")))
		{
			const FObj Entry = R.Object(Value);
			TArray<int32> Ids;
			for (const TSharedPtr<FJsonValue>& Name : R.Array(Entry, TEXT("pair")))
			{
				const FName Key(*Name->AsString());
				Ids.Add(B.Units.IndexOfByPredicate([Key](const FUnit& U) { return U.IsHero() && U.Key == Key; }));
			}
			if (Ids.Num() != 2 || Ids.Contains(INDEX_NONE))
			{
				R.Fail(TEXT("A bond needs two heroes who are in this chapter"));
				continue;
			}
			B.Bonds.Add({ Ids[0], Ids[1], R.Int(Entry, TEXT("points")), 0 });
		}

		for (const TSharedPtr<FJsonValue>& Value : R.Array(Obj, TEXT("tolls")))
		{
			const FObj Entry = R.Object(Value);
			FTollEvent& Toll = B.Tolls.AddDefaulted_GetRef();
			Toll.Round = R.Int(Entry, TEXT("round"));
			Toll.Effect = Pick<EToll>(R, R.Str(Entry, TEXT("effect")),
				{ { TEXT("rising_tide"), EToll::RisingTide }, { TEXT("grave_fog"), EToll::GraveFog }, { TEXT("restless_rising"), EToll::RestlessRising },
				  { TEXT("turning"), EToll::Turning }, { TEXT("deep_ring"), EToll::DeepRing } }, EToll::GraveFog);
			for (const TSharedPtr<FJsonValue>& Tile : R.Array(Entry, TEXT("tiles")))
			{
				Toll.Tiles.Add(ReadTile(Tile->AsArray(), TEXT("Toll tile")));
			}
		}
		if (Obj->HasField(TEXT("hour")))
		{
			Out.Hour = R.Str(Obj, TEXT("hour"));
			if (!TArray<FString>{ TEXT("dawn"), TEXT("noon"), TEXT("dusk"), TEXT("night") }.Contains(Out.Hour))
			{
				R.Fail(TEXT("The hour must be dawn, noon, dusk or night, or left out"));
			}
		}
		B.HarshLevels = R.Int(Obj, TEXT("harsh_levels"), B.HarshLevels);
		if (B.HarshLevels < 0 || B.HarshLevels > 9)
		{
			R.Fail(TEXT("\"harsh_levels\" must be from 0 to 9"));
		}
		B.MercilessLevels = R.Int(Obj, TEXT("merciless_levels"), FMath::Max(B.MercilessLevels, B.HarshLevels));
		if (B.MercilessLevels < B.HarshLevels || B.MercilessLevels > 15)
		{
			R.Fail(TEXT("\"merciless_levels\" must be from \"harsh_levels\" to 15"));
		}
		if (Obj->HasField(TEXT("scroll")))
		{
			B.Prize = Pick<EScroll>(R, R.Str(Obj, TEXT("scroll")), { { TEXT("earth"), EScroll::Earth }, { TEXT("water"), EScroll::Water }, { TEXT("fire"), EScroll::Fire },
				{ TEXT("wind"), EScroll::Wind }, { TEXT("void"), EScroll::Void } }, EScroll::None);
		}
		B.UnrestedTemplate = ReadUnit(R, Units, TEXT("unrested"));
		const int32 UnrestedLevel = R.Int(Obj, TEXT("unrested_level"), 1);
		if (UnrestedLevel < 1 || UnrestedLevel > 99)
		{
			R.Fail(TEXT("\"unrested_level\" must be from 1 to 99"));
		}
		while (R.Error.IsEmpty() && B.UnrestedTemplate.Level < UnrestedLevel)
		{
			B.UnrestedTemplate.LevelUp();
		}

		for (FUnit& U : B.Units)
		{
			U.bLeader |= U.Key == FName(TEXT("sayo"));
		}
		for (const auto& Entry : Units->Values)
		{
			const FString Key(Entry.Key);
			const FObj* Traveler = nullptr;
			if (Units->TryGetObjectField(Key, Traveler) && R.Bool(*Traveler, TEXT("traveler")) && !B.Units.ContainsByPredicate([&Key](const FUnit& U) { return U.Key == FName(*Key); }))
			{
				B.Reserve.Add(ReadUnit(R, Units, Key));
			}
		}
		B.Reserve.Sort([](const FUnit& A, const FUnit& C) { return A.Key.ToString() < C.Key.ToString(); });
		if (!B.Units.ContainsByPredicate([](const FUnit& U) { return U.IsHero(); }))
		{
			R.Fail(TEXT("The chapter has no heroes"));
		}
		ReadGoal(R, Obj, B, Out.StageIntros, ReadTile);

		for (const TSharedPtr<FJsonValue>& Value : R.Array(Obj, TEXT("joins")))
		{
			const FObj Entry = R.Object(Value);
			FUnit U = ReadUnit(R, Units, R.Str(Entry, TEXT("unit")));
			for (int32 Level = R.Int(Entry, TEXT("level"), 1); U.Level < Level;)
			{
				U.LevelUp();
			}
			const auto Same = [&U](const FUnit& X) { return X.Key == U.Key; };
			if (Out.Joins.ContainsByPredicate(Same) || B.Units.ContainsByPredicate([&](const FUnit& X) { return X.IsHero() && Same(X); }))
			{
				R.Fail(FString::Printf(TEXT("\"%s\" cannot join twice"), *U.Key.ToString()));
			}
			Out.Joins.Add(U);
		}

		OutError = R.Error;
		return OutError.IsEmpty();
	}

	bool LoadChapterFile(const FString& Name, int32 Seed, FChapter& Out, FString& OutError)
	{
		const FString Dir = FPaths::ProjectContentDir() / TEXT("Data");
		FString Units, Chapter;
		if (!FFileHelper::LoadFileToString(Units, *(Dir / TEXT("Units.json")))
			|| !FFileHelper::LoadFileToString(Chapter, *(Dir / TEXT("Chapters") / Name + TEXT(".json"))))
		{
			OutError = FString::Printf(TEXT("Could not read the data for %s"), *Name);
			return false;
		}
		return LoadChapter(Units, Chapter, Seed, Out, OutError);
	}
}
