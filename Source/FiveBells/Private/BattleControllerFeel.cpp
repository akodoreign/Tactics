// How the controller sounds, and the two longest pieces of its playback: a retreat and the Toll.
#include "BattleController.h"
#include "BattleFeel.h"
#include "GameSound.h"

using namespace FiveBells;

namespace
{
	constexpr float RetreatSeconds = 1.4f;
	constexpr float TollSeconds = 2.8f;
}

void ABattleController::TickSound()
{
	UGameSound* Sound = UGameSound::Get(this);
	if (!Sound)
	{
		return;
	}
	const EOutcome Outcome = Battle().Outcome;
	EMusic Piece = EMusic::Battle;
	if (Screen == EScreen::Title)
	{
		Piece = EMusic::Title;
	}
	else if (!IsBattle())
	{
		Piece = EMusic::Camp;
	}
	else if (Outcome != EOutcome::Ongoing && Screen != EScreen::Watching)
	{
		Piece = Outcome == EOutcome::Victory ? EMusic::Camp : EMusic::Title;
	}
	else if (Screen == EScreen::Story)
	{
		Piece = EMusic::Title; // before the first move
	}
	Sound->Follow(Piece);
}

void ABattleController::LookAtToll()
{
	if (Stage && IsBattle())
	{
		Stage->LookAtNextTollPlace();
	}
}

void ABattleController::StartEventSound(const FBattleEvent& Event)
{
	ESound Sound;
	if (SoundOf(Event, Sound))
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
	return Weapon.MaxRange > 1 && !Weapon.bRitual;
}

/** The moment a blow arrives: a sound, a jolt, and the board holds its breath. */
void ABattleController::LandBlow(const FBattleEvent& Blow)
{
	const bool bLast = Queue.ContainsByPredicate([&Blow](const FBattleEvent& E) { return E.Type == EEvent::Retreat && E.Unit == Blow.Target; })
		&& !Queue.ContainsByPredicate([&](const FBattleEvent& E) { return &E > &Blow && E.Type == EEvent::Strike && E.Target == Blow.Target; });
	HoldTime = HitPause(Blow, bLast);
	Stage->Kick(HoldTime * 60.f);
	const float Pitch = 0.94f + 0.03f * (Blow.Amount % 5);
	UGameSound::Play(this, Blow.Type == EEvent::Miss ? ESound::Miss : Blow.bCrit ? ESound::Critical : ESound::Strike, 1.f, Pitch);
}

void ABattleController::StepSound(int32 Leg)
{
	UGameSound::Play(this, ESound::Step, 1.f, Leg % 2 ? 0.92f : 1.06f);
}

bool ABattleController::ShowRetreat(const FBattleEvent& Event, bool bFirst)
{
	FFigure& Figure = Stage->Figures[Event.Unit];
	if (bFirst)
	{
		Stage->FocusOn(Stage->TileAt(Figure.Home));
		Float(Event.Unit, TEXT("Retreats"), FLinearColor(1.f, 0.9f, 0.6f));
		Figure.HP = 0;
	}
	const float T = FMath::Min(1.f, EventTime / RetreatSeconds);
	const FRetreatPose Pose = RetreatPose(T);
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
