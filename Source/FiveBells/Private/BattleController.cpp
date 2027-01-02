#include "BattleController.h"

#include "Portraits.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameSound.h"
#include "HAL/FileManager.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "SBattleHud.h"
#include "UnrealClient.h"

using namespace FiveBells;

DEFINE_LOG_CATEGORY(LogFiveBells);

namespace
{
	const FLinearColor Harm(1.f, 0.36f, 0.26f);
	const FLinearColor Mend(0.5f, 1.f, 0.55f);
	const FLinearColor Note(1.f, 0.9f, 0.6f);
	constexpr float WalkTime = 0.23f;   // seconds per tile, at a run
	constexpr float RideTime = 0.17f;   // and at a trot
	constexpr float HopTime = 0.11f;    // and for a plain piece, moved as if by hand
	constexpr float StrikeTime = 0.68f;
	constexpr float ArriveTime = 0.9f;
}

ABattleController::ABattleController()
{
	bShowMouseCursor = true;
	bAutoManageActiveCameraTarget = false;
}

void ABattleController::BeginPlay()
{
	Super::BeginPlay();
	SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
	FParse::Value(FCommandLine::Get(), TEXT("AutoShot="), ShotFolder);
	SavePath = FPaths::ProjectSavedDir() / TEXT("SaveGames/Campaign.json");
	SettingsPath = FPaths::ProjectSavedDir() / TEXT("Settings.json");
	if (!ShotFolder.IsEmpty())
	{
		// The scripted tour starts clean and never touches the player's own save or settings.
		SavePath = ShotFolder / TEXT("Campaign.json");
		SettingsPath = ShotFolder / TEXT("Settings.json");
		IFileManager::Get().Delete(*SettingsPath, false, false, true);
		for (const TCHAR* Suffix : { TEXT(""), TEXT(".tmp"), TEXT(".bak"), TEXT(".old") })
		{
			IFileManager::Get().Delete(*(SavePath + Suffix), false, false, true);
		}
	}
	BattlePath = FPaths::GetPath(SavePath) / TEXT("Battle.sav");
	if (!ShotFolder.IsEmpty())
	{
		ForgetBattle(BattlePath);
	}
	LoadSettings();
	if (LoadCampaignData(Data, LoadError))
	{
		GoToTitle();
	}
	else
	{
		UE_LOG(LogFiveBells, Error, TEXT("%s"), *LoadError);
	}
	if (GetWorld()->GetGameViewport())
	{
		SAssignNew(Hud, SBattleHud).Controller(this);
		GetWorld()->GetGameViewport()->AddViewportWidgetContent(Hud.ToSharedRef());
	}
}

void ABattleController::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Hud.IsValid() && GetWorld()->GetGameViewport())
	{
		GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Hud.ToSharedRef());
	}
	Hud.Reset();
	Super::EndPlay(Reason);
}

void ABattleController::ShowStage()
{
	if (Stage)
	{
		Stage->Destroy();
	}
	Queue.Reset();
	QueueAt = 0;
	History.Reset();
	MoveUndo.Reset();
	Floaters.Reset();
	Story.Reset();
	BannerTime = 0.f;
	Selected = Target = INDEX_NONE;
	Hovered = FIntPoint(-1, -1);
	bAuto = bAskEndTurn = bAskLeave = bArtAim = false;
	Lively = INDEX_NONE;
	Spoken.Reset();
	Stage = GetWorld()->SpawnActor<ABattleStage>();
	Stage->SetHour(Chapter.Hour);
	Stage->Build(Chapter.Battle);
	SetViewTarget(Stage);
}

void ABattleController::ShowScene(const TArray<FString>& Map, const TArray<FUnit>& Units)
{
	Chapter.Hour.Reset();
	Chapter = FChapter();
	FBattle& B = Chapter.Battle;
	B.Grid.Width = Map[0].Len();
	B.Grid.Height = Map.Num();
	for (const FString& Row : Map)
	{
		for (const TCHAR C : Row)
		{
			B.Grid.Tiles.Add(C == TEXT('F') ? ETerrain::Forest : C == TEXT('H') ? ETerrain::Hill : C == TEXT('=') ? ETerrain::Road : ETerrain::Plain);
		}
	}
	B.Units = Units;
	ShowStage();
}

bool ABattleController::StartChapter(const FString& Name)
{
	int32 Seed = FMath::Rand();
	FParse::Value(FCommandLine::Get(), TEXT("BattleSeed="), Seed);
	FChapter Loaded;
	if (!LoadChapterFile(Name, Seed, Loaded, LoadError))
	{
		UE_LOG(LogFiveBells, Error, TEXT("%s: %s"), *Name, *LoadError);
		return false;
	}
	Chapter = MoveTemp(Loaded);
	Campaign.Prepare(Chapter.Battle);
	ChapterName = Name;
	RewindsLeft = DifficultyInfo(Campaign.Difficulty).Rewinds;
	ForgetBattle(BattlePath);
	bBattleSaved = true; // nothing has happened yet that could be lost
	bResultStoryShown = false;
	StageShown = 1;
	bAtCamp = false;
	bAtEnding = false;
	ShowStage();
	Story = Chapter.Intro;
	Screen = Story.Num() > 0 ? EScreen::Story : EScreen::Choosing;
	RefreshMarks();
	return true;
}

FBattleSave ABattleController::BattleNow() const
{
	FBattleSave Now;
	Now.Chapter = ChapterName;
	Now.Battle = MoveUndo.IsSet() ? MoveUndo.GetValue() : Chapter.Battle; // a move that can be undone has not happened yet
	Now.RewindsLeft = RewindsLeft;
	Now.StageShown = FMath::Min(StageShown, Now.Battle.Stage);
	for (int32 I = FMath::Max(0, History.Num() - RewindsLeft); I < History.Num(); ++I)
	{
		Now.History.Add(History[I]);
	}
	return Now;
}

void ABattleController::SaveBattle()
{
	bBattleSaved = WriteBattle(BattlePath, BattleNow(), Campaign);
}

void ABattleController::ResumeBattle()
{
	// Words come from the chapter, everything else from the battle as it was left.
	FChapter Loaded;
	if (!LoadChapterFile(LeftBattle.Chapter, 0, Loaded, LoadError))
	{
		UE_LOG(LogFiveBells, Error, TEXT("%s: %s"), *LeftBattle.Chapter, *LoadError);
		return;
	}
	Chapter = MoveTemp(Loaded);
	Chapter.Battle = LeftBattle.Battle;
	ChapterName = LeftBattle.Chapter;
	RewindsLeft = LeftBattle.RewindsLeft;
	StageShown = LeftBattle.StageShown;
	bBattleSaved = true;
	bResultStoryShown = false;
	bAtCamp = false;
	bAtEnding = false;
	ShowStage();
	History = LeftBattle.History;
	LeftBattle = FBattleSave();
	Stage->ShowGoal(Battle());
	AfterPlayback();
	if (Screen == EScreen::Choosing)
	{
		Announce(FString::Printf(TEXT("Round %d, where you left it"), Battle().Round));
	}
}

void ABattleController::StartOver()
{
	if (Screen == EScreen::Title && HasBattle())
	{
		const FString Name = LeftBattle.Chapter;
		LeftBattle = FBattleSave();
		bAskNewGame = false;
		StartChapter(Name);
	}
}

void ABattleController::Retry()
{
	StartChapter(ChapterName);
}

bool ABattleController::Save()
{
	bHasSave = WriteSave(SavePath, Campaign);
	if (!bHasSave)
	{
		UE_LOG(LogFiveBells, Error, TEXT("Could not write %s"), *SavePath);
	}
	return bHasSave;
}

void ABattleController::GoToTitle()
{
	bAtCamp = false;
	bAtEnding = false;
	bAskNewGame = false;
	FString Problem;
	const ELoad Found = ReadSave(SavePath, Campaign, Problem);
	bHasSave = Found == ELoad::Loaded;
	LeftBattle = FBattleSave();
	if (bHasSave && (!Campaign.bCamping || !Campaign.Side.IsEmpty()) && (!ReadBattle(BattlePath, Campaign, LeftBattle) || LeftBattle.Chapter != Campaign.NextChapter(Data)))
	{
		LeftBattle = FBattleSave();
	}
	const int32 Won = Campaign.Completed.Num();
	TitleNote = Found == ELoad::Unreadable ? Problem + TEXT(" A new game will keep the old file beside it.")
		: bHasSave ? FString::Printf(TEXT("%s, %d chapter%s won, %s"), DifficultyInfo(Campaign.Difficulty).Name, Won, Won == 1 ? TEXT("") : TEXT("s"), Campaign.HasEnded(Data) ? TEXT("the bell is cast") : Campaign.bCamping && Campaign.Side.IsEmpty() ? TEXT("the company is at camp")
			: HasBattle() ? *FString::Printf(TEXT("in battle, round %d"), LeftBattle.Battle.Round) : TEXT("on the road"))
		: FString();

	FCampaign Alone;
	Alone.Heroes.AddDefaulted_GetRef().Key = TEXT("sayo");
	TArray<FUnit> Kanae;
	if (!LoadRoster(Alone, Kanae, LoadError))
	{
		UE_LOG(LogFiveBells, Error, TEXT("Title: %s"), *LoadError);
		return;
	}
	for (FUnit& U : Kanae)
	{
		U.Pos = FIntPoint(4, 5);
	}
	ShowScene({ TEXT("FFFFFFFFFFF"), TEXT("FHFFFFFFFHF"), TEXT("FF.......FF"), TEXT("F...===...F"), TEXT("....===...."), TEXT("....===...."), TEXT("F...===...F"), TEXT("....===....") }, Kanae);
	Stage->DressTitle(FIntPoint(5, 4));
	Screen = EScreen::Title;
	RefreshMarks();
}

void ABattleController::ContinueGame()
{
	if (Screen != EScreen::Title || !bHasSave)
	{
		return;
	}
	bAskNewGame = false;
	const FString Next = Campaign.NextChapter(Data);
	if (Campaign.HasEnded(Data))
	{
		PlayEnding(Data.Ending);
	}
	else if ((Campaign.bCamping && Campaign.Side.IsEmpty()) || Next.IsEmpty())
	{
		OpenCamp();
	}
	else if (HasBattle())
	{
		ResumeBattle();
	}
	else
	{
		StartChapter(Next);
	}
}

void ABattleController::NewGame()
{
	bAskNewGame = Screen == EScreen::Title;
}

void ABattleController::StartNewGame(EDifficulty Difficulty)
{
	if (Screen != EScreen::Title || !bAskNewGame)
	{
		return;
	}
	bAskNewGame = false;
	if (!SetSaveAside(SavePath))
	{
		TitleNote = TEXT("The old save could not be moved aside, so nothing was changed.");
		return;
	}
	Campaign = FCampaign();
	Campaign.Difficulty = Difficulty;
	Save(); // so that even the first battle can be left
	StartChapter(Campaign.NextChapter(Data));
}

