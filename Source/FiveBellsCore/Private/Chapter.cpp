#include "Chapter.h"

#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace FiveBells
{
	namespace
	{
		using FObj = TSharedPtr<FJsonObject>;
		using FArr = TArray<TSharedPtr<FJsonValue>>;

		/** Collects the first problem found; later reads carry on with defaults. */
		struct FReader
		{
			FString Error;

			void Fail(const FString& Why)
			{
				if (Error.IsEmpty())
				{
					Error = Why;
				}
			}

			FObj Parse(const FString& Text, const TCHAR* What)
			{
				FObj Obj;
				const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
				if (!FJsonSerializer::Deserialize(Reader, Obj) || !Obj.IsValid())
				{
					Fail(FString::Printf(TEXT("%s is not valid JSON: %s"), What, *Reader->GetErrorMessage()));
					return MakeShared<FJsonObject>();
				}
				return Obj;
			}

			int32 Int(const FObj& Obj, const TCHAR* Field, int32 Default = 0)
			{
				int32 Value = Default;
				Obj->TryGetNumberField(Field, Value);
				return Value;
			}

			bool Bool(const FObj& Obj, const TCHAR* Field)
			{
				bool bValue = false;
				Obj->TryGetBoolField(Field, bValue);
				return bValue;
			}

			FString Str(const FObj& Obj, const TCHAR* Field, const TCHAR* Default = TEXT(""))
			{
				FString Value = Default;
				Obj->TryGetStringField(Field, Value);
				return Value;
			}

			FArr Array(const FObj& Obj, const TCHAR* Field)
			{
				const FArr* Value = nullptr;
				return Obj->TryGetArrayField(Field, Value) ? *Value : FArr();
			}

			FObj Object(const TSharedPtr<FJsonValue>& Value)
			{
				const FObj* Obj = nullptr;
				if (Value.IsValid() && Value->TryGetObject(Obj))
				{
					return *Obj;
				}
				Fail(TEXT("Expected an object"));
				return MakeShared<FJsonObject>();
			}

			TArray<int32> Ints(const FArr& Values, int32 Count, const FString& What)
			{
				TArray<int32> Out;
				for (const TSharedPtr<FJsonValue>& Value : Values)
				{
					Out.Add(static_cast<int32>(Value->AsNumber()));
				}
				if (Out.Num() != Count)
				{
					Fail(FString::Printf(TEXT("%s needs %d numbers but has %d"), *What, Count, Out.Num()));
					Out.SetNumZeroed(Count);
				}
				return Out;
			}
		};

		template <typename T>
		T Pick(FReader& R, const FString& Name, std::initializer_list<TPair<const TCHAR*, T>> Options, T Default)
		{
			if (Name.IsEmpty())
			{
				return Default;
			}
			for (const TPair<const TCHAR*, T>& Option : Options)
			{
				if (Name == Option.Key)
				{
					return Option.Value;
				}
			}
			R.Fail(FString::Printf(TEXT("Unknown name \"%s\""), *Name));
			return Default;
		}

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
			U.Role = R.Str(Obj, TEXT("role"));
			U.House = R.Str(Obj, TEXT("house"));
			U.bMounted = R.Bool(Obj, TEXT("mounted"));
			U.bWader = R.Bool(Obj, TEXT("wader"));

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

		void ReadMap(FReader& R, const FObj& Obj, FGrid& Grid)
		{
			static const FString Symbols = TEXT(".=BFH~Sg#W"); // order matches ETerrain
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

		const auto Place = [&](const TCHAR* Field, ETeam Team)
		{
			for (const TSharedPtr<FJsonValue>& Value : R.Array(Obj, Field))
			{
				const FObj Spot = R.Object(Value);
				const FString Key = R.Str(Spot, TEXT("unit"));
				FUnit U = ReadUnit(R, Units, Key);
				U.Id = B.Units.Num();
				U.Team = Team;
				U.Name = R.Str(Spot, TEXT("name"), *U.Name);
				U.Pos = U.Post = ReadTile(R.Array(Spot, TEXT("at")), Key + TEXT(" position"));
				for (int32 Level = R.Int(Spot, TEXT("level"), 1); U.Level < Level;)
				{
					U.LevelUp();
				}
				U.bLeader = R.Bool(Spot, TEXT("leader"));
				U.Group = R.Int(Spot, TEXT("group"));
				U.GuardRadius = R.Int(Spot, TEXT("radius"));
				U.ChargeRound = R.Int(Spot, TEXT("charge_round"));
				U.Stance = Pick<EStance>(R, R.Str(Spot, TEXT("stance")),
					{ { TEXT("stone"), EStance::Stone }, { TEXT("wind"), EStance::Wind }, { TEXT("tide"), EStance::Tide } }, EStance::Stone);
				U.Mode = Pick<EMode>(R, R.Str(Spot, TEXT("mode")),
					{ { TEXT("charge"), EMode::Charge }, { TEXT("zone"), EMode::Zone }, { TEXT("guard"), EMode::Guard }, { TEXT("hold"), EMode::Hold } }, EMode::Charge);
				if (B.Grid.Tiles.IsValidIndex(B.Grid.Index(U.Pos)) && (B.UnitAt(U.Pos) || TerrainInfo(B.Grid.At(U.Pos)).FootCost == 0))
				{
					R.Fail(FString::Printf(TEXT("%s stands on a blocked tile (%d,%d)"), *Key, U.Pos.X, U.Pos.Y));
				}
				B.Units.Add(U);
			}
		};
		Place(TEXT("heroes"), ETeam::Player);
		Place(TEXT("foes"), ETeam::Enemy);

		for (const TSharedPtr<FJsonValue>& Value : R.Array(Obj, TEXT("bonds")))
		{
			const FObj Entry = R.Object(Value);
			TArray<int32> Ids;
			for (const TSharedPtr<FJsonValue>& Name : R.Array(Entry, TEXT("pair")))
			{
				const FName Key(*Name->AsString());
				Ids.Add(B.Units.IndexOfByPredicate([Key](const FUnit& U) { return U.Key == Key; }));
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
		B.UnrestedTemplate = ReadUnit(R, Units, TEXT("unrested"));

		for (FUnit& U : B.Units)
		{
			U.bLeader |= U.Key == FName(TEXT("sayo"));
		}
		if (!B.Units.ContainsByPredicate([](const FUnit& U) { return U.Team == ETeam::Enemy && U.bLeader; }))
		{
			R.Fail(TEXT("The chapter has no enemy leader"));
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
