// How the controller sounds, and the two longest pieces of its playback: a retreat and the Toll.
#include "BattleController.h"
#include "BattleFeel.h"
#include "GameSound.h"
#include "InputCoreTypes.h"

using namespace FiveBells;

namespace
{
	constexpr float RetreatSeconds = 1.4f;
	constexpr float TollSeconds = 2.8f;
}

void ABattleController::SetVolumes()
{
	if (UGameSound* Sound = UGameSound::Get(this))
	{
		// These already count the master volume in, so the sound's own master stays at full.
		Sound->SetMusicVolume(Settings.MusicGain());
		Sound->SetEffectsVolume(Settings.EffectsGain());
	}
}

void ABattleController::HearSetting(ESetting Which)
{
	SetVolumes();
	if (Which == ESetting::Master || Which == ESetting::Effects)
	{
		UGameSound::Play(this, ESound::Strike);
	}
}

/** Runs behind the settings screen too: the battle waits there, but the music plays on so its volume can be judged. */
void ABattleController::TickSound()
{
	SetVolumes();
	if (UGameSound* Sound = UGameSound::Get(this))
	{
		Sound->Follow(PieceNow());
		Sound->Breathe(AirNow());
	}
}

/** Crickets after dark, water where there is much of it, and birds otherwise. Fog hushes everything. */
EAir ABattleController::AirNow() const
{
	if (Screen == EScreen::Title)
	{
		return EAir::None;
	}
	if (!IsBattle())
	{
		return EAir::Night; // the camp, and the ending by the bell
	}
	const FBattle& B = Battle();
	if (B.IsFoggy())
	{
		return EAir::None;
	}
	if (Chapter.Hour == TEXT("night") || Chapter.Hour == TEXT("dusk"))
	{
		return EAir::Night;
	}
	int32 Wet = 0;
	for (const ETerrain T : B.Grid.Tiles)
	{
		Wet += T == ETerrain::Shallows || T == ETerrain::DeepWater ? 1 : 0;
	}
	return Wet * 6 > B.Grid.Tiles.Num() ? EAir::River : EAir::Day;
}

EMusic ABattleController::PieceNow() const
{
	const EOutcome Outcome = Battle().Outcome;
	if (Screen == EScreen::Title)
	{
		return EMusic::Title;
	}
	if (!IsBattle())
	{
		return EMusic::Camp; // and the ending, from the closing scene to the last page
	}
	if (Outcome != EOutcome::Ongoing && Screen != EScreen::Watching)
	{
		return Outcome == EOutcome::Victory ? EMusic::Camp : EMusic::Title;
	}
	return Screen == EScreen::Story && StageShown == 1 ? EMusic::Title : WarPiece(); // the title piece before the first move
}

/** The piece of whichever house sent the most foes. In a long battle it makes way for the other one every few rounds. */
EMusic ABattleController::WarPiece() const
{
	const FBattle& B = Battle();
	if ((ChapterName == Data.Ending.After && !Data.Ending.After.IsEmpty()) || Data.PartAfter(ChapterName))
	{
		return (B.Round - 1) / 5 % 2 == 0 ? EMusic::Last : EMusic::Registry;
	}
	const TPair<const TCHAR*, EMusic> Houses[] = { { TEXT("Registry"), EMusic::Registry }, { TEXT("Ishigane"), EMusic::Ishigane }, { TEXT("Shiomi"), EMusic::Shiomi }, { TEXT("Kurehana"), EMusic::Kurehana } };
	EMusic Theirs = EMusic::Battle;
	int32 Most = 0, Raiders = 0;
	for (const FUnit& U : B.Units)
	{
		Raiders += U.Team == ETeam::Enemy && U.House == TEXT("Raiders") ? 1 : 0;
	}
	for (const auto& House : Houses)
	{
		int32 Count = 0;
		for (const FUnit& U : B.Units)
		{
			Count += U.Team == ETeam::Enemy && U.House == House.Key ? 1 : 0;
		}
		if (Count > Most)
		{
			Most = Count;
			Theirs = House.Value;
		}
	}
	const bool bTheirs = Most > 0 && Most * 2 >= Raiders;
	const EMusic First = bTheirs ? Theirs : EMusic::Battle;
	// Raiders have no house. Where they fight alone, the tide's piece or the quick one takes the second turn.
	const EMusic Second = bTheirs ? EMusic::Battle : Chapter.Hour == TEXT("night") || Chapter.Hour == TEXT("dusk") ? EMusic::Kurehana : EMusic::Shiomi;
	return (B.Round - 1) / 5 % 2 == 0 ? First : Second;
}