void ABattleController::QuitGame()
{
	ConsoleCommand(TEXT("quit"));
}

void ABattleController::MakeCamp()
{
	if (Screen == EScreen::Finished && Campaign.CompleteChapter(ChapterName, Battle(), Chapter.Joins))
	{
		const bool bSaved = Save();
		if (bSaved)
		{
			ForgetBattle(BattlePath);
		}
		FString Joined;
		for (const FUnit& U : Chapter.Joins)
		{
			Joined += (Joined.IsEmpty() ? TEXT("") : TEXT(" and ")) + U.Name;
		}
		const EScroll Found = Battle().Prize;
		const int32 Many = Chapter.Joins.Num();
		const FEnding* Part = Campaign.HasEnded(Data) ? &Data.Ending : Data.PartAfter(ChapterName);
		if (Part)
		{
			PlayEnding(*Part);
			if (!bSaved && Pages.Num() > 0)
			{
				// A banner would pass unseen behind the closing scene.
				Pages.Last().Lines.Add(TEXT("Your progress could not be saved."));
			}
		}
		else
		{
			OpenCamp();
		}
		if (!bSaved)
		{
			Announce(TEXT("Your progress could not be saved"));
		}
		else if (Found != EScroll::None)
		{
			Announce(FString::Printf(TEXT("Found: the %s"), ScrollName(Found)));
		}
		else if (Many > 0)
		{
			Announce(Joined + (Many > 1 ? TEXT(" join the company") : TEXT(" joins the company")));
		}
	}
}

void ABattleController::OpenCamp()
{
	FChapter Next;
	const FString NextName = Campaign.NextChapter(Data);
	NextTitle.Reset();
	if (!NextName.IsEmpty())
	{
		if (!LoadChapterFile(NextName, 0, Next, LoadError))
		{
			UE_LOG(LogFiveBells, Error, TEXT("%s: %s"), *NextName, *LoadError);
		}
		NextTitle = Next.Title;
	}
	SideTitles.Reset();
	SideOdds.Reset();
	for (const int32 Index : Campaign.OpenSides(Data))
	{
		FChapter Way;
		if (LoadChapterFile(Data.Sides[Index].Chapter, 0, Way, LoadError))
		{
			SideTitles.Add(Index, Way.Title);
			Campaign.Prepare(Way.Battle);
			FIntPoint Ours(0, 0), Theirs(0, 0); // levels, and how many
			for (const FUnit& U : Way.Battle.Units)
			{
				FIntPoint& Side = U.IsHero() ? Ours : Theirs;
				Side += U.IsHero() || U.Team == ETeam::Enemy ? FIntPoint(U.Level, 1) : FIntPoint(0, 0);
			}
			const int32 Mine = FMath::RoundToInt32(static_cast<float>(Ours.X) / FMath::Max(1, Ours.Y));
			const int32 Foes = FMath::RoundToInt32(static_cast<float>(Theirs.X) / FMath::Max(1, Theirs.Y));
			SideOdds.Add(Index, FString::Printf(TEXT("%d of yours at level %d, %d foes at level %d"), Ours.Y, Mine, Theirs.Y, Foes));
		}
	}
	if (!LoadRoster(Campaign, Roster, LoadError))
	{
		UE_LOG(LogFiveBells, Error, TEXT("Camp: %s"), *LoadError);
		return;
	}

	CampTab = 0;

	// Seats round the fire, the closest first.
	const FIntPoint Fire(5, 4);
	const FIntPoint Seats[] = { { -1, -1 }, { 1, -1 }, { -2, 0 }, { 2, 0 }, { -1, 1 }, { 1, 1 }, { 0, -2 }, { 0, 2 }, { -2, -2 }, { 2, -2 }, { -2, 2 }, { 2, 2 }, { -3, -1 }, { 3, -1 }, { -3, 1 }, { 3, 1 }, { 0, -3 }, { -1, 3 }, { 1, 3 }, { -4, 0 }, { 0, 3 }, { -2, -3 }, { 2, -3 }, { -3, 3 }, { 3, 3 } };
	TArray<FUnit> Seated = Roster;
	Seated.SetNum(FMath::Min(Seated.Num(), static_cast<int32>(UE_ARRAY_COUNT(Seats))));
	for (FUnit& U : Seated)
	{
		U.Pos = Fire + Seats[U.Id];
	}
	ShowScene({ TEXT("FFFFFFFFFFFFFF"), TEXT("FF.......FFFFF"), TEXT("F.........FFFF"), TEXT("F.........FFFF"), TEXT("...........FFF"), TEXT("F.........FFFF"), TEXT("F.........FFFF"), TEXT("FF.......FFFFF"), TEXT("FFFF..FFFFFFFF") }, Seated);
	Stage->DressCamp(Fire);
	Stage->StepBack(Roster.Num() > 18 ? 1.24f : 1.f); // the outer ring of seats is filled
	bAtCamp = true;
	Screen = EScreen::Camp;
	++CampRevision;
	RefreshMarks();
}

/** For a look at the scenes with the largest company there can be. */
void ABattleController::GatherEveryone()
{
	for (const TCHAR* Key : { TEXT("orie"), TEXT("kanbei"), TEXT("kiyo"), TEXT("chota"), TEXT("natsuko"), TEXT("rensei"), TEXT("gendo"), TEXT("shizue"), TEXT("haruki"), TEXT("mitsue"), TEXT("tamotsu"), TEXT("barge_sayo"), TEXT("yosai") })
	{
		if (!Campaign.Hero(Key))
		{
			FHeroRecord& H = Campaign.Heroes.AddDefaulted_GetRef();
			H = Campaign.Heroes[0];
			H.Key = Key;
			H.bTraveler = Campaign.Heroes.Num() > 15;
		}
	}
}

/** After a camp action: save it, then show what it did. */
void ABattleController::CampChanged(const FString& What)
{
	const bool bSaved = Save();
	LoadRoster(Campaign, Roster, LoadError);
	++CampRevision;
	Announce(bSaved ? What : TEXT("Your progress could not be saved"));
}

void ABattleController::Rest()
{
	if (Screen == EScreen::Camp && Campaign.Rest())
	{
		CampChanged(TEXT("The company sleeps. Every bruise has healed."));
	}
}

void ABattleController::Train(const FString& Hero)
{
	const int32 Gain = Campaign.TrainXP(Hero);
	const int32 Before = Campaign.Hero(Hero) ? Campaign.Hero(Hero)->Level : 0;
	if (Screen != EScreen::Camp || !Campaign.Train(Hero))
	{
		return;
	}
	const int32 Level = Campaign.Hero(Hero)->Level;
	const FUnit* U = Roster.FindByPredicate([&](const FUnit& X) { return X.Key == FName(*Hero); });
	CampChanged(FString::Printf(TEXT("%s trains: +%d XP%s"), U ? *U->Name : *Hero, Gain, Level > Before ? *FString::Printf(TEXT(", now level %d"), Level) : TEXT("")));
}

void ABattleController::Talk(int32 Index)
{
	if (Screen != EScreen::Camp || !Campaign.Talk(Data, Index))
	{
		return;
	}
	const FTalk& Scene = Data.Talks[Index];
	const int32 Points = Campaign.BondPoints(Scene.A, Scene.B);
	const int32 Rank = BondRankAt(Points);
	CampChanged(Rank > BondRankAt(Points - FCampaign::TalkPoints) ? FString::Printf(TEXT("Their bond is now rank %d"), Rank) : FString(TEXT("Their bond grows")));
	AfterStory = Banner;
	Story = Scene.Lines;
	Talkers.Reset();
	for (const FLine& Line : Story)
	{
		Talkers.AddUnique(Line.Who);
	}
	Screen = EScreen::Story;
}

void ABattleController::March()
{
	const FString Next = Campaign.NextChapter(Data);
	if (Screen == EScreen::Camp && !Next.IsEmpty() && StartChapter(Next))
	{
		Campaign.BreakCamp();
		if (!Save())
		{
			Announce(TEXT("Your progress could not be saved"));
		}
	}
}

void ABattleController::TakeSide(int32 Index)
{
	if (Screen == EScreen::Camp && Campaign.TakeSide(Data, Index))
	{
		if (!StartChapter(Campaign.Side))
		{
			Campaign.LeaveSide();
		}
		else if (!Save())
		{
			Announce(TEXT("Your progress could not be saved"));
		}
	}
}

void ABattleController::PassScroll(EScroll Kind)
{
	const FScrollRecord* Scroll = Campaign.Scrolls.FindByPredicate([Kind](const FScrollRecord& S) { return S.Kind == Kind; });
	if (Screen != EScreen::Camp || !Scroll)
	{
		return;
	}
	// Roster and Heroes stand in the same order.
	int32 To = Campaign.Heroes.IndexOfByPredicate([Scroll](const FHeroRecord& H) { return H.Key == Scroll->Bearer; }) + 1;
	while (Campaign.Heroes.IsValidIndex(To) && Campaign.ScrollOf(Campaign.Heroes[To].Key) != EScroll::None)
	{
		++To; // that one has their hands full
	}
	const FString Next = Campaign.Heroes.IsValidIndex(To) ? Campaign.Heroes[To].Key : FString();
	if (Campaign.GiveScroll(Kind, Next))
	{
		const FUnit* U = Roster.FindByPredicate([&Next](const FUnit& X) { return X.Key == FName(*Next); });
		CampChanged(U ? FString::Printf(TEXT("%s carries the %s"), *U->Short, ScrollName(Kind)) : FString::Printf(TEXT("The %s is put away"), ScrollName(Kind)));
	}
}

void ABattleController::PassCompanion()
{
	const TArray<FHeroRecord> All = Campaign.Heroes.FilterByPredicate([](const FHeroRecord& H) { return H.bTraveler; });
	const int32 Now = All.IndexOfByPredicate([this](const FHeroRecord& H) { return H.Key == Campaign.Companion; });
	const FString Next = All.IsValidIndex(Now + 1) ? All[Now + 1].Key : FString();
	if (Screen == EScreen::Camp && Campaign.AskAlong(Next))
	{
		const FUnit* U = Roster.FindByPredicate([&Next](const FUnit& X) { return X.Key == FName(*Next); });
		CampChanged(U ? U->Short + TEXT(" will come along") : FString(TEXT("The Travelers will mind the camp")));
	}
}

void ABattleController::GiveUpSide()
{
	if (IsBattle() && Campaign.LeaveSide())
	{
		const bool bSaved = Save();
		ForgetBattle(BattlePath);
		OpenCamp();
		if (!bSaved)
		{
			Announce(TEXT("Your progress could not be saved"));
		}
	}
}

