#pragma once

#include "Battle.h"
#include "CoreMinimal.h"
#include "Layout/Margin.h"
#include "Synth.h"

/** The numbers behind how a battle moves and sounds. No actors, so they can be tested without a world. */
namespace FiveBells
{
	/** How long the board holds still when a blow lands, in seconds. */
	float HitPause(const FBattleEvent& Blow, bool bForcesRetreat);

	/** How a retreating figure stands, T running from 0 to 1. */
	struct FRetreatPose
	{
		float Tilt = 0.f;    // degrees; negative leans back
		float Away = 0.f;    // distance along the way it faces
		float Up = 0.f;
		float Scale = 1.f;
		bool bTurned = false; // now facing home
	};
	FRetreatPose RetreatPose(float T);

	/** How far the bell has swung, in degrees. It hangs still again at the end. */
	float TollSwing(float T);
	/** How far the bell has come into view: 0 away, 1 hanging over the board. */
	float TollPresence(float T);
	/** How high a figure is thrown as the ring passes under it. */
	float TollHop(float T, float DistanceInTiles);

	/** How a blow lands that hits: Blow is the kind of movement, from figure.py. Clubs and mauls thump, whatever their wielder does. */
	ESound LandingOf(const FUnit& Who, int32 Blow);
	/** The sound that goes with the start of an event. False if it has none, or has it later, as a blow does. */
	bool SoundOf(const FBattleEvent& Event, ESound& Out);

	/** Marked tiles that lie near each other, as one place. */
	TArray<TArray<FIntPoint>> TollPlaces(TConstArrayView<FIntPoint> Tiles);
	/** What the goal still needs, grouped the same way: things with one name that lie near each other. */
	struct FGoalPlace
	{
		FString Name;
		TArray<FIntPoint> Tiles;
	};
	TArray<FGoalPlace> GoalPlaces(TConstArrayView<FGoalMark> Marks);
	/** The point on the edge of a screen, Margin in from its sides, that lies in the direction of At. */
	FVector2D EdgeTowards(FVector2D At, FVector2D Screen, const FMargin& Margin);
}
