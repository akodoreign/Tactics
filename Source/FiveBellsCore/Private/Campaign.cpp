#include "Campaign.h"

#include "HAL/FileManager.h"
#include "JsonData.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace FiveBells
{
	namespace
	{
		constexpr int32 SaveVersion = 2; // 2 added the difficulty
		constexpr int32 CampActions = 2;
		constexpr int32 MostActions = 6; // however many side roads are taken from one camp
		constexpr int32 MaxLevel = 99;

		template <typename T>
		auto* FindPair(T& Bonds, const FString& A, const FString& B)
		{
			return Bonds.FindByPredicate([&](const FBondRecord& X) { return (X.A == A && X.B == B) || (X.A == B && X.B == A); });
		}

		FBondRecord& PairOf(TArray<FBondRecord>& Bonds, const FString& A, const FString& B)
		{
			if (FBondRecord* Found = FindPair(Bonds, A, B))
			{
				return *Found;
			}
			FBondRecord& New = Bonds.AddDefaulted_GetRef();
			New.A = A;
			New.B = B;
			return New;
		}

		FHeroRecord* FindHero(TArray<FHeroRecord>& Heroes, const FString& Key)
		{
			return Heroes.FindByPredicate([&](const FHeroRecord& H) { return H.Key == Key; });
		}

		// Names lose their case in some builds; data ids are always lower case.
		FString KeyOf(const FUnit& U) { return U.Key.ToString().ToLower(); }

		void Restore(FUnit& U, const FHeroRecord& Record)
		{
			while (U.Level < Record.Level)
			{
				U.LevelUp();
			}
			U.XP = Record.XP;
			U.bBruised = Record.bBruised;
			U.Stats.MaxHP -= U.bBruised ? BruisePenalty(U.Stats.MaxHP) : 0;
			U.HP = U.Stats.MaxHP;
		}

		/** Reads a save strictly: a missing field or a wrong value spoils the whole file. */
		struct FStrict
		{
			bool bOk = true;

			int32 Int(const FObj& Obj, const TCHAR* Field, int32 Min, int32 Max)
			{
				double Value = 0;
				if (!Obj->HasTypedField<EJson::Number>(Field) || !Obj->TryGetNumberField(Field, Value) || Value < Min || Value > Max || Value != FMath::FloorToDouble(Value))
				{
					bOk = false;
					return Min;
				}
				return static_cast<int32>(Value);
			}

			bool Bool(const FObj& Obj, const TCHAR* Field)
			{
				bool bValue = false;
				bOk &= Obj->HasTypedField<EJson::Boolean>(Field) && Obj->TryGetBoolField(Field, bValue);
				return bValue;
			}

			FString Text(const TSharedPtr<FJsonValue>& Value)
			{
				FString Out;
				bOk &= Value.IsValid() && Value->Type == EJson::String && Value->TryGetString(Out) && !Out.IsEmpty();
				return Out;
			}

			FArr Array(const FObj& Obj, const TCHAR* Field)
			{
				const FArr* Value = nullptr;
				if (!Obj->TryGetArrayField(Field, Value))
				{
					bOk = false;
					return FArr();
				}
				return *Value;
			}

			FObj Object(const TSharedPtr<FJsonValue>& Value)
			{
				const FObj* Obj = nullptr;
				if (Value.IsValid() && Value->TryGetObject(Obj))
				{
					return *Obj;
				}
				bOk = false;
				return MakeShared<FJsonObject>();
			}
		};
	}

	const FDifficultyInfo& DifficultyInfo(EDifficulty Difficulty)
	{
		static const FDifficultyInfo Table[] = {
			{ TEXT("Gentle"), TEXT("gentle"), TEXT("Foes have less health and miss more often. 5 rewinds in each battle."), 80, -15, 5 },
			{ TEXT("Steady"), TEXT("steady"), TEXT("Every battle as it was meant. 3 rewinds."), 100, 0, 3 },
			{ TEXT("Harsh"), TEXT("harsh"), TEXT("Foes are more experienced. 1 rewind."), 100, 0, 1 },
			{ TEXT("Merciless"), TEXT("merciless"), TEXT("Foes are veterans. For those who plan the enemy's turn as well as their own. 1 rewind."), 100, 0, 1 },
		};
		static_assert(UE_ARRAY_COUNT(Table) == static_cast<int32>(EDifficulty::Num));
		return Table[static_cast<int32>(Difficulty)];
	}

	int32 BruisePenalty(int32 MaxHP)
	{
		return FMath::Max(2, MaxHP / 10);
	}

	FString FCampaign::NextChapter(const FCampaignData& Data) const
	{
		if (!Side.IsEmpty())
		{
			return Side;
		}
		const FString* Next = Data.Chapters.FindByPredicate([this](const FString& Name) { return !Completed.Contains(Name); });
		return Next ? *Next : FString();
	}

	bool FCampaign::HasEnded(const FCampaignData& Data) const
	{
		return !Data.Ending.After.IsEmpty() && Completed.Contains(Data.Ending.After);
	}

	const FHeroRecord* FCampaign::Hero(const FString& Key) const
	{
		return Heroes.FindByPredicate([&](const FHeroRecord& H) { return H.Key == Key; });
	}

	int32 FCampaign::BondPoints(const FString& A, const FString& B) const
	{
		const FBondRecord* Bond = FindPair(Bonds, A, B);
		return Bond ? Bond->Points : 0;
	}

	bool FCampaign::CanRest() const
	{
		return bCamping && Actions > 0 && Heroes.ContainsByPredicate([](const FHeroRecord& H) { return H.bBruised; });
	}

	bool FCampaign::CanTrain(const FString& Key) const
	{
		const FHeroRecord* H = Hero(Key);
		return bCamping && Actions > 0 && H && !H->bBruised && !H->bTrained && H->Level < MaxLevel;
	}

	int32 FCampaign::TrainXP(const FString& Key) const
	{
		const FHeroRecord* H = Hero(Key);
		const bool bBehind = H && Heroes.ContainsByPredicate([H](const FHeroRecord& Other) { return Other.Level > H->Level; });
		return bBehind ? 60 : 40;
	}

	TArray<int32> FCampaign::OpenTalks(const FCampaignData& Data) const
	{
		TArray<int32> Open;
		TArray<FBondRecord> Passed; // counts each pair's scenes on the way through the list
		for (int32 I = 0; bCamping && I < Data.Talks.Num(); ++I)
		{
			const FTalk& Scene = Data.Talks[I];
			const int32 Place = PairOf(Passed, Scene.A, Scene.B).TalksSeen++;
			const FBondRecord* Bond = FindPair(Bonds, Scene.A, Scene.B);
			if (Hero(Scene.A) && Hero(Scene.B) && Place == (Bond ? Bond->TalksSeen : 0) && !(Bond && Bond->bTalked))
			{
				Open.Add(I);
			}
		}
		return Open;
	}

	TArray<FString> FCampaignData::Road() const
	{
		TArray<FString> All;
		for (const FString& Name : Chapters)
		{
			All.Add(Name);
			for (const FSideRoad& Way : Sides)
			{
				if (Way.After == Name)
				{
					All.Add(Way.Chapter);
				}
			}
		}
		return All;
	}

	TArray<int32> FCampaign::OpenSides(const FCampaignData& Data) const
	{
		TArray<int32> Open;
		for (int32 I = 0; bCamping && Side.IsEmpty() && !HasEnded(Data) && I < Data.Sides.Num(); ++I)
		{
			if (Completed.Contains(Data.Sides[I].After) && !Completed.Contains(Data.Sides[I].Chapter))
			{
				Open.Add(I);
			}
		}
		return Open;
	}

	bool FCampaign::TakeSide(const FCampaignData& Data, int32 Index)
	{
		if (!OpenSides(Data).Contains(Index))
		{
			return false;
		}
		Side = Data.Sides[Index].Chapter;
		return true;
	}

	bool FCampaign::AskAlong(const FString& Key)
	{
		const FHeroRecord* H = Hero(Key);
		if (!bCamping || Companion == Key || (!Key.IsEmpty() && !(H && H->bTraveler)))
		{
			return false;
		}
		Companion = Key;
		return true;
	}

	EScroll FCampaign::ScrollOf(const FString& Key) const
	{
		const FScrollRecord* Carried = Scrolls.FindByPredicate([&Key](const FScrollRecord& S) { return !Key.IsEmpty() && S.Bearer == Key; });
		return Carried ? Carried->Kind : EScroll::None;
	}

	bool FCampaign::GiveScroll(EScroll Kind, const FString& Key)
	{
		FScrollRecord* Given = Scrolls.FindByPredicate([Kind](const FScrollRecord& S) { return S.Kind == Kind; });
		if (!bCamping || !Given || (!Key.IsEmpty() && !Hero(Key)) || Given->Bearer == Key)
		{
			return false;
		}
		for (FScrollRecord& Other : Scrolls)
		{
			if (!Key.IsEmpty() && Other.Bearer == Key)
			{
				Other.Bearer = Given->Bearer;
			}
		}
		Given->Bearer = Key;
		return true;
	}

	bool FCampaign::LeaveSide()
	{
		const bool bWas = !Side.IsEmpty();
		Side.Reset();
		return bWas;
	}

	bool FCampaign::CompleteChapter(const FString& Name, const FBattle& Battle, const TArray<FUnit>& Joins)
	{
		if (Battle.Outcome != EOutcome::Victory || Name.IsEmpty() || Completed.Contains(Name))
		{
			return false;
		}
		Completed.Add(Name);
		if (Battle.Prize != EScroll::None && !Scrolls.ContainsByPredicate([&Battle](const FScrollRecord& S) { return S.Kind == Battle.Prize; }))
		{
			Scrolls.Add({ Battle.Prize, FString() });
		}
		for (FHeroRecord& H : Heroes)
		{
			H.bTrained = false;
		}
		for (FBondRecord& Bond : Bonds)
		{
			Bond.bTalked = false;
		}
		for (const FUnit& U : Battle.Units)
		{
			if (!U.IsHero())
			{
				continue;
			}
			const FString Key = KeyOf(U);
			FHeroRecord* H = FindHero(Heroes, Key);
			if (!H)
			{
				H = &Heroes.AddDefaulted_GetRef();
				H->Key = Key;
				H->bTraveler = U.bTraveler;
				Companion = Companion.IsEmpty() && U.bTraveler ? Key : Companion; // whoever has just joined would like to see where this goes
			}
			H->Level = FMath::Min(U.Level, MaxLevel);
			H->XP = U.XP;
			H->bBruised = U.bBruised || U.bRetreated;
		}
		for (const FUnit& U : Joins)
		{
			if (!FindHero(Heroes, KeyOf(U)))
			{
				FHeroRecord& H = Heroes.AddDefaulted_GetRef();
				H.Key = KeyOf(U);
				H.bTraveler = U.bTraveler;
				H.Level = FMath::Min(U.Level, MaxLevel);
			}
		}
		for (const FBond& Bond : Battle.Bonds)
		{
			const FUnit& A = Battle.Units[Bond.A];
			const FUnit& B = Battle.Units[Bond.B];
			if (A.IsHero() && B.IsHero())
			{
				PairOf(Bonds, KeyOf(A), KeyOf(B)).Points = Bond.Points;
			}
		}
		bCamping = true;
		const int32 Kept = Side == Name ? Actions : 0; // a side road starts from camp, and the evening is not over
		Side.Reset();
		Actions = FMath::Min(MostActions, Kept + CampActions + (Battle.EarnedReward() ? 1 : 0));
		return true;
	}

	bool FCampaign::Rest()
	{
		if (!CanRest())
		{
			return false;
		}
		for (FHeroRecord& H : Heroes)
		{
			H.bBruised = false;
		}
		--Actions;
		return true;
	}

	bool FCampaign::Train(const FString& Key)
	{
		if (!CanTrain(Key))
		{
			return false;
		}
		const int32 Gain = TrainXP(Key);
		FHeroRecord& H = *FindHero(Heroes, Key);
		H.XP += Gain;
		H.Level += H.XP / 100;
		H.XP %= 100;
		H.bTrained = true;
		--Actions;
		return true;
	}

	bool FCampaign::Talk(const FCampaignData& Data, int32 Index)
	{
		if (Actions <= 0 || !OpenTalks(Data).Contains(Index))
		{
			return false;
		}
		FBondRecord& Bond = PairOf(Bonds, Data.Talks[Index].A, Data.Talks[Index].B);
		Bond.Points += TalkPoints;
		++Bond.TalksSeen;
		Bond.bTalked = true;
		--Actions;
		return true;
	}

	bool FCampaign::BreakCamp()
	{
		if (!bCamping)
		{
			return false;
		}
		bCamping = false;
		Actions = 0;
		return true;
	}

	void FCampaign::Prepare(FBattle& Battle) const
	{
		const FDifficultyInfo& Level = DifficultyInfo(Difficulty);
		// Side roads make a strong company. Here its foes keep up with it: all the way on Merciless, and half of it on Harsh.
		int32 Grown = 0;
		int32 Known = 0;
		for (const FUnit& U : Battle.Units)
		{
			const FHeroRecord* H = U.IsHero() ? Hero(KeyOf(U)) : nullptr;
			Known += H ? 1 : 0;
			Grown += H ? FMath::Max(0, H->Level - U.Level) : 0;
		}
		const int32 Lead = Known > 0 ? Grown / Known : 0;
		const int32 Ahead = Difficulty == EDifficulty::Harsh ? Battle.HarshLevels + Lead / 2 : Difficulty == EDifficulty::Merciless ? Battle.MercilessLevels + Lead : 0;
		const auto Harden = [&Level, Ahead](FUnit& U)
		{
			for (int32 I = 0; I < Ahead; ++I)
			{
				U.LevelUp();
			}
			U.Stats.MaxHP = FMath::Max(1, U.Stats.MaxHP * Level.FoeHealth / 100);
			U.HP = U.Stats.MaxHP;
			U.Weapon.Hit += Level.FoeHit;
		};
		if (!Companion.IsEmpty() && Side.IsEmpty())
		{
			Battle.BringAlong(FName(*Companion));
		}
		Battle.Reserve.Reset();
		Harden(Battle.UnrestedTemplate);
		TMap<FString, int32> Ids;
		for (FUnit& U : Battle.Units)
		{
			if (U.IsHero())
			{
				Ids.Add(KeyOf(U), U.Id);
				if (const FHeroRecord* H = Hero(KeyOf(U)))
				{
					Restore(U, *H);
				}
				U.Scroll = ScrollOf(KeyOf(U));
			}
			else if (U.Team == ETeam::Enemy || U.Team == ETeam::Unrested)
			{
				Harden(U);
			}
		}
		for (const FBondRecord& Record : Bonds)
		{
			const int32* A = Ids.Find(Record.A);
			const int32* B = Ids.Find(Record.B);
			if (!A || !B)
			{
				continue;
			}
			// A chapter may say how well two heroes know each other by then. The higher count wins.
			FBond* Bond = Battle.Bonds.FindByPredicate([A, B](const FBond& X) { return (X.A == *A && X.B == *B) || (X.A == *B && X.B == *A); });
			if (!Bond)
			{
				Bond = &Battle.Bonds.AddDefaulted_GetRef();
				Bond->A = *A;
				Bond->B = *B;
			}
			Bond->Points = FMath::Max(Bond->Points, Record.Points);
		}
	}

	TArray<FEndingPage> EndingPages(const FCampaign& Campaign, const FEnding& Ending, const TArray<FUnit>& Roster)
	{
		constexpr int32 PerPage = 5;
		const auto Seat = [&Roster](const FString& Key) { return Roster.IndexOfByPredicate([&](const FUnit& U) { return KeyOf(U) == Key; }); };
		TArray<FBond> Bonds;
		for (const FBondRecord& Record : Campaign.Bonds)
		{
			Bonds.Add({ Seat(Record.A), Seat(Record.B), Record.Points, 0 });
		}
		const TArray<FString> Houses = HousesBound(Roster, Bonds);

		TArray<FEndingPage> Pages;
		FEndingPage Metals{ TEXT("What went into the bell"), {} };
		for (const FMetal& Metal : Ending.Metals)
		{
			Metals.Lines.Add(Metal.Kept.IsEmpty() || Houses.Contains(Metal.House) ? Metal.Given : Metal.Kept);
		}
		if (Metals.Lines.Num() > 0)
		{
			Pages.Add(Metals);
		}

		int32 Told = 0;
		for (const FLine& Epilogue : Ending.Epilogues)
		{
			if (Seat(Epilogue.Who) == INDEX_NONE)
			{
				continue;
			}
			if (Told++ % PerPage == 0)
			{
				Pages.Add({ TEXT("Afterwards"), {} });
			}
			Pages.Last().Lines.Add(Epilogue.Text);
		}
		Told = 0;
		for (const FTogether& Two : Ending.Together)
		{
			if (Seat(Two.A) != INDEX_NONE && Seat(Two.B) != INDEX_NONE && BondRankAt(Campaign.BondPoints(Two.A, Two.B)) >= 2)
			{
				if (Told++ % PerPage == 0)
				{
					Pages.Add({ TEXT("Together"), {} });
				}
				Pages.Last().Lines.Add(Two.Text);
			}
		}
		Pages.Add({ Ending.Title, { Ending.Last } });
		return Pages;
	}

	bool ReadCampaignData(const FString& Json, FCampaignData& Out, FString& OutError)
	{
		FReader R;
		const FObj Obj = R.Parse(Json, TEXT("Campaign.json"));
		Out = FCampaignData();
		for (const TSharedPtr<FJsonValue>& Value : R.Array(Obj, TEXT("chapters")))
		{
			Out.Chapters.AddUnique(Value->AsString());
		}
		if (Out.Chapters.IsEmpty())
		{
			R.Fail(TEXT("Campaign.json lists no chapters"));
		}
		for (const TSharedPtr<FJsonValue>& Value : R.Array(Obj, TEXT("sides")))
		{
			const FObj Entry = R.Object(Value);
			const FSideRoad Way{ R.Str(Entry, TEXT("chapter")), R.Str(Entry, TEXT("after")), R.Str(Entry, TEXT("text")) };
			if (Way.Chapter.IsEmpty() || Way.Text.IsEmpty() || !Out.Chapters.Contains(Way.After) || Out.Chapters.Contains(Way.Chapter)
				|| Out.Sides.ContainsByPredicate([&Way](const FSideRoad& X) { return X.Chapter == Way.Chapter; }))
			{
				R.Fail(TEXT("A side road needs a chapter of its own, a text, and a chapter it comes after"));
			}
			Out.Sides.Add(Way);
		}
		for (const TSharedPtr<FJsonValue>& Value : R.Array(Obj, TEXT("talks")))
		{
			const FObj Entry = R.Object(Value);
			const FArr Pair = R.Array(Entry, TEXT("pair"));
			FTalk& Scene = Out.Talks.AddDefaulted_GetRef();
			Scene.Lines = ReadLines(R, Entry, TEXT("lines"));
			if (Pair.Num() == 2)
			{
				Scene.A = Pair[0]->AsString();
				Scene.B = Pair[1]->AsString();
			}
			if (Scene.A.IsEmpty() || Scene.B.IsEmpty() || Scene.A == Scene.B || Scene.Lines.IsEmpty())
			{
				R.Fail(TEXT("A talk needs two different heroes and at least one line"));
			}
		}
		const auto ReadEnding = [&R](const FObj& Entry, FEnding& Ending)
		{
			Ending.After = R.Str(Entry, TEXT("after"));
			Ending.Title = R.Str(Entry, TEXT("title"));
			Ending.Lines = ReadLines(R, Entry, TEXT("lines"));
			Ending.Last = R.Str(Entry, TEXT("last"));
			bool bWhole = !Ending.After.IsEmpty() && !Ending.Title.IsEmpty() && !Ending.Last.IsEmpty() && Ending.Lines.Num() > 0;
			for (const TSharedPtr<FJsonValue>& Value : R.Array(Entry, TEXT("metals")))
			{
				const FObj Metal = R.Object(Value);
				Ending.Metals.Add({ R.Str(Metal, TEXT("house")), R.Str(Metal, TEXT("given")), R.Str(Metal, TEXT("kept")) });
				bWhole &= !Ending.Metals.Last().House.IsEmpty() && !Ending.Metals.Last().Given.IsEmpty();
			}
			for (const TSharedPtr<FJsonValue>& Value : R.Array(Entry, TEXT("together")))
			{
				const FObj Two = R.Object(Value);
				const TArray<TSharedPtr<FJsonValue>> Pair = R.Array(Two, TEXT("pair"));
				FTogether& New = Ending.Together.AddDefaulted_GetRef();
				New.Text = R.Str(Two, TEXT("text"));
				bWhole &= Pair.Num() == 2 && Pair[0]->TryGetString(New.A) && Pair[1]->TryGetString(New.B) && !New.Text.IsEmpty();
			}
			for (const TSharedPtr<FJsonValue>& Value : R.Array(Entry, TEXT("epilogues")))
			{
				const FObj Epilogue = R.Object(Value);
				Ending.Epilogues.Add({ R.Str(Epilogue, TEXT("hero")), R.Str(Epilogue, TEXT("text")) });
				bWhole &= !Ending.Epilogues.Last().Who.IsEmpty() && !Ending.Epilogues.Last().Text.IsEmpty();
			}
			if (!bWhole)
			{
				R.Fail(TEXT("The ending has an empty field"));
			}
		};
		for (const TSharedPtr<FJsonValue>& Value : R.Array(Obj, TEXT("parts")))
		{
			FEnding& Part = Out.Parts.AddDefaulted_GetRef();
			ReadEnding(R.Object(Value), Part);
			if (!Out.Chapters.Contains(Part.After) || Out.Chapters.Last() == Part.After)
			{
				R.Fail(TEXT("A part closes after a chapter that is not the last"));
			}
		}
		if (Obj->HasField(TEXT("ending")))
		{
			ReadEnding(R.Object(Obj->TryGetField(TEXT("ending"))), Out.Ending);
			// Anything after the closing chapter could never be played.
			if (Out.Chapters.Contains(Out.Ending.After) && Out.Chapters.Last() != Out.Ending.After)
			{
				R.Fail(TEXT("The ending must follow the last chapter"));
			}
		}
		OutError = R.Error;
		return OutError.IsEmpty();
	}

	bool LoadCampaignData(FCampaignData& Out, FString& OutError)
	{
		FString Json;
		if (!FFileHelper::LoadFileToString(Json, *(FPaths::ProjectContentDir() / TEXT("Data/Campaign.json"))))
		{
			OutError = TEXT("Could not read Campaign.json");
			return false;
		}
		return ReadCampaignData(Json, Out, OutError);
	}

	bool LoadRoster(const FCampaign& Campaign, TArray<FUnit>& Out, FString& OutError)
	{
		Out.Reset();
		FString Json;
		if (!FFileHelper::LoadFileToString(Json, *(FPaths::ProjectContentDir() / TEXT("Data/Units.json"))))
		{
			OutError = TEXT("Could not read Units.json");
			return false;
		}
		FReader R;
		const FObj Units = R.Parse(Json, TEXT("Units.json"));
		for (const FHeroRecord& Record : Campaign.Heroes)
		{
			if (!Units->HasField(Record.Key))
			{
				continue;
			}
			FUnit U = ReadUnit(R, Units, Record.Key);
			Restore(U, Record);
			U.Id = Out.Num();
			U.bLeader = Record.Key == TEXT("sayo");
			Out.Add(U);
		}
		OutError = R.Error;
		return OutError.IsEmpty();
	}

	FString CampaignToJson(const FCampaign& Campaign)
	{
		const FObj Root = MakeShared<FJsonObject>();
		Root->SetNumberField(TEXT("version"), SaveVersion);
		Root->SetStringField(TEXT("difficulty"), DifficultyInfo(Campaign.Difficulty).Key);

		FArr Completed, Heroes, Bonds;
		for (const FString& Name : Campaign.Completed)
		{
			Completed.Add(MakeShared<FJsonValueString>(Name));
		}
		for (const FHeroRecord& H : Campaign.Heroes)
		{
			const FObj Obj = MakeShared<FJsonObject>();
			Obj->SetStringField(TEXT("unit"), H.Key);
			Obj->SetNumberField(TEXT("level"), H.Level);
			Obj->SetNumberField(TEXT("xp"), H.XP);
			Obj->SetBoolField(TEXT("bruised"), H.bBruised);
			Obj->SetBoolField(TEXT("trained"), H.bTrained);
			if (H.bTraveler)
			{
				Obj->SetBoolField(TEXT("traveler"), true);
			}
			Heroes.Add(MakeShared<FJsonValueObject>(Obj));
		}
		for (const FBondRecord& Bond : Campaign.Bonds)
		{
			const FObj Obj = MakeShared<FJsonObject>();
			Obj->SetArrayField(TEXT("pair"), { MakeShared<FJsonValueString>(Bond.A), MakeShared<FJsonValueString>(Bond.B) });
			Obj->SetNumberField(TEXT("points"), Bond.Points);
			Obj->SetNumberField(TEXT("talks_seen"), Bond.TalksSeen);
			Obj->SetBoolField(TEXT("talked"), Bond.bTalked);
			Bonds.Add(MakeShared<FJsonValueObject>(Obj));
		}
		Root->SetArrayField(TEXT("completed"), Completed);
		Root->SetBoolField(TEXT("camping"), Campaign.bCamping);
		Root->SetNumberField(TEXT("actions"), Campaign.Actions);
		if (!Campaign.Companion.IsEmpty())
		{
			Root->SetStringField(TEXT("companion"), Campaign.Companion);
		}
		if (Campaign.Scrolls.Num() > 0)
		{
			FArr Scrolls;
			for (const FScrollRecord& S : Campaign.Scrolls)
			{
				const FObj Obj = MakeShared<FJsonObject>();
				Obj->SetNumberField(TEXT("scroll"), static_cast<int32>(S.Kind));
				Obj->SetStringField(TEXT("bearer"), S.Bearer);
				Scrolls.Add(MakeShared<FJsonValueObject>(Obj));
			}
			Root->SetArrayField(TEXT("scrolls"), Scrolls);
		}
		if (!Campaign.Side.IsEmpty())
		{
			Root->SetStringField(TEXT("side"), Campaign.Side);
		}
		Root->SetArrayField(TEXT("heroes"), Heroes);
		Root->SetArrayField(TEXT("bonds"), Bonds);

		FString Json;
		FJsonSerializer::Serialize(Root.ToSharedRef(), TJsonWriterFactory<>::Create(&Json));
		return Json;
	}

	bool CampaignFromJson(const FString& Json, FCampaign& Out, bool& bOutNewer)
	{
		bOutNewer = false;
		FObj Root;
		if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) || !Root.IsValid())
		{
			return false;
		}
		FStrict R;
		const int32 Version = R.Int(Root, TEXT("version"), 1, MAX_int32);
		if (!R.bOk || Version > SaveVersion)
		{
			bOutNewer = R.bOk;
			return false;
		}

		FCampaign C;
		if (Version >= 2) // version 1 had no choice, and played as Steady does
		{
			const FString Key = R.Text(Root->TryGetField(TEXT("difficulty")));
			int32 Found = 0;
			while (Found < static_cast<int32>(EDifficulty::Num) && Key != DifficultyInfo(static_cast<EDifficulty>(Found)).Key)
			{
				++Found;
			}
			if (Found == static_cast<int32>(EDifficulty::Num))
			{
				return false;
			}
			C.Difficulty = static_cast<EDifficulty>(Found);
		}
		for (const TSharedPtr<FJsonValue>& Value : R.Array(Root, TEXT("completed")))
		{
			C.Completed.AddUnique(R.Text(Value));
		}
		C.bCamping = R.Bool(Root, TEXT("camping"));
		C.Actions = R.Int(Root, TEXT("actions"), 0, MostActions);
		if (Root->HasField(TEXT("scrolls")))
		{
			for (const TSharedPtr<FJsonValue>& Value : R.Array(Root, TEXT("scrolls")))
			{
				const FObj Obj = R.Object(Value);
				FScrollRecord S;
				S.Kind = static_cast<EScroll>(R.Int(Obj, TEXT("scroll"), 1, static_cast<int32>(EScroll::Num) - 1));
				FString Bearer;
				R.bOk &= Obj->TryGetStringField(TEXT("bearer"), Bearer);
				S.Bearer = Bearer;
				R.bOk &= !C.Scrolls.ContainsByPredicate([&S](const FScrollRecord& X) { return X.Kind == S.Kind || (!S.Bearer.IsEmpty() && X.Bearer == S.Bearer); });
				C.Scrolls.Add(S);
			}
		}
		if (Root->HasField(TEXT("side")))
		{
			C.Side = R.Text(Root->TryGetField(TEXT("side")));
		}
		for (const TSharedPtr<FJsonValue>& Value : R.Array(Root, TEXT("heroes")))
		{
			const FObj Obj = R.Object(Value);
			FHeroRecord H;
			H.Key = R.Text(Obj->TryGetField(TEXT("unit")));
			H.Level = R.Int(Obj, TEXT("level"), 1, MaxLevel);
			H.XP = R.Int(Obj, TEXT("xp"), 0, 99);
			H.bBruised = R.Bool(Obj, TEXT("bruised"));
			H.bTrained = R.Bool(Obj, TEXT("trained"));
			H.bTraveler = Obj->HasField(TEXT("traveler")) && R.Bool(Obj, TEXT("traveler"));
			R.bOk &= !C.Hero(H.Key);
			C.Heroes.Add(H);
		}
		for (const TSharedPtr<FJsonValue>& Value : R.Array(Root, TEXT("bonds")))
		{
			const FObj Obj = R.Object(Value);
			const FArr Pair = R.Array(Obj, TEXT("pair"));
			if (Pair.Num() != 2)
			{
				return false;
			}
			FBondRecord Bond;
			Bond.A = R.Text(Pair[0]);
			Bond.B = R.Text(Pair[1]);
			Bond.Points = R.Int(Obj, TEXT("points"), 0, MAX_int32 / 2);
			Bond.TalksSeen = R.Int(Obj, TEXT("talks_seen"), 0, 1000);
			Bond.bTalked = R.Bool(Obj, TEXT("talked"));
			R.bOk &= Bond.A != Bond.B && !FindPair(C.Bonds, Bond.A, Bond.B);
			C.Bonds.Add(Bond);
		}
		if (Root->HasField(TEXT("companion")))
		{
			C.Companion = R.Text(Root->TryGetField(TEXT("companion")));
			R.bOk &= C.Hero(C.Companion) && C.Hero(C.Companion)->bTraveler;
		}
		if (R.bOk)
		{
			Out = C;
		}
		return R.bOk;
	}

	bool WriteSave(const FString& Path, const FCampaign& Campaign)
	{
		IFileManager& Files = IFileManager::Get();
		const FString Temp = Path + TEXT(".tmp");
		const FString Json = CampaignToJson(Campaign);
		FString Back;
		if (!FFileHelper::SaveStringToFile(Json, *Temp, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
			|| !FFileHelper::LoadFileToString(Back, *Temp) || Back != Json)
		{
			return false;
		}
		// From here on the new save is complete under one name or the other.
		if (Files.FileExists(*Path) && !Files.Move(*(Path + TEXT(".bak")), *Path))
		{
			return false;
		}
		return Files.Move(*Path, *Temp);
	}

	ELoad ReadSave(const FString& Path, FCampaign& Out, FString& OutError)
	{
		bool bFound = false;
		for (const TCHAR* Suffix : { TEXT(""), TEXT(".tmp"), TEXT(".bak") })
		{
			const FString File = Path + Suffix;
			FString Json;
			bool bNewer = false;
			if (!IFileManager::Get().FileExists(*File))
			{
				continue;
			}
			bFound = true;
			if (FFileHelper::LoadFileToString(Json, *File) && CampaignFromJson(Json, Out, bNewer))
			{
				return ELoad::Loaded;
			}
			if (bNewer)
			{
				OutError = TEXT("Your save was made by a newer version of the game.");
				return ELoad::Unreadable;
			}
		}
		if (bFound)
		{
			OutError = TEXT("Your save is damaged and could not be read.");
		}
		return bFound ? ELoad::Unreadable : ELoad::None;
	}

	bool SetSaveAside(const FString& Path)
	{
		IFileManager& Files = IFileManager::Get();
		const FString Temp = Path + TEXT(".tmp");
		const FString Backup = Path + TEXT(".bak");
		const FString Old = Path + TEXT(".old");
		for (const FString& From : { Path, Temp, Backup })
		{
			if (Files.FileExists(*From))
			{
				if (!Files.Move(*Old, *From))
				{
					return false;
				}
				break;
			}
		}
		Files.Delete(*Temp, false, false, true);
		Files.Delete(*Backup, false, false, true);
		return true;
	}
}