void ABattleController::Zoom(float Steps)
{
	if (Stage && IsBattle())
	{
		Stage->ZoomCamera(Steps);
	}
}

void ABattleController::Turn(int32 Quarters)
{
	if (Stage && IsBattle())
	{
		Stage->TurnCamera(Quarters);
	}
}

void ABattleController::CycleZoom()
{
	if (Stage && IsBattle())
	{
		Stage->CycleZoom();
	}
}

double ABattleController::Wind() const
{
	const FBattle& B = Battle();
	int32 Hills = 0, Walls = 0;
	for (const ETerrain T : B.Grid.Tiles)
	{
		Hills += T == ETerrain::Hill ? 1 : 0;
		Walls += T == ETerrain::Wall ? 1 : 0;
	}
	const double All = FMath::Max(1, B.Grid.Tiles.Num());
	const FTollEvent* Next = IsBattle() ? B.NextToll() : nullptr;
	double Out = 1.5 + FMath::Min(1.5, 8 * Hills / All) + (Next && Next->Round == B.Round + 1 ? 1.5 : 0.0);
	Out *= 1 - FMath::Min(0.7, 2.2 * Walls / All);
	return IsBattle() && B.IsFoggy() ? Out * 0.3 : Out;
}

void ABattleController::LookAtTile(FIntPoint P)
{
	if (Stage)
	{
		Stage->FocusOn(P);
	}
}

void ABattleController::ToggleDanger()
{
	if (IsBattle())
	{
		bDanger = !bDanger;
		UGameSound::Play(this, ESound::Click);
		RefreshMarks();
	}
}

void ABattleController::UseArt()
{
	if (!CanUseArt())
	{
		return;
	}
	if (Battle().Units[Selected].Art.NeedsTarget())
	{
		bArtAim = !bArtAim;
		RefreshMarks();
		return;
	}
	ApplyArt(INDEX_NONE);
}

void ABattleController::ApplyArt(int32 Unit)
{
	SaveHistory();
	bArtAim = false;
	TArray<FBattleEvent> Events;
	Chapter.Battle.UseArt(Selected, Unit, Events);
	Play(MoveTemp(Events)); // the hero stays selected, and may still move and act
}

void ABattleController::TickLife()
{
	int32 Now = Screen == EScreen::Selected || Screen == EScreen::Aiming ? Selected : INDEX_NONE;
	const bool bTalking = Screen == EScreen::Story && !bAtEnding && Story.Num() > 0;
	if (bTalking)
	{
		const FString& Who = Story[0].Who;
		Now = Battle().Units.IndexOfByPredicate([&](const FUnit& U) { return U.Name == Who; });
		Now = Stage->Figures.IsValidIndex(Now) && Stage->Figures[Now].bVisible ? Now : INDEX_NONE;
		const FString Line = Who + Story[0].Text;
		if (Line != Spoken)
		{
			Spoken = Line;
			if (Now != INDEX_NONE)
			{
				Stage->CloseUp(Stage->Figures[Now].Home);
				Stage->ClearView(Now);
			}
		}
	}
	else if (!Spoken.IsEmpty())
	{
		Spoken.Reset();
		Stage->EndCloseUp();
	}
	if (Now != Lively && Stage->Figures.IsValidIndex(Lively) && Stage->Figures[Lively].bVisible)
	{
		Stage->Figures[Lively].Root->SetRelativeLocation(Stage->Figures[Lively].Home);
		Stage->Figures[Lively].Root->SetRelativeRotation(FRotator(0.f, LivelyYaw, 0.f));
	}
	if (Now != Lively && Stage->Figures.IsValidIndex(Now))
	{
		LivelyYaw = Stage->Figures[Now].Root->GetRelativeRotation().Yaw;
	}
	Lively = Now;
	if (Stage->Figures.IsValidIndex(Lively) && Stage->Figures[Lively].bVisible)
	{
		const FFigure& Figure = Stage->Figures[Lively];
		const float Beat = FMath::Abs(FMath::Sin(GetWorld()->GetTimeSeconds() * (bTalking ? 4.2f : 3.f)));
		if (bTalking)
		{
			Figure.Root->SetRelativeRotation(FRotator(0.f, Stage->FacingCamera(), 0.f));
		}
		Figure.Root->SetRelativeLocation(Figure.Home + FVector(0, 0, Beat * (bTalking ? 7.f : 9.f)));
	}
}

int32 ABattleController::HeroesReady() const
{
	int32 Ready = 0;
	for (const FUnit& U : Battle().Units)
	{
		Ready += U.IsHero() && Battle().CanAct(U.Id) ? 1 : 0;
	}
	return Ready;
}

void ABattleController::AskEndTurn()
{
	if (!CanEndTurn())
	{
		return;
	}
	const int32 Ready = HeroesReady();
	if (Ready > 0 && !bAskEndTurn)
	{
		bAskEndTurn = true;
		Announce(FString::Printf(TEXT("%d hero%s can still act. End turn again to go on"), Ready, Ready == 1 ? TEXT("") : TEXT("es")));
		return;
	}
	EndTurn();
}

void ABattleController::LeaveBattle()
{
	if (!IsBattle())
	{
		return;
	}
	if (!bAskLeave && !bBattleSaved)
	{
		bAskLeave = true;
		return;
	}
	CloseSettings();
	GoToTitle();
}

void ABattleController::SetupInputComponent()
{
	Super::SetupInputComponent();
	InputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &ABattleController::Click);
	InputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &ABattleController::RightClick);
	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ABattleController::Escape);
	InputComponent->BindKey(EKeys::Enter, IE_Pressed, this, &ABattleController::Confirm);
	InputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &ABattleController::WaitHere);
	InputComponent->BindKey(EKeys::E, IE_Pressed, this, &ABattleController::AskEndTurn);
	InputComponent->BindKey(EKeys::R, IE_Pressed, this, &ABattleController::Rewind);
	InputComponent->BindKey(EKeys::F, IE_Pressed, this, &ABattleController::ToggleAuto);
	InputComponent->BindKey(EKeys::One, IE_Pressed, this, &ABattleController::Stance1);
	InputComponent->BindKey(EKeys::Two, IE_Pressed, this, &ABattleController::Stance2);
	InputComponent->BindKey(EKeys::Three, IE_Pressed, this, &ABattleController::Stance3);
	InputComponent->BindKey(EKeys::MouseScrollUp, IE_Pressed, this, &ABattleController::ZoomIn);
	InputComponent->BindKey(EKeys::MouseScrollDown, IE_Pressed, this, &ABattleController::ZoomOut);
	InputComponent->BindKey(EKeys::T, IE_Pressed, this, &ABattleController::LookAtToll);
	InputComponent->BindKey(EKeys::G, IE_Pressed, this, &ABattleController::LookAtGoal);
	InputComponent->BindKey(EKeys::Q, IE_Pressed, this, &ABattleController::TurnLeft);
	InputComponent->BindKey(EKeys::C, IE_Pressed, this, &ABattleController::TurnRight);
	InputComponent->BindKey(EKeys::X, IE_Pressed, this, &ABattleController::UseArt);
	InputComponent->BindKey(EKeys::V, IE_Pressed, this, &ABattleController::ToggleDanger);
	InputComponent->BindKey(EKeys::M, IE_Pressed, this, &ABattleController::ToggleSmallMap);
	BindPad();
}

void ABattleController::NextLine()
{
	if (Screen != EScreen::Story)
	{
		return;
	}
	if (Story.Num() > 0)
	{
		Story.RemoveAt(0);
		UGameSound::Play(this, ESound::Page);
		if (bAtEnding)
		{
			RingNewBell();
		}
	}
	if (Story.IsEmpty() && bAtEnding)
	{
		Screen = EScreen::Ending;
	}
	else if (Story.IsEmpty() && bAtCamp)
	{
		Screen = EScreen::Camp;
		Announce(AfterStory);
	}
	else if (Story.IsEmpty() && StageShown > 1 && Battle().Outcome == EOutcome::Ongoing)
	{
		AfterPlayback(); // carry on where the stage began
	}
	else if (Story.IsEmpty())
	{
		Screen = Battle().Outcome == EOutcome::Ongoing ? EScreen::Choosing : EScreen::Finished;
		if (Screen == EScreen::Choosing)
		{
			Announce(TEXT("Round 1"));
		}
	}
}

void ABattleController::Click()
{
	if (Screen == EScreen::Story)
	{
		NextLine();
		return;
	}
	const FBattle& B = Battle();
	if (!Stage || !B.Grid.Contains(Hovered))
	{
		return;
	}
	const FUnit* There = B.UnitAt(Hovered);

	if (bArtAim && Screen == EScreen::Selected)
	{
		if (There && B.ArtTargets(Selected).Contains(There->Id))
		{
			ApplyArt(There->Id);
			return;
		}
		bArtAim = false;
		RefreshMarks();
		return;
	}
	if (Screen == EScreen::Choosing || Screen == EScreen::Selected || Screen == EScreen::Aiming)
	{
		if (Screen == EScreen::Aiming)
		{
			if (There && There->Id == Target)
			{
				Confirm();
				return;
			}
			Screen = EScreen::Selected;
			Target = INDEX_NONE;
		}
		if (Selected != INDEX_NONE && There && There->Id != Selected)
		{
			const FUnit& Hero = B.Units[Selected];
			if (Hero.IsHostileTo(*There))
			{
				Aim(There->Id);
				RefreshMarks();
				return;
			}
			if (Hero.Weapon.bHeals && There->HP < There->Stats.MaxHP && Hero.Weapon.Reaches(Distance(Hero.Pos, There->Pos)))
			{
				SaveHistory();
				TArray<FBattleEvent> Events;
				Chapter.Battle.Heal(Selected, There->Id, Events);
				Deselect();
				Play(MoveTemp(Events));
				return;
			}
		}
		if (There && B.CanAct(There->Id) && There->Id != Selected)
		{
			if (!CanUndo())
			{
				Select(There->Id);
			}
			return;
		}
		if (Selected != INDEX_NONE && !There && !B.Units[Selected].bMoved && B.CanStop(Selected, B.ReachOf(Selected), Hovered))
		{
			MoveUndo = Chapter.Battle;
			TArray<FBattleEvent> Events;
			Chapter.Battle.MoveUnit(Selected, Hovered, Events);
			if (B.Outcome != EOutcome::Ongoing)
			{
				// Arriving won the battle, so the move is final. A rewind can still take it back.
				SaveHistory();
				Selected = INDEX_NONE;
			}
			Play(MoveTemp(Events));
			return;
		}
		if (!There && !CanUndo())
		{
			Deselect();
		}
		RefreshMarks();
	}
}