/** The pad's cursor goes along, or its next step would pull the camera back. */
void ABattleController::LookedAt(FIntPoint Tile)
{
	if (bPad && Battle().Grid.Contains(Tile) && (Screen == EScreen::Choosing || Screen == EScreen::Selected))
	{
		PadTo(Tile);
	}
}

void ABattleController::LookAtToll()
{
	if (Stage && IsBattle())
	{
		LookedAt(Stage->LookAtNextTollPlace());
	}
}

void ABattleController::LookAtGoal()
{
	if (Stage && IsBattle())
	{
		LookedAt(Stage->LookAtNextGoalPlace(Battle()));
	}
}

void ABattleController::StartEventSound(const FBattleEvent& Event)
{
	ESound Sound;
	if (Event.Type == EEvent::Retreat && Battle().Units[Event.Unit].Move == 0)
	{
		UGameSound::Play(this, ESound::Douse); // a lantern has no charm to ring
	}
	else if (SoundOf(Event, Sound))
	{
		UGameSound::Play(this, Sound);
	}
	if (Event.Type == EEvent::Toll && Event.Text == TollName(EToll::GraveFog))
	{
		UGameSound::Play(this, ESound::Fog);
	}
	if ((Event.Type == EEvent::Strike || Event.Type == EEvent::Miss) && IsShot(Event))
	{
		UGameSound::Play(this, ESound::Bow);
	}
}

bool ABattleController::IsShot(const FBattleEvent& Blow) const
{
	const FWeapon& Weapon = Battle().Units[Blow.Unit].Weapon;
	return Weapon.MinRange > 1 && !Weapon.bRitual; // a harpoon also stabs, so it lunges
}

/** The moment a blow arrives: a sound, a jolt, and the board holds its breath. */
void ABattleController::LandBlow(const FBattleEvent& Blow)
{
	const bool bLast = Queue.ContainsByPredicate([&Blow](const FBattleEvent& E) { return E.Type == EEvent::Retreat && E.Unit == Blow.Target; })
		&& !Queue.ContainsByPredicate([&](const FBattleEvent& E) { return &E > &Blow && E.Type == EEvent::Strike && E.Target == Blow.Target; });
	HoldTime = HitPause(Blow, bLast);
	Stage->Kick(HoldTime * 60.f);
	if (Blow.Type == EEvent::Strike)
	{
		Stage->Burst(EMote::Spark, Stage->Figures[Blow.Target].Home + FVector(0, 0, 48), Blow.bCrit ? 30 : 13);
	}
	const float Pitch = 0.94f + 0.03f * (Blow.Amount % 5);
	UGameSound::Play(this, Blow.Type == EEvent::Miss ? ESound::Miss : Blow.bCrit ? ESound::Critical : LandingOf(Battle().Units[Blow.Unit], Stage->Figures[Blow.Unit].Blow), 1.f, Pitch);
}

void ABattleController::StepSound(int32 Leg)
{
	const bool bHoof = Queue.IsValidIndex(QueueAt) && Battle().Units.IsValidIndex(Queue[QueueAt].Unit) && Battle().Units[Queue[QueueAt].Unit].bMounted;
	UGameSound::Play(this, bHoof ? ESound::Hoof : ESound::Step, 1.f, Leg % 2 ? 0.92f : 1.06f);
}

