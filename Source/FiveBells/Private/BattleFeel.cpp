#include "BattleFeel.h"

namespace FiveBells
{
	float HitPause(const FBattleEvent& Blow, bool bForcesRetreat)
	{
		return Blow.Type != EEvent::Strike ? 0.f : 0.05f + (Blow.bCrit ? 0.07f : 0.f) + (bForcesRetreat ? 0.08f : 0.f);
	}

	FRetreatPose RetreatPose(float T)
	{
		constexpr float Turn = 0.42f; // the charm rings first, then the figure goes
		T = FMath::Clamp(T, 0.f, 1.f);
		FRetreatPose Pose;
		if (T < Turn)
		{
			// Rocked back by the blow, a wobble, then upright again.
			const float K = T / Turn;
			Pose.Tilt = -26.f * FMath::Sin(PI * FMath::Sqrt(K)) + 5.f * FMath::Sin(K * PI * 6.f) * (1.f - K);
			Pose.Away = -16.f * FMath::Sin(PI * K);
			return Pose;
		}
		const float K = (T - Turn) / (1.f - Turn);
		Pose.bTurned = true;
		Pose.Away = 330.f * FMath::Pow(K, 1.6f);
		Pose.Up = FMath::Abs(FMath::Sin(K * PI * 4.f)) * 20.f * (1.f - 0.5f * K);
		Pose.Tilt = 12.f * FMath::Sin(PI * K); // leaning into the way home
		Pose.Scale = 1.f - 0.95f * FMath::SmoothStep(0.7f, 1.f, K);
		return Pose;
	}

	float TollSwing(float T)
	{
		return 24.f * FMath::Sin(T * PI * 5.f) * FMath::Square(1.f - FMath::Clamp(T, 0.f, 1.f));
	}

	float TollPresence(float T)
	{
		return FMath::SmoothStep(0.f, 0.1f, T) * (1.f - FMath::SmoothStep(0.85f, 1.f, T));
	}

	float TollHop(float T, float DistanceInTiles)
	{
		const float Since = (T - 0.1f) * 22.f - DistanceInTiles; // the ring crosses 22 tiles in one toll
		return Since > 0.f && Since < 2.f ? 18.f * FMath::Sin(Since * PI / 2.f) : 0.f;
	}

	ESound LandingOf(const FUnit& Who, int32 Blow)
{
	switch (Blow)
	{
	case 2: return ESound::Thrust;
	case 3: return ESound::ArrowHit;
	case 4: return ESound::Ward;
	case 5: return ESound::Punch;
	default: return Who.Weapon.Might >= 7 && Who.Weapon.Crit == 0 ? ESound::Strike : ESound::Cut;
	}
}

bool SoundOf(const FBattleEvent& Event, ESound& Out)
	{
		switch (Event.Type)
		{
		case EEvent::Retreat:      Out = ESound::Charm; return true;
		case EEvent::Arrive:
		case EEvent::Heal:         Out = ESound::Heal; return true;
		case EEvent::Scroll:
		case EEvent::Art:
		case EEvent::BondRank:
		case EEvent::LevelUp:      Out = ESound::LevelUp; return true;
		case EEvent::Beacon:
		case EEvent::Metals:       Out = ESound::Flame; return true;
		case EEvent::Gate:         Out = ESound::Drop; return true;
		case EEvent::ArtReady:
		case EEvent::Stage:        Out = ESound::Alarm; return true;
		case EEvent::ItemTaken:    Out = ESound::Alarm; return true;
		case EEvent::ItemDropped:  Out = ESound::Drop; return true;
		case EEvent::Toll:         Out = ESound::Toll; return true;
		case EEvent::TilesChanged: Out = ESound::Water; return true;
		case EEvent::Spawn:        Out = ESound::Rise; return true;
		case EEvent::PhaseStart:   Out = Event.Team == ETeam::Player ? ESound::HeroPhase : ESound::EnemyPhase; return true;
		case EEvent::Victory:      Out = ESound::Victory; return true;
		case EEvent::Defeat:       Out = ESound::Defeat; return true;
		default:                   return false;
		}
	}

	TArray<TArray<FIntPoint>> TollPlaces(TConstArrayView<FIntPoint> Tiles)
	{
		TArray<TArray<FIntPoint>> Places;
		TArray<FIntPoint> Left(Tiles);
		while (Left.Num() > 0)
		{
			TArray<FIntPoint>& Place = Places.AddDefaulted_GetRef();
			Place.Add(Left[0]);
			Left.RemoveAt(0);
			for (int32 I = 0; I < Place.Num(); ++I)
			{
				for (int32 J = Left.Num() - 1; J >= 0; --J)
				{
					if (Distance(Place[I], Left[J]) <= 3)
					{
						Place.Add(Left[J]);
						Left.RemoveAt(J);
					}
				}
			}
		}
		return Places;
	}

	TArray<FGoalPlace> GoalPlaces(TConstArrayView<FGoalMark> Marks)
	{
		TArray<FGoalPlace> Out;
		TArray<FString> Names;
		for (const FGoalMark& Mark : Marks)
		{
			if (!Mark.bDone)
			{
				Names.AddUnique(Mark.Text);
			}
		}
		for (const FString& Name : Names)
		{
			TArray<FIntPoint> Tiles;
			for (const FGoalMark& Mark : Marks)
			{
				if (!Mark.bDone && Mark.Text == Name)
				{
					Tiles.Add(Mark.Tile);
				}
			}
			for (const TArray<FIntPoint>& Place : TollPlaces(Tiles))
			{
				Out.Add({ Name, Place });
			}
		}
		return Out;
	}

	FVector2D EdgeTowards(FVector2D At, FVector2D Screen, const FMargin& Margin)
	{
		const FVector2D Low(Margin.Left, Margin.Top);
		const FVector2D High(Screen.X - Margin.Right, Screen.Y - Margin.Bottom);
		const FVector2D Middle = (Low + High) / 2.0;
		const FVector2D Way = At - Middle;
		const double Reach = FMath::Max3(FMath::Abs(Way.X) / FMath::Max(1.0, (High.X - Low.X) / 2.0), FMath::Abs(Way.Y) / FMath::Max(1.0, (High.Y - Low.Y) / 2.0), 1.0);
		return Middle + Way / Reach;
	}
}