void ABattleController::Select(int32 Unit)
{
	bAskEndTurn = bArtAim = false;
	UGameSound::Play(this, ESound::Select);
	Selected = Unit;
	Target = INDEX_NONE;
	MoveUndo.Reset();
	Screen = EScreen::Selected;
	RefreshMarks();
}

void ABattleController::Deselect()
{
	Selected = Target = INDEX_NONE;
	bArtAim = false;
	MoveUndo.Reset();
	Screen = EScreen::Choosing;
	RefreshMarks();
}

/** Picks the best tile to strike from and the best stance, which the player can then change. */
void ABattleController::Aim(int32 Unit)
{
	const FBattle& B = Battle();
	const FUnit& Hero = B.Units[Selected];
	const FReach Reach = B.ReachOf(Selected);
	int32 Best = MIN_int32;
	for (int32 I = 0; I < B.Grid.Tiles.Num(); ++I)
	{
		const FIntPoint P = B.Grid.Point(I);
		if (P != Hero.Pos && (Hero.bMoved || !B.CanStop(Selected, Reach, P)))
		{
			continue;
		}
		for (int32 S = 0; S < 3; ++S)
		{
			const FForecast F = B.Forecast(Selected, P, Unit, static_cast<EStance>(S));
			if (!F.Attacker.bCanStrike)
			{
				continue;
			}
			const FTerrainInfo& Ground = TerrainInfo(B.Grid.At(P));
			const int32 Dealt = F.Attacker.Hit * F.Attacker.Damage * F.Attacker.Strikes;
			const int32 Taken = F.Defender.bCanStrike ? F.Defender.Hit * F.Defender.Damage * F.Defender.Strikes : 0;
			// Prefer safety, then good ground, then the shorter walk.
			const int32 Score = (Dealt - Taken) * 4 + Ground.Avoid * 4 + Ground.Guard * 80 - Reach.Cost[I];
			if (Score > Best)
			{
				Best = Score;
				AimTile = P;
				AimStance = static_cast<EStance>(S);
				Target = Unit;
				Screen = EScreen::Aiming;
			}
		}
	}
	if (Best == MIN_int32)
	{
		Announce(TEXT("Out of reach"));
	}
}

void ABattleController::PickStance(EStance Stance)
{
	if (Screen == EScreen::Aiming)
	{
		AimStance = Stance;
		UGameSound::Play(this, ESound::Click);
	}
}

void ABattleController::SaveHistory()
{
	// The state before this hero's whole action, including its move.
	History.Add(MoveUndo.IsSet() ? MoveUndo.GetValue() : Chapter.Battle);
	MoveUndo.Reset();
}

void ABattleController::Confirm()
{
	if (Screen == EScreen::Story)
	{
		NextLine();
		return;
	}
	if (Screen == EScreen::Ending)
	{
		NextPage();
		return;
	}
	if (Screen == EScreen::Title && bAskNewGame)
	{
		StartNewGame(EDifficulty::Steady);
		return;
	}
	if (Screen == EScreen::Title && bHasSave)
	{
		ContinueGame();
		return;
	}
	if (Screen == EScreen::Title)
	{
		NewGame();
		return;
	}
	if (Screen != EScreen::Aiming)
	{
		return;
	}
	SaveHistory();
	TArray<FBattleEvent> Events;
	Chapter.Battle.MoveUnit(Selected, AimTile, Events);
	Chapter.Battle.Attack(Selected, Target, AimStance, Events);
	Deselect();
	Play(MoveTemp(Events));
}

void ABattleController::Escape()
{
	if (Screen == EScreen::Choosing || Screen == EScreen::Camp || bAtEnding || (Screen == EScreen::Title && !bAskNewGame))
	{
		OpenSettings();
		return;
	}
	Cancel();
}

void ABattleController::Cancel()
{
	bAskNewGame = bAskEndTurn = false;
	if (bArtAim)
	{
		bArtAim = false;
		RefreshMarks();
		return;
	}
	if (Screen == EScreen::Aiming)
	{
		UGameSound::Play(this, ESound::Cancel);
		Screen = EScreen::Selected;
		Target = INDEX_NONE;
		RefreshMarks();
	}
	else if (CanUndo())
	{
		const int32 Unit = Selected;
		Chapter.Battle = MoveUndo.GetValue();
		StageShown = Battle().Stage;
		Stage->Sync(Battle());
		Select(Unit);
	}
	else if (Screen == EScreen::Selected)
	{
		UGameSound::Play(this, ESound::Cancel);
		Deselect();
	}
}

void ABattleController::WaitHere()
{
	if (Screen == EScreen::Story)
	{
		NextLine();
		return;
	}
	if (Screen == EScreen::Selected)
	{
		SaveHistory();
		Chapter.Battle.Wait(Selected);
		Stage->SetSpent(Selected, true);
		Deselect();
		Play({});
	}
}

void ABattleController::EndTurn()
{
	if (CanEndTurn())
	{
		if (MoveUndo.IsSet())
		{
			SaveHistory();
		}
		Deselect();
		TArray<FBattleEvent> Events;
		Chapter.Battle.EndPlayerPhase(Events);
		Play(MoveTemp(Events));
	}
}

void ABattleController::Rewind()
{
	if (CanRewind())
	{
		Chapter.Battle = History.Pop();
		StageShown = Battle().Stage;
		--RewindsLeft;
		bAuto = false;
		bResultStoryShown = false;
		UGameSound::Play(this, ESound::Rewind);
		SaveBattle();
		Stage->Sync(Battle());
		Deselect();
		Announce(TEXT("The bell rings backward"));
	}
}

void ABattleController::ToggleAuto()
{
	bAuto = !bAuto;
	if (bAuto && MoveUndo.IsSet())
	{
		SaveHistory();
	}
	if (bAuto && (Screen == EScreen::Selected || Screen == EScreen::Aiming))
	{
		Deselect();
	}
}

void ABattleController::Play(TArray<FBattleEvent>&& Events)
{
	bAskEndTurn = false;
	Queue = MoveTemp(Events);
	QueueAt = 0;
	EventTime = 0.f;
	bEventStarted = false;
	Screen = EScreen::Watching;
	SaveBattle();
	RefreshMarks();
}