bool ABattleController::ShowRetreat(const FBattleEvent& Event, bool bFirst)
{
	FFigure& Figure = Stage->Figures[Event.Unit];
	const bool bRooted = Battle().Units[Event.Unit].Move == 0;
	if (bFirst)
	{
		Stage->FocusOn(Stage->TileAt(Figure.Home));
		Stage->Burst(EMote::Dust, Figure.Home + FVector(0, 0, 8), 12);
		Float(Event.Unit, bRooted ? TEXT("Goes dark") : TEXT("Retreats"), FLinearColor(1.f, 0.9f, 0.6f));
		Figure.HP = 0;
	}
	const float T = FMath::Min(1.f, EventTime / RetreatSeconds);
	FRetreatPose Pose = RetreatPose(T);
	if (bRooted)
	{
		// A lantern goes nowhere: it rocks, then sinks where it stands.
		Pose.bTurned = false;
		Pose.Away = Pose.Up = 0.f;
	}
	// Turn for home: heroes withdraw west, everyone else east.
	const float Yaw = !Pose.bTurned ? Figure.Root->GetRelativeRotation().Yaw : Battle().Units[Event.Unit].Team == ETeam::Player ? -90.f : 90.f;
	const FVector Way = FRotator(0.f, Yaw, 0.f).Vector();
	Figure.Root->SetRelativeRotation(FRotator(-Pose.Tilt, Yaw, 0.f));
	Figure.Root->SetRelativeLocation(Figure.Home + Way * Pose.Away + FVector(0, 0, Pose.Up));
	Figure.Root->SetRelativeScale3D(FVector(Pose.Scale));

	// The comrade who carries them comes over to help them up, then goes back to the line.
	if (Stage->Figures.IsValidIndex(Event.Target))
	{
		FFigure& Friend = Stage->Figures[Event.Target];
		const FVector To = Figure.Home - Friend.Home;
		const float Near = FMath::Sin(PI * T) * FMath::Min(60.f, To.Size2D() * 0.5f);
		Friend.Root->SetRelativeLocation(Friend.Home + To.GetSafeNormal2D() * Near + FVector(0, 0, FMath::Abs(FMath::Sin(T * PI * 5.f)) * 9.f * FMath::Sin(PI * T)));
	}
	if (T >= 1.f)
	{
		Figure.bVisible = false;
		Figure.Root->SetVisibility(false, true);
		return true;
	}
	return false;
}

bool ABattleController::ShowToll(const FBattleEvent& Event, bool bFirst)
{
	if (bFirst)
	{
		// The battle is ahead of the screen, so this toll is the latest one that is not still to come.
		const FTollEvent* Now = nullptr;
		for (const FTollEvent& Any : Battle().Tolls)
		{
			if (Any.Round <= Battle().Round && Event.Text == TollName(Any.Effect) && (!Now || Any.Round > Now->Round))
			{
				Now = &Any;
			}
		}
		Announce(FString::Printf(TEXT("The bell tolls: %s"), *Event.Text));
		BannerTime = TollSeconds * 0.8f;
		Stage->BeginToll(Now ? Now->Tiles : TArray<FIntPoint>());
		Stage->Kick(9.f);
	}
	Stage->PoseToll(FMath::Min(1.f, EventTime / TollSeconds));
	return EventTime >= TollSeconds;
}

/** Chapter 7 with a pad: arrows lead to the item and the exits, then a hero takes the item, undoes it and takes it again. */
bool ABattleController::TourGoal()
{
	const auto Seen = [this](FIntPoint P)
	{
		int32 Width = 0, Height = 0;
		GetViewportSize(Width, Height);
		FVector2D At;
		return ProjectWorldLocationToScreen(Stage->TileTop(P), At, true) && At.X > 0 && At.Y > 0 && At.X < Width && At.Y < Height;
	};
	return RunTour({
		[this]() { BannerTime = 0.f; Stage->FocusOn(FIntPoint(4, 12)); },
		[]() {},
		[]() {},
		[]() {},
		[this, Seen]() { TourCheck(TEXT("item and exits are out of view"), !Seen(Battle().ItemAt) && !Seen(Battle().Goal.Tiles[0])); Shot(TEXT("14c_goal_pointers")); },
		[this]() { TourPress(EKeys::G); },
		[]() {},
		[]() {},
		[]() {},
		[this, Seen]() { TourCheck(TEXT("G shows the item"), Seen(Battle().ItemAt)); TourPress(EKeys::Gamepad_LeftTrigger); },
		[]() {},
		[]() {},
		[]() {},
		[this, Seen]() { TourCheck(TEXT("the pad's LT shows the exits"), bPad && Seen(Battle().Goal.Tiles[0])); Shot(TEXT("14d_exits")); },
		[this]()
		{
			Chapter.Battle.Units[0].Pos = Battle().ItemAt + FIntPoint(0, 1);
			Stage->Sync(Battle());
			Select(0);
			PadTo(Battle().Units[0].Pos);
			TourPress(EKeys::Gamepad_DPad_Up);
		},
		[this]() { TourPress(EKeys::Gamepad_FaceButton_Bottom); },
		[this]() { TourCheck(TEXT("pad takes the item"), Battle().Holder == 0 && CanUndo()); TourPress(EKeys::Gamepad_FaceButton_Right); },
		[this]() { TourCheck(TEXT("pad puts it back"), Battle().Holder == INDEX_NONE && Screen == EScreen::Selected); TourPress(EKeys::Gamepad_FaceButton_Bottom); },
		[this]() { TourCheck(TEXT("and takes it again"), Battle().Holder == 0); },
	});
}