bool ABattleController::ShowEvent(const FBattleEvent& Event, bool bFirst)
{
	FFigure* Figure = Stage->Figures.IsValidIndex(Event.Unit) ? &Stage->Figures[Event.Unit] : nullptr;
	const auto FaceTowards = [](FFigure& Who, const FVector& At)
	{
		const FVector Way = At - Who.Home;
		if (!Way.IsNearlyZero(1.f))
		{
			Who.Root->SetRelativeRotation(FRotator(0.f, Way.Rotation().Yaw, 0.f));
		}
	};

	if (bFirst)
	{
		StartEventSound(Event);
	}
	switch (Event.Type)
	{
	case EEvent::Move:
	{
		if (bFirst)
		{
			Stage->FocusOn(Event.Path.Last());
		}
		const float StepTime = Event.Amount == 1 ? HopTime * 0.5f : !Figure->Skin ? HopTime : Figure->bMounted ? RideTime : WalkTime;
		const float Along = EventTime / StepTime;
		const int32 Leg = FMath::FloorToInt32(Along);
		if (Leg >= Event.Path.Num())
		{
			Figure->Home = Stage->TileTop(Event.Path.Last());
			Figure->Root->SetRelativeLocation(Figure->Home);
			Stage->SetStride(Event.Unit, 0.f, 0.f);
			return true;
		}
		if (bFirst || FMath::FloorToInt32((EventTime - EventStep) / StepTime) != Leg)
		{
			StepSound(Leg);
		}
		const FVector From = Leg == 0 ? Figure->Home : Stage->TileTop(Event.Path[Leg - 1]);
		const FVector To = Stage->TileTop(Event.Path[Leg]);
		const float T = Along - Leg;
		if (bFirst || FMath::FloorToInt32((EventTime - EventStep) / StepTime) != Leg)
		{
			Stage->Burst(EMote::Dust, From + FVector(0, 0, 4), 2);
		}
		// A plain piece hops, as if a hand were moving it. People use their legs, and turn into the way they go.
		Figure->Root->SetRelativeLocation(FMath::Lerp(From, To, T) + FVector(0, 0, Figure->Skin ? 0.f : FMath::Sin(T * PI) * 14.f));
		if (Event.Amount == 1)
		{
			return false; // sliding, and not by choice
		}
		const FRotator Ahead(0.f, (To - From).Rotation().Yaw, 0.f);
		Figure->Root->SetRelativeRotation(Figure->Skin ? FMath::RInterpTo(Figure->Root->GetRelativeRotation(), Ahead, EventStep, 16.f) : Ahead);
		Stage->SetStride(Event.Unit, Along, FMath::Min3(1.f, Along * 2.5f, (Event.Path.Num() - Along) * 2.5f));
		return false;
	}

	case EEvent::Strike:
	case EEvent::Miss:
	{
		FFigure& Foe = Stage->Figures[Event.Target];
		if (bFirst)
		{
			Stage->FocusOn(Stage->TileAt(Foe.Home));
			Stage->Lean(!bAuto);
			FaceTowards(*Figure, Foe.Home);
			FaceTowards(Foe, Figure->Home);
		}
		const float T = FMath::Clamp(EventTime / StrikeTime, 0.f, 1.f);
		const FVector Way = (Foe.Home - Figure->Home).GetSafeNormal();
		constexpr float Lands = ABattleStage::BlowLands;
		const float Lunge = (FMath::SmoothStep(Lands * 0.4f, Lands, T) - FMath::SmoothStep(0.55f, 1.f, T)) * (IsShot(Event) ? -9.f : 34.f);
		Stage->SetBlow(Event.Unit, T < 1.f ? T : 0.f);
		Stage->ShowBlow(Event.Unit, Event.Target, T, Event.bCrit);
		Figure->Root->SetRelativeLocation(Figure->Home + Way * Lunge);
		const bool bLanded = EventTime >= StrikeTime * Lands;
		if (bLanded && EventTime - EventStep < StrikeTime * Lands)
		{
			LandBlow(Event);
			Stage->LandEffect(Event.Unit, Event.Target, Event.Type == EEvent::Strike, Event.bCrit);
			if (Event.Type == EEvent::Strike)
			{
				Foe.HP -= Event.Amount;
				Float(Event.Target, FString::Printf(TEXT("%s%d"), Event.bCrit ? TEXT("Critical! ") : TEXT(""), Event.Amount), Harm);
			}
			else
			{
				Float(Event.Target, TEXT("Miss"), FLinearColor(0.85f, 0.85f, 0.85f));
			}
		}
		const float Shake = bLanded ? FMath::Sin(T * PI * 6.f) * (1.f - T) * 10.f : 0.f;
		const float Bent = bLanded && Event.Type == EEvent::Strike ? FMath::SmoothStep(Lands, Lands + 0.06f, T) - FMath::SmoothStep(0.6f, 1.f, T) : 0.f;
		Stage->SetBlow(Event.Target, 0.f, Bent);
		const FVector Side(-Way.Y, Way.X, 0.f);
		Foe.Root->SetRelativeLocation(Foe.Home + (Event.Type == EEvent::Miss ? Side * FMath::Sin(T * PI) * 22.f : Way * Shake));
		if (T >= 1.f)
		{
			Figure->Root->SetRelativeLocation(Figure->Home);
			Foe.Root->SetRelativeLocation(Foe.Home);
			return true;
		}
		return false;
	}

	case EEvent::Splash:
		if (bFirst)
		{
			Stage->FocusOn(Stage->TileAt(Figure->Home));
			Stage->Burst(EMote::Dust, Figure->Home + FVector(0, 0, 10), 14);
			Float(Event.Unit, FString::Printf(TEXT("Splash! %d"), Event.Amount), FLinearColor(0.45f, 0.8f, 1.f));
			Figure->HP -= Event.Amount;
			UGameSound::Play(this, ESound::Water);
		}
		return EventTime > 0.7f;

	case EEvent::Retreat:
		return ShowRetreat(Event, bFirst);

	case EEvent::Arrive:
	{
		if (bFirst)
		{
			Float(Event.Unit, TEXT("Safe"), Mend);
		}
		const float T = EventTime / ArriveTime;
		Figure->Root->SetRelativeScale3D(FVector(FMath::Clamp(1.4f - T, 0.05f, 1.f)));
		if (T >= 1.f)
		{
			Figure->bVisible = false;
			Figure->Root->SetVisibility(false, true);
			return true;
		}
		return false;
	}

	case EEvent::Beacon:
		if (bFirst)
		{
			Stage->ShowGoal(Battle());
			Float(Event.Unit, TEXT("Lit!"), Note);
			Announce(FString::Printf(TEXT("Beacon lit: %d of %d"), Event.Amount, Battle().GoalNeed()));
		}
		return EventTime > 0.9f;

	case EEvent::Gate:
		if (bFirst)
		{
			Stage->ShowGoal(Battle());
			Float(Event.Unit, Event.Text.StartsWith(TEXT("Found")) ? TEXT("Found!") : TEXT("Open!"), Note);
			Announce(Event.Text);
		}
		return EventTime > 0.9f;

	case EEvent::Stage:
		if (bFirst)
		{
			Stage->ShowGoal(Battle());
			Announce(Event.Text);
		}
		return EventTime > 1.4f;

	case EEvent::Metals:
		if (bFirst)
		{
			Announce(FString::Printf(TEXT("The bell is poured: %s"), *Event.Text));
			Stage->Kick(6.f);
		}
		return EventTime > 1.4f;

	case EEvent::Enter:
	{
		const FUnit& U = Battle().Units[Event.Unit];
		if (bFirst)
		{
			Figure->Home = Stage->TileTop(U.Pos);
			Figure->HP = U.HP;
			Figure->bVisible = true;
			Figure->Root->SetRelativeLocation(Figure->Home);
			Figure->Root->SetRelativeRotation(FRotator(0.f, -120.f, 0.f));
			Figure->Root->SetVisibility(true, true);
			Stage->FocusOn(U.Pos);
			Float(Event.Unit, Event.Amount > 0 ? TEXT("Is back") : TEXT("Arrives"), Harm);
			if (Event.Amount > 0)
			{
				Announce(FString::Printf(TEXT("Too far apart: %s returns to the field"), *U.Name));
			}
		}
		Figure->Root->SetRelativeScale3D(FVector(FMath::Clamp(EventTime / 0.4f, 0.05f, 1.f)));
		return EventTime > (Event.Amount > 0 ? 1.2f : 0.5f);
	}

	case EEvent::ItemTaken:
	case EEvent::ItemDropped:
		if (bFirst)
		{
			const bool bTaken = Event.Type == EEvent::ItemTaken;
			Stage->ShowGoal(Battle());
			Announce(bTaken ? FString::Printf(TEXT("%s has %s. Every guard gives chase!"), *Battle().Units[Event.Unit].Name, *Event.Text)
				: FString::Printf(TEXT("%s falls to the ground"), *Event.Text));
		}
		return EventTime > 1.2f;

	case EEvent::Heal:
		if (bFirst)
		{
			Stage->Figures[Event.Target].HP += Event.Amount;
			Stage->Burst(EMote::Mend, Stage->Figures[Event.Target].Home + FVector(0, 0, 16), 16);
			Stage->Shine(Stage->Figures[Event.Target].Home + FVector(-30, 0, 80), FLinearColor(0.55f, 1.f, 0.55f), 5000.f);
			Float(Event.Target, FString::Printf(TEXT("+%d"), Event.Amount), Mend);
		}
		if (Battle().Units.IsValidIndex(Event.Unit) && Battle().Units[Event.Unit].Weapon.bRitual)
		{
			Stage->SetBlow(Event.Unit, EventTime < 0.7f ? EventTime / 0.7f : 0.f); // the lantern goes up
			return EventTime >= 0.7f;
		}
		return EventTime > 0.45f;

	case EEvent::XP:
		return true;

	case EEvent::LevelUp:
		if (bFirst)
		{
			Float(Event.Unit, FString::Printf(TEXT("Level %d!"), Event.Amount), Note);
			Figure->MaxHP = Battle().Units[Event.Unit].Stats.MaxHP;
		}
		return EventTime > 0.6f;

	case EEvent::Scroll:
		if (bFirst)
		{
			Stage->FocusOn(Battle().Units[Event.Unit].Pos);
			Stage->Burst(EMote::Spark, Figure->Home + FVector(0, 0, 40), 30);
			Float(Event.Unit, TEXT("Acts again"), FLinearColor(0.78f, 0.6f, 1.f));
			Announce(Event.Text);
		}
		return EventTime > 0.9f;

	case EEvent::ArtReady:
		if (bFirst)
		{
			Stage->FocusOn(Battle().Units[Event.Unit].Pos);
			Stage->Burst(EMote::Spark, Figure->Home + FVector(0, 0, 60), 18);
			Float(Event.Unit, TEXT("Readies an art"), FLinearColor(1.f, 0.55f, 0.2f));
			Announce(FString::Printf(TEXT("%s: %s, next turn"), *Battle().Units[Event.Unit].Name, *Event.Text));
		}
		return EventTime > 1.6f;

	case EEvent::Art:
		if (bFirst)
		{
			const FUnit& U = Battle().Units[Event.Unit];
			Stage->FocusOn(U.Pos);
			Announce(Event.Text);
			Stage->Burst(U.Art.Kind == EArt::Mend || U.Art.Kind == EArt::Brace ? EMote::Mend : EMote::Spark, Figure->Home + FVector(0, 0, 40), 26);
			for (const FUnit& Friend : Battle().Units)
			{
				if (Friend.IsActive() && Friend.Team == U.Team && Friend.Id != U.Id && !U.Art.NeedsTarget() && Distance(Friend.Pos, U.Pos) <= U.Art.Range)
				{
					Stage->Burst(EMote::Mend, Stage->Figures[Friend.Id].Home + FVector(0, 0, 16), 8);
				}
				if (U.Art.Kind == EArt::Riddle && Friend.IsActive() && Friend.IsHostileTo(U) && Distance(Friend.Pos, U.Pos) <= U.Art.Range)
				{
					Float(Friend.Id, TEXT("... what?"), Note);
				}
			}
			if (Event.Target != INDEX_NONE)
			{
				if (U.Art.Kind == EArt::Encore)
				{
					Stage->SetSpent(Event.Target, false);
				}
				Stage->Burst(EMote::Dust, Stage->Figures[Event.Target].Home + FVector(0, 0, 8), 14);
				Float(Event.Target, U.Art.Kind == EArt::Pin ? TEXT("Pinned") : U.Art.Kind == EArt::Flood ? TEXT("Wet feet") : U.Art.Kind == EArt::Offbeat ? TEXT("Off the beat") : U.Art.Kind == EArt::Cure ? TEXT("Made whole") : U.Art.Kind == EArt::Parley ? TEXT("Persuaded") : U.Art.Kind == EArt::Lure ? TEXT("Lured") : U.Art.Kind == EArt::Encore ? TEXT("Acts again") : U.Art.Kind == EArt::Expose ? TEXT("Exposed") : U.Art.Kind == EArt::Swap ? TEXT("Changes places") : TEXT("Pushed"), Note);
			}
		}
		return EventTime > 0.9f;

	case EEvent::BondRank:
		if (bFirst)
		{
			const FString Text = FString::Printf(TEXT("Bond rank %d!"), Event.Amount);
			for (const int32 Id : { Event.Unit, Event.Target })
			{
				Float(Id, Text, Mend);
				Stage->Burst(EMote::Mend, Stage->Figures[Id].Home + FVector(0, 0, 16), 10);
			}
		}
		return EventTime > 0.7f;

	case EEvent::Stance:
		if (bFirst)
		{
			Figure->Stance = Event.Text == TEXT("Stone") ? EStance::Stone : Event.Text == TEXT("Wind") ? EStance::Wind : EStance::Tide;
		}
		return true;

	case EEvent::Toll:
		return ShowToll(Event, bFirst);

	case EEvent::TilesChanged:
		Stage->RebuildTerrain(Battle().Grid);
		for (FFigure& Any : Stage->Figures)
		{
			Any.Home = Stage->TileTop(Stage->TileAt(Any.Home));
			Any.Root->SetRelativeLocation(Any.Home);
		}
		return true;

	case EEvent::Spawn:
		if (bFirst)
		{
			Stage->AddFigure(Battle().Units[Event.Unit]);
			Stage->FocusOn(Battle().Units[Event.Unit].Pos);
			Float(Event.Unit, TEXT("Rises"), Note);
		}
		return EventTime > 0.7f;

	case EEvent::PhaseStart:
		if (bFirst)
		{
			Announce(Event.Team == ETeam::Player ? FString::Printf(TEXT("Round %d%s"), Event.Amount, Event.Amount == FBattle::PatienceRound ? TEXT(": the foes lose patience") : TEXT("")) : TEXT("Enemy phase"));
			for (int32 I = 0; I < Stage->Figures.Num(); ++I)
			{
				Stage->SetSpent(I, false);
			}
		}
		return EventTime > 0.9f;

	default:
		return EventTime > 0.6f;
	}
}

void ABattleController::AfterPlayback()
{
	FBattle& B = Chapter.Battle;
	Queue.Reset();
	QueueAt = 0;
	Stage->Lean(false);
	Stage->Sync(B);

	if (B.Outcome != EOutcome::Ongoing)
	{
		Story = B.Outcome == EOutcome::Victory ? Chapter.Victory : Chapter.Defeat;
		Screen = !bResultStoryShown && Story.Num() > 0 ? EScreen::Story : EScreen::Finished;
		bResultStoryShown = true;
		return;
	}
	if (B.Stage > StageShown)
	{
		// What is said as a stage begins. NextLine comes back here afterwards.
		StageShown = B.Stage;
		Story = Chapter.StageIntros.IsValidIndex(B.Stage - 1) ? Chapter.StageIntros[B.Stage - 1] : TArray<FLine>();
		if (Story.Num() > 0)
		{
			Screen = EScreen::Story;
			RefreshMarks();
			return;
		}
	}

	TArray<FBattleEvent> Events;
	if (B.Phase == ETeam::Enemy)
	{
		B.StepEnemyPhase(Events);
		Play(MoveTemp(Events));
		return;
	}
	if (Selected != INDEX_NONE && B.CanAct(Selected))
	{
		Screen = EScreen::Selected; // moved, now choosing what to do
		RefreshMarks();
		return;
	}
	Selected = INDEX_NONE;
	Screen = EScreen::Choosing;
	const bool bAnyReady = B.Units.ContainsByPredicate([&B](const FUnit& U) { return U.Team == ETeam::Player && B.CanAct(U.Id); });
	if (!bAnyReady)
	{
		EndTurn();
		return;
	}
	RefreshMarks();
}

void ABattleController::RefreshMarks()
{
	if (!Stage)
	{
		return;
	}
	if (!IsBattle())
	{
		return; // a new stage starts without marks
	}
	const FBattle& B = Battle();
	TArray<FIntPoint> Move, Attack, Heal, Toll, Danger;
	Stage->bChoosing = bDanger || Screen == EScreen::Selected || Screen == EScreen::Aiming;
	if (bDanger && Screen != EScreen::Watching && Screen != EScreen::Finished)
	{
		const TArray<bool> Zone = B.DangerZone();
		for (int32 I = 0; I < Zone.Num(); ++I)
		{
			if (Zone[I] && TerrainInfo(B.Grid.Tiles[I]).FootCost > 0)
			{
				Danger.Add(B.Grid.Point(I));
			}
		}
	}
	if (const FTollEvent* Next = B.NextToll())
	{
		Toll = Next->Tiles;
	}

	// Show the selected hero's options, or an inspected enemy's threat.
	int32 Shown = Selected;
	if (Shown == INDEX_NONE && Screen == EScreen::Choosing && B.Grid.Contains(Hovered))
	{
		const FUnit* Under = B.UnitAt(Hovered);
		Shown = Under ? Under->Id : INDEX_NONE;
	}
	if (bArtAim && Selected != INDEX_NONE)
	{
		for (const int32 Foe : B.ArtTargets(Selected))
		{
			(B.Units[Foe].IsHostileTo(B.Units[Selected]) ? Attack : Heal).Add(B.Units[Foe].Pos);
		}
	}
	else if (Shown != INDEX_NONE && (Screen == EScreen::Selected || Screen == EScreen::Choosing))
	{
		const FUnit& U = B.Units[Shown];
		const bool bCanMove = !U.bMoved || U.Team != ETeam::Player;
		const FReach Reach = B.ReachOf(Shown);
		TSet<FIntPoint> Reds;
		for (int32 I = 0; I < B.Grid.Tiles.Num(); ++I)
		{
			const FIntPoint P = B.Grid.Point(I);
			if (P != U.Pos && !(bCanMove && B.CanStop(Shown, Reach, P)))
			{
				continue;
			}
			if (P != U.Pos)
			{
				Move.Add(P);
			}
			for (int32 J = 0; J < B.Grid.Tiles.Num(); ++J)
			{
				const FIntPoint Q = B.Grid.Point(J);
				if (B.Grid.Strikes(U.Weapon, P, Q))
				{
					Reds.Add(Q);
				}
			}
			if (U.Weapon.bHeals && P == U.Pos)
			{
				for (const FUnit& Friend : B.Units)
				{
					if (Friend.IsActive() && Friend.Id != Shown && !Friend.IsHostileTo(U) && Friend.HP < Friend.Stats.MaxHP && U.Weapon.Reaches(Distance(P, Friend.Pos)))
					{
						Heal.Add(Friend.Pos);
					}
				}
			}
		}
		for (const FIntPoint& Q : Reds)
		{
			const FUnit* There = B.UnitAt(Q);
			const bool bFoe = There && There->IsHostileTo(U);
			if (bFoe || (!There && !Move.Contains(Q) && TerrainInfo(B.Grid.At(Q)).FootCost > 0))
			{
				Attack.Add(Q);
			}
		}
	}
	else if (Screen == EScreen::Aiming)
	{
		Move.Add(AimTile);
		Attack.Add(B.Units[Target].Pos);
	}
	Stage->SetMarks(EMark::Move, Move);
	Stage->SetMarks(EMark::Attack, Attack);
	Stage->SetMarks(EMark::Heal, Heal);
	Stage->SetMarks(EMark::Danger, Danger);
	Stage->SetMarks(EMark::Toll, Toll);
	Stage->SetMarks(EMark::Cursor, B.Grid.Contains(Hovered) ? TArray<FIntPoint>{ Hovered } : TArray<FIntPoint>());
}

void ABattleController::Float(int32 Unit, const FString& Text, FLinearColor Color)
{
	Floaters.Add({ Stage->Figures[Unit].Home + FVector(0, 0, 150), Text, Color, 0.f });
}

void ABattleController::Announce(const FString& Text)
{
	Banner = Text;
	BannerTime = 1.6f;
}

void ABattleController::PlayerTick(float DeltaSeconds)
{
	Super::PlayerTick(DeltaSeconds);
	if (!Stage)
	{
		return;
	}

	BannerTime = FMath::Max(0.f, BannerTime - DeltaSeconds);
	for (int32 I = Floaters.Num() - 1; I >= 0; --I)
	{
		Floaters[I].Age += DeltaSeconds;
		if (Floaters[I].Age > 1.2f)
		{
			Floaters.RemoveAt(I);
		}
	}

	const float Right = float(IsInputKeyDown(EKeys::D) || IsInputKeyDown(EKeys::Right)) - float(IsInputKeyDown(EKeys::A) || IsInputKeyDown(EKeys::Left));
	const float Up = float(IsInputKeyDown(EKeys::W) || IsInputKeyDown(EKeys::Up)) - float(IsInputKeyDown(EKeys::S) || IsInputKeyDown(EKeys::Down));
	if (IsBattle() && !bSettingsOpen && (Right != 0.f || Up != 0.f))
	{
		Stage->PanCamera(FVector2D(Right, Up), DeltaSeconds);
	}

	PadTick(DeltaSeconds);
	TickLife();

	FVector Origin, Direction;
	FIntPoint Now(-1, -1);
	if (ShotFolder.IsEmpty() && DeprojectMousePositionToWorld(Origin, Direction) && Direction.Z < -0.01f)
	{
		Now = Stage->TileAt(Origin - Direction * (Origin.Z / Direction.Z));
	}
	if (!bPad && Now != Hovered && ShotFolder.IsEmpty())
	{
		Hovered = Now;
		RefreshMarks();
	}

	// The tour marches through whole battles, too many to show one event a frame. It slows down for its pictures.
	const auto IsMarch = [this]() { return !ShotFolder.IsEmpty() && ShotStep >= 23 && bAuto && !(ShotStep == 27 && Battle().Round >= 4); };
	const bool bMarch = IsMarch();
	StepPlayback(DeltaSeconds);
	for (int32 Pass = 1; Pass < 32 && IsMarch(); ++Pass)
	{
		StepPlayback(DeltaSeconds);
	}
	if (bMarch)
	{
		Floaters.Reset(); // they would pile up
	}

	TickSound();
	if (!ShotFolder.IsEmpty())
	{
		TakeShots(DeltaSeconds);
	}
}

/** Shows a little more of what is happening, or lets auto-battle choose what happens next. */
void ABattleController::StepPlayback(float DeltaSeconds)
{
	if (bSettingsOpen)
	{
		// The battle waits.
	}
	else if (Screen == EScreen::Watching)
	{
		if (QueueAt < Queue.Num())
		{
			const bool bFirst = !bEventStarted;
			const bool bHeld = HoldTime > 0.f;
			HoldTime = FMath::Max(0.f, HoldTime - DeltaSeconds * PlaySpeed());
			EventStep = bFirst || bHeld ? 0.f : DeltaSeconds * PlaySpeed();
			EventTime += EventStep;
			bEventStarted = true;
			if (ShowEvent(Queue[QueueAt], bFirst))
			{
				++QueueAt;
				EventTime = 0.f;
				bEventStarted = false;
			}
		}
		else
		{
			AfterPlayback();
		}
	}
	else if (Screen == EScreen::Choosing && bAuto)
	{
		History.Add(Chapter.Battle);
		TArray<FBattleEvent> Events;
		Chapter.Battle.StepAutoPlay(Events);
		Play(MoveTemp(Events));
	}
}

float ABattleController::PlaySpeed() const
{
	const bool bTour = !ShotFolder.IsEmpty() && ShotStep >= 5 && ShotStep != 7;
	// From the march on, whole battles are played, so they run faster still.
	return bTour ? (ShotStep >= 23 ? 14.f : 5.f) : IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::Gamepad_RightTrigger) ? 3.f : Settings.PlaySpeed();
}

void ABattleController::Shot(const TCHAR* Name)
{
	FScreenshotRequest::RequestScreenshot(ShotFolder / Name + TEXT(".png"), true, false);
	UE_LOG(LogFiveBells, Display, TEXT("AutoShot %s: round %d, screen %d"), Name, Battle().Round, static_cast<int32>(Screen));
}

/** How many chapters of the campaign the tour plays. */
static constexpr int32 PauseTourChapter = 7; // after this one the tour looks round the camp and at two goals, then marches on