/** The camera turns with the pad's directions, danger is marked, and End turn asks before it wastes anyone's turn. */
bool ABattleController::TourLook()
{
	return RunTour({
		[this]() { BannerTime = 0.f; TourPress(EKeys::V); TourPress(EKeys::C); },
		[]() {},
		[]() {},
		[]() {},
		[this]()
		{
			TourCheck(TEXT("the camera turns"), Stage->OnBoard(FIntPoint(0, -1)) == FIntPoint(1, 0));
			TourCheck(TEXT("danger is shown"), bDanger && Battle().DangerZone().Contains(true));
			TourCheck(TEXT("a lesson is shown"), !Lesson().IsEmpty());
			Shot(TEXT("2f_turned_danger"));
		},
		[this]() { TourPress(EKeys::E); },
		[this]() { TourCheck(TEXT("End turn asks first"), bAskEndTurn && Battle().Phase == ETeam::Player && Battle().Round == 1 && Screen == EScreen::Selected); TourPress(EKeys::Q); TourPress(EKeys::V); },
		[]() {},
		[]() {},
		[this]() { TourCheck(TEXT("and all is as it was"), !bDanger && Stage->OnBoard(FIntPoint(0, -1)) == FIntPoint(0, -1)); bAskEndTurn = false; BannerTime = 0.f; },
	});
}

/** Kanae's art, by key; then the battle is put back as it was. */
bool ABattleController::TourArt()
{
	return RunTour({
		[this]() { TourKept = Battle(); TourCheck(TEXT("an art is ready"), CanUseArt()); TourPress(EKeys::X); },
		[this]() { TourCheck(TEXT("the art is used, and the turn goes on"), Battle().Units[0].bArtUsed && Battle().Units[0].ResolvePhases > 0 && Screen == EScreen::Selected && !CanUseArt()); },
		[this]()
		{
			Chapter.Battle = TourKept;
			History.Reset();
			Stage->Sync(Battle());
			Select(0);
			BannerTime = 0.f;
			TourCheck(TEXT("and can be given back"), CanUseArt());
		},
	});
}

/** With the camera sent far from the marked tiles, an arrow points to them and T goes there. */
bool ABattleController::TourToll()
{
	const auto Seen = [this]()
	{
		int32 Width = 0, Height = 0;
		GetViewportSize(Width, Height);
		return Stage->TollTiles.ContainsByPredicate([&](const FIntPoint& P)
		{
			FVector2D At;
			return ProjectWorldLocationToScreen(Stage->TileTop(P), At, true) && At.X > 0 && At.Y > 0 && At.X < Width && At.Y < Height;
		});
	};
	return RunTour({
		[this]() { BannerTime = 0.f; Stage->FocusOn(FIntPoint(0, 0)); },
		[]() {},
		[]() {},
		[this, Seen]() { TourCheck(TEXT("marked tiles are out of view"), Stage->TollTiles.Num() > 0 && !Seen()); Shot(TEXT("2e_toll_pointer")); },
		[this]() { TourPress(EKeys::T); },
		[]() {},
		[]() {},
		[this, Seen]() { TourCheck(TEXT("T brings them into view"), Seen()); Stage->FocusOn(Battle().Units[0].Pos + FIntPoint(3, 0)); },
		[]() {},
	});
}