/** A scripted tour through every screen, used to check the game by eye without a person at the mouse. */
void ABattleController::TakeShots(float DeltaSeconds)
{
	ShotClock += DeltaSeconds;
	const auto Next = [this]() { ++ShotStep; ShotClock = 0.f; };
	const auto Check = [](const TCHAR* What, bool bOk) { UE_LOG(LogFiveBells, Display, TEXT("AutoShot check: %s %s"), What, bOk ? TEXT("ok") : TEXT("FAILED")); };
	switch (ShotStep)
	{
	case -2: // let the scene, shadows and sky settle
		if (ShotClock > 4.f) { Shot(TEXT("0_title")); Next(); }
		break;
	case -1:
		if (TourTitle()) { Next(); }
		break;
	case 0:
		if (ShotClock > 4.f) { Shot(TEXT("1_story")); Next(); }
		break;
	case 1:
		if (!bTouredBust)
		{
			const TCHAR* Lead = TEXT("Arai Kanae");
			while (Screen == EScreen::Story && Story.Num() > 0 && Story[0].Who != Lead) { NextLine(); }
			if (ShotClock > 2.f)
			{
				bool bAll = true;
				for (const FUnit& U : Battle().Units)
				{
					bAll &= !U.IsHero() || (PortraitOf(U.Name) && BlinkOf(U.Name));
				}
				TourCheck(TEXT("the first company has portraits"), Screen == EScreen::Story && bAll);
				Shot(TEXT("1b_portrait"));
				bEyesShut = bTouredBust = true; // the picture is taken a frame later, and shows a blink
				ShotClock = 0.f;
			}
			break;
		}
		if (ShotClock > 0.5f)
		{
			bEyesShut = false;
			while (Screen == EScreen::Story) { NextLine(); }
			Hovered = Battle().Units[0].Pos;
			Click();
			Next();
		}
		break;
	case 2:
		if (ShotClock > 1.f) { Shot(TEXT("2_selected")); Next(); }
		break;
	case 3: // turn and look about, the same with a pad, then walk Kanae up the road, then check that undo puts the hero back
		if (!bTouredLook) { bTouredLook = TourLook(); }
		else if (!bTouredArt) { bTouredArt = TourArt(); }
		else if (!bTouredToll) { bTouredToll = TourToll(); }
		else if (!bTouredBattle) { bTouredBattle = TourBattle(); }
		else if (ShotClock > 0.5f) { Hovered = FIntPoint(6, 5); Click(); Next(); }
		break;
	case 4:
		if (Screen == EScreen::Selected && ShotClock > 1.f)
		{
			const bool bMoved = Battle().Units[0].Pos == FIntPoint(6, 5);
			Cancel();
			const bool bBack = Battle().Units[0].Pos == FIntPoint(2, 5);
			UE_LOG(LogFiveBells, Display, TEXT("AutoShot check: move %s, undo %s"), bMoved ? TEXT("ok") : TEXT("FAILED"), bBack ? TEXT("ok") : TEXT("FAILED"));
			Deselect();
			Hovered = FIntPoint(-1, -1);
			bAuto = true;
			Next();
		}
		break;
	case 5: // once the lines meet, aim the first hero who can reach someone
		if (Battle().Round >= 2 && Screen == EScreen::Choosing)
		{
			bAuto = false;
			for (int32 Hero = 0; Hero < Battle().Units.Num() && Screen != EScreen::Aiming; ++Hero)
			{
				for (int32 Foe = 0; Battle().CanAct(Hero) && Foe < Battle().Units.Num() && Screen != EScreen::Aiming; ++Foe)
				{
					if (Battle().Units[Foe].IsActive() && Battle().Units[Foe].IsHostileTo(Battle().Units[Hero]))
					{
						Select(Hero);
						Aim(Foe);
					}
				}
			}
			BannerTime = 0.f;
			RefreshMarks();
			Next();
		}
		break;
	case 6:
		if (ShotClock > 1.f)
		{
			UE_LOG(LogFiveBells, Display, TEXT("AutoShot check: aim %s"), Screen == EScreen::Aiming ? TEXT("ok") : TEXT("FAILED"));
			Shot(TEXT("3_forecast"));
			Next();
		}
		break;
	case 7:
		if (!bTouredAim) { bTouredAim = TourAim(); break; }
		if (ShotClock > 0.5f && Screen == EScreen::Aiming) { TourPress(EKeys::Gamepad_FaceButton_Bottom); }
		if (ShotClock > 0.8f) { TourPutDownPad(); Shot(TEXT("4_combat")); Next(); }
		break;
	case 8: // then check that a rewind restores the round exactly
		if (!TourLeft.IsEmpty()) // on the title, with the battle waiting
		{
			if (ShotClock > 3.f && !bTouredLeave)
			{
				Shot(TEXT("5b_battle_left"));
				bTouredLeave = true;
				ShotClock = 2.5f;
			}
			else if (ShotClock > 3.f)
			{
				ContinueGame();
				Check(TEXT("a battle goes on from the same moment"), Screen == EScreen::Choosing && !HasBattle() && BattleToBytes(BattleNow(), Campaign) == TourLeft);
				bAuto = true;
				Next();
			}
			break;
		}
		if (Screen == EScreen::Choosing)
		{
			const int32 Before = RewindsLeft;
			Rewind();
			const bool bReady = !Battle().Units.ContainsByPredicate([](const FUnit& U) { return U.Team == ETeam::Player && U.bActed; });
			UE_LOG(LogFiveBells, Display, TEXT("AutoShot check: rewind %s"), RewindsLeft == Before - 1 && bReady ? TEXT("ok") : TEXT("FAILED"));
			TourLeft = BattleToBytes(BattleNow(), Campaign);
			LeaveBattle();
			Check(TEXT("a battle can be left"), Screen == EScreen::Title && HasBattle());
			ShotClock = 0.f;
		}
		break;
	case 9:
		if (Battle().Phase == ETeam::Enemy && ShotClock > 1.f) { Shot(TEXT("5_enemy_phase")); Next(); }
		break;
	case 10:
		if (Battle().Round >= 3 && ShotClock > 1.f && Banner.StartsWith(TEXT("The bell tolls")) && Stage->TollShown > 0.3f) { Shot(TEXT("6_toll")); Next(); }
		else if (Battle().Outcome != EOutcome::Ongoing) { Next(); }
		break;
	case 11:
		if (Screen == EScreen::Story && Battle().Outcome != EOutcome::Ongoing)
		{
			while (Screen == EScreen::Story) { NextLine(); }
			Next();
		}
		break;
	case 12:
		if (ShotClock > 1.f) { Shot(TEXT("7_result")); Next(); }
		break;
	case 13:
		if (Screen == EScreen::Finished && ShotClock > 0.5f && ShotClock < 5.f)
		{
			TourPress(EKeys::Gamepad_FaceButton_Bottom);
		}
		else if (Screen == EScreen::Camp || ShotClock > 5.f)
		{
			UsePad(false);
			Check(TEXT("make camp"), Screen == EScreen::Camp && Campaign.Completed.Num() == 1 && CanContinue());
			Next();
		}
		break;
	case 14:
		if (ShotClock > 3.f) { Shot(TEXT("8_camp")); Next(); }
		break;
	case 15:
		if (TourCamp())
		{
			const TArray<int32> Open = Campaign.OpenTalks(Data);
			if (Open.Num() > 0) { Talk(Open[0]); }
			Check(TEXT("talk"), Screen == EScreen::Story);
			Next();
		}
		break;
	case 16:
		if (ShotClock > 1.f) { Shot(TEXT("9_talk")); Next(); }
		break;
	case 17: // spend what is left, then leave and come back to the same camp
		if (ShotClock > 0.5f)
		{
			while (Screen == EScreen::Story) { NextLine(); }
			Rest();
			for (const FUnit& U : TArray<FUnit>(Roster)) { Train(U.Key.ToString().ToLower()); }
			const FString Before = CampaignToJson(Campaign);
			Check(TEXT("camp actions"), Screen == EScreen::Camp && Campaign.Actions == 0);
			GoToTitle();
			Check(TEXT("title with a save"), Screen == EScreen::Title && CanContinue());
			NewGame();
			Check(TEXT("new game asks first"), Screen == EScreen::Title && bAskNewGame);
			ContinueGame();
			Check(TEXT("continue"), Screen == EScreen::Camp && CampaignToJson(Campaign) == Before);
			Next();
		}
		break;
	case 18:
		if (ShotClock > 3.f) { Shot(TEXT("10_camp_spent")); Next(); }
		break;
	case 19: // an escort: goal tiles, progress and an ally's panel
		if (ShotClock > 0.5f)
		{
			Check(TEXT("escort loads"), StartChapter(TEXT("Test/Escort")) && Battle().Units[3].bAlly);
			Hovered = Battle().Units[3].Pos;
			RefreshMarks();
			Next();
		}
		break;
	case 20:
		if (ShotClock > 3.f) { Shot(TEXT("11_goal")); Next(); }
		break;
	case 21:
		if (ShotClock > 0.5f && Screen == EScreen::Choosing && !bAuto)
		{
			Hovered = FIntPoint(-1, -1);
			bAuto = true;
		}
		if (Screen == EScreen::Finished)
		{
			Check(TEXT("escort plays to an end"), Battle().Outcome != EOutcome::Ongoing);
			Next();
		}
		break;
	case 22:
		if (ShotClock > 1.f) { Shot(TEXT("12_goal_result")); Next(); }
		break;
	case 23: // back to the real company, and on through the campaign
		if (ShotClock > 0.5f)
		{
			GoToTitle();
			ContinueGame();
			Next();
		}
		break;
	case 24: // steps 24 to 28 repeat for each chapter, with a pause after the seventh
		if (ShotClock > 0.5f)
		{
			const int32 Won = Campaign.Completed.Num();
			March();
			Check(TEXT("march"), Screen == EScreen::Story && Data.Chapters.IsValidIndex(Won) && ChapterName == Data.Chapters[Won] && !Campaign.bCamping);
			ShotTries = 0;
			Next();
		}
		break;
	case 25:
		if (ShotClock > 0.5f)
		{
			while (Screen == EScreen::Story) { NextLine(); }
			Next();
		}
		break;
	case 26:
		if (ShotClock > 1.f) // the board has settled
		{
			FrameSum += DeltaSeconds;
			FrameWorst = FMath::Max<double>(FrameWorst, DeltaSeconds);
			++FrameCount;
		}
		if (ShotClock > 2.f)
		{
			UE_LOG(LogFiveBells, Display, TEXT("AutoShot speed: %s, %.1f ms a frame, %.1f at worst"), *ChapterName, 1000.0 * FrameSum / FMath::Max(1, FrameCount), 1000.0 * FrameWorst);
			FrameSum = FrameWorst = 0.0;
			FrameCount = 0;
			if (ShotTries == 0) { Shot(*FString::Printf(TEXT("13_%s_start"), *ChapterName)); }
			bAuto = true;
			Next();
		}
		break;
	case 27: // the fourth round, after a Toll has done its work
		if (TourStageWords()) { break; }
		if ((Battle().Round >= 4 && ShotClock > 1.f && Screen == EScreen::Watching) || Battle().Outcome != EOutcome::Ongoing)
		{
			if (ShotTries == 0) { Shot(*FString::Printf(TEXT("13_%s_toll"), *ChapterName)); }
			Next();
		}
		break;
	case 28:
		if (TourStageWords()) { break; }
		if (Screen == EScreen::Story && Battle().Outcome != EOutcome::Ongoing)
		{
			while (Screen == EScreen::Story) { NextLine(); }
		}
		if (Screen != EScreen::Finished)
		{
			break;
		}
		if (Battle().Outcome == EOutcome::Defeat && ShotTries < 5)
		{
			// Auto-battle may lose. Try again as a person would, with other luck than the fixed seed gives.
			++ShotTries;
			Retry();
			Chapter.Battle.Random.Initialize(7 + ShotTries);
			Check(TEXT("try again"), Screen == EScreen::Story && Battle().Outcome == EOutcome::Ongoing);
			ShotStep = 25;
			ShotClock = 0.f;
			break;
		}
		if (IsLastBattle())
		{
			Check(TEXT("the last battle is won"), Battle().Outcome == EOutcome::Victory);
			ShotStep = 36;
			ShotClock = 0.f;
			break;
		}
		{
			const int32 Won = Campaign.Completed.Num();
			const bool bCloses = Data.PartAfter(ChapterName) != nullptr;
			const int32 Stages = Battle().Stage;
			MakeCamp();
			if (bCloses)
			{
				Check(TEXT("a part closes, after two stages"), Screen == EScreen::Story && bAtEnding && bPartOnly && Stages == 2 && Campaign.Completed.Num() == Won + 1);
				ShotStep = 95;
				ShotClock = 0.f;
				break;
			}
			Check(TEXT("chapter won"), Screen == EScreen::Camp && Campaign.Completed.Num() == Won + 1);
			Next();
			if (Banner.Contains(TEXT("join")))
			{
				ShotStep = 35;
				break;
			}
			Rest();
			ShotStep = Won + 1 != PauseTourChapter && Screen == EScreen::Camp ? 24 : ShotStep;
			if (Won + 1 > PauseTourChapter && Campaign.OpenSides(Data).Contains(TouredSides))
			{
				ShotStep = 90; // a look down the roads this one has opened
			}
		}
		break;
	case 29:
		if (Campaign.Scrolls.IsEmpty())
		{
			Campaign.Scrolls = { { EScroll::Wind, TEXT("sayo") }, { EScroll::Void, FString() } };
			PassScroll(EScroll::Void);
			PassScroll(EScroll::Wind);
			Check(TEXT("scrolls change hands"), Campaign.ScrollOf(TEXT("gorou")) == EScroll::Void && Campaign.ScrollOf(TEXT("nagi")) == EScroll::Wind);
			ShotClock = 0.f;
			break;
		}
		if (ShotClock > 3.f)
		{
			Check(TEXT("twelve at camp"), Roster.Num() == 12);
			Shot(TEXT("14_camp_twelve"));
			TouredSides = 1;
			ShotStep = 93;
			ShotClock = 0.f;
		}
		break;
	case 93: // every page of the camp, the last time with everyone who could ever sit there
		if (ShotClock > 0.6f && TouredSides < 8)
		{
			if (TouredSides == 4)
			{
				TourSave = CampaignToJson(Campaign);
				GatherEveryone();
				OpenCamp();
				Check(TEXT("a seat for everyone"), Roster.Num() == 25 && Stage->Figures.Num() == Roster.Num());
			}
			ShowCampTab(TouredSides % 4);
			for (int32 I = 0; TouredSides == 5 && I < Stage->Figures.Num(); ++I)
			{
				Stage->SetStride(I, I * 0.19f, 1.f); // each of them caught at another moment of a run
			}
			for (int32 I = 0; TouredSides > 5 && I < Stage->Figures.Num(); ++I)
			{
				Stage->SetStride(I, 0.f, 0.f);
				Stage->SetBlow(I, I == 20 ? 0.f : TouredSides == 6 ? 0.29f : 0.43f, I == 20 ? 1.f : 0.f); // drawing back, then the blow
			}
			if (TouredSides > 5)
			{
				// What they leave in the air, held still: a sword and a flash, then an arrow.
				Stage->bHoldEffects = true;
				TouredSides == 6 ? Stage->ShowBlow(3, 1, 0.35f, false) : Stage->LandEffect(0, 1, true, false);
				TouredSides == 7 ? Stage->ShowBlow(4, 5, 0.35f, false) : (void)0;
			}
			ShotStep = 94;
			ShotClock = 0.f;
		}
		else if (ShotClock > 0.6f)
		{
			bool bNewer = false;
			Check(TEXT("and the company is as it was"), CampaignFromJson(TourSave, Campaign, bNewer));
			OpenCamp();
			TouredSides = 0;
			ShotStep = 90;
			ShotClock = 0.f;
		}
		break;
	case 95: // the close of a part, its pages, and on from camp
		if (ShotClock > 3.f)
		{
			Shot(TEXT("15b_part_closes"));
			ShotStep = 96;
			ShotClock = 0.f;
		}
		break;
	case 96:
		if (ShotClock > 0.5f && Screen == EScreen::Story)
		{
			while (Screen == EScreen::Story) { NextLine(); }
			Check(TEXT("what went into the bell"), Screen == EScreen::Ending && Pages.Num() == 2 && Pages[0].Lines.Num() == 7 && BellRings == 1);
			ShotClock = 0.f;
		}
		else if (ShotClock > 1.f)
		{
			Shot(TEXT("15c_part_metals"));
			ShotStep = 97;
			ShotClock = 0.f;
		}
		break;
	case 97:
		if (ShotClock > 0.5f)
		{
			while (Screen == EScreen::Ending) { NextPage(); }
			Check(TEXT("and the story goes on from camp"), Screen == EScreen::Camp && !bAtEnding && !Campaign.HasEnded(Data));
			Rest();
			ShotStep = 24;
			ShotClock = 0.f;
		}
		break;
	case 94:
		if (ShotClock > (TouredSides == 4 ? 3.f : 0.6f))
		{
			Shot(*FString::Printf(TEXT("14_camp_page%d"), TouredSides));
			++TouredSides;
			ShotStep = 93;
			ShotClock = 0.f;
		}
		break;
	case 90: // down each side road, for a look, and back to the same camp
		if (ShotClock > 0.5f && Screen == EScreen::Camp)
		{
			if (!Campaign.OpenSides(Data).Contains(TouredSides))
			{
				const bool bPause = Campaign.Completed.Num() == PauseTourChapter;
				Check(TEXT("the side roads were open"), !bPause || TouredSides == 13);
				ShotStep = bPause ? 30 : 24;
				ShotClock = 0.f;
				break;
			}
			TourSave = CampaignToJson(Campaign);
			TakeSide(TouredSides);
			Check(TEXT("a side road is taken"), Screen == EScreen::Story && ChapterName == Data.Sides[TouredSides].Chapter);
			while (Screen == EScreen::Story) { NextLine(); }
			ShotClock = 0.f;
		}
		else if (ShotClock > 3.f && IsBattle())
		{
			Shot(*FString::Printf(TEXT("14e_%s"), *ChapterName));
			ShotStep = 91;
		}
		break;
	case 92: // the first place to search, as it looks once somebody has
		if (ShotClock > 2.5f)
		{
			Shot(*FString::Printf(TEXT("14f_%s"), *ChapterName));
			ShotStep = 91;
			ShotClock = 3.f;
		}
		break;
	case 91:
		if (ShotClock > 3.2f && Battle().Goal.Clues.Num() > 0 && Battle().Lit.IsEmpty())
		{
			Chapter.Battle.Lit.Add(Battle().Goal.Tiles[0]);
			Stage->ShowGoal(Battle());
			Stage->FocusOn(Battle().Goal.Tiles[0]);
			ShotStep = 92;
			ShotClock = 0.f;
		}
		else if (ShotClock > 3.2f)
		{
			GiveUpSide();
			Check(TEXT("and given up again"), Screen == EScreen::Camp && CampaignToJson(Campaign) == TourSave);
			++TouredSides;
			ShotStep = 90;
			ShotClock = 0.f;
		}
		break;
	case 30: // put a hero beside a beacon and walk onto it, then undo and walk again
		if (ShotClock > 0.5f)
		{
			bool bOk = StartChapter(TEXT("Chapter06"));
			while (Screen == EScreen::Story) { NextLine(); }
			FBattle& B = Chapter.Battle;
			const FIntPoint To = B.Goal.Tiles[0];
			B.Units[0].Pos = To + FIntPoint(-1, 0);
			Stage->Sync(B);
			Select(0);
			Hovered = To;
			Click();
			bOk &= B.Lit.Num() == 1;
			Screen = EScreen::Selected;
			Queue.Reset();
			Cancel();
			bOk &= B.Lit.Num() == 0;
			Hovered = To;
			Click();
			bOk &= B.Lit.Num() == 1;
			Hovered = FIntPoint(-1, -1);
			Stage->ZoomCamera(-20.f);
			Check(TEXT("beacon and undo"), bOk);
			Next();
		}
		break;
	case 31:
		if (ShotClock > 3.f) { Shot(TEXT("14b_beacon")); Next(); }
		break;
	case 32: // the way to an item and the exits, then taking it, all with a pad
		if (ShotClock > 0.5f)
		{
			StartChapter(TEXT("Chapter07"));
			while (Screen == EScreen::Story) { NextLine(); }
			Next();
		}
		break;
	case 33:
		if (TourGoal()) { Next(); }
		break;
	case 34: // back to the company, and on to the eighth chapter
		if (ShotClock > 0.5f)
		{
			GoToTitle();
			ContinueGame();
			Next();
			ShotStep = 24;
		}
		break;
	case 35: // someone who did not fight here has joined
		if (ShotClock > 0.5f)
		{
			const bool bKiyo = ChapterName == TEXT("Chapter13");
			Check(TEXT("someone joins at camp"), Banner == FString(bKiyo ? TEXT("Kiyo") : TEXT("Kanbei Roku")) + TEXT(" joins the company") && Campaign.Hero(bKiyo ? TEXT("kiyo") : TEXT("kanbei")) && Roster.Num() == (bKiyo ? 15 : 14));
			Shot(*FString::Printf(TEXT("13_%s_joins"), *ChapterName));
			Next();
			ShotStep = 50;
		}
		break;
	case 50: // once the picture is taken
		if (ShotClock > 0.5f)
		{
			Rest();
			Next();
			ShotStep = 24;
		}
		break;
	case 36:
		if (TourRing()) { Next(); }
		break;
	case 37:
		if (ShotClock > 3.f) { Shot(TEXT("16_ending")); Next(); }
		break;
	case 38:
		if (TourEnding()) { Next(); }
		break;
	default:
		if (ShotClock > 1.5f) { QuitGame(); }
		break;
	}
}
