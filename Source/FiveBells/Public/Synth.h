#pragma once

#include "CoreMinimal.h"

/**
 * Every sound in the game, computed from sines, noise and plucked-string loops. Nothing is recorded or loaded.
 * Pure functions of their argument: the same call always gives the same samples. Safe on any thread.
 */
namespace FiveBells
{
	enum class ESound : uint8
	{
		Click, Select, Cancel, Page,               // hands on the board
		Step, Strike, Critical, Miss, Bow, Heal,   // the fight
		Charm,                                     // the brass charm that calls a retreat
		LevelUp, HeroPhase, EnemyPhase,
		Toll,                                      // the cracked bell
		NewBell,                                   // the whole one, at the end
		Water, Fog, Rise,                          // what the bell brings
		Rewind,                                    // the bell backward
		Flame, Douse,                              // a beacon lit, a lantern gone dark
		Alarm, Drop,                               // the goal's item taken, and let fall
		Victory, Defeat,
		Cut, Thrust, ArrowHit, Punch, Ward,        // how a blow lands, by what struck it. Strike is for clubs and mauls
		Hoof,
		Num
	};

	/** Battle is the raiders' piece. The houses have their own, and Last is for the end of the story. */
	enum class EMusic : uint8 { None, Title, Camp, Battle, Registry, Ishigane, Shiomi, Kurehana, Last, Num };

	/** What a place sounds like when nobody does anything. */
	enum class EAir : uint8 { None, Day, Night, River, Num };

	struct FClip
	{
		static constexpr int32 Rate = 44100;
		static constexpr int32 Channels = 2;

		TArray<int16> Samples; // left, right, left, right
		bool bLoop = false;

		int32 Frames() const { return Samples.Num() / Channels; }
		float Seconds() const { return float(Frames()) / Rate; }
	};

	FIVEBELLS_API const TCHAR* SoundName(ESound Sound);
	FIVEBELLS_API const TCHAR* MusicName(EMusic Music);
	FIVEBELLS_API FClip MakeSound(ESound Sound);
	/** A seamless loop. Notes that ring past the end carry on over the start. */
	FIVEBELLS_API FClip MakeMusic(EMusic Music);
	FIVEBELLS_API const TCHAR* AirName(EAir Air);
	/** A seamless loop, far quieter than music. */
	FIVEBELLS_API FClip MakeAir(EAir Air);
	/** Copies the next samples and moves At along. Past the end it writes silence, or starts over if the clip loops. */
	FIVEBELLS_API void ReadClip(const FClip& Clip, int32& At, int16* Out, int32 Count);
	/** The clip as the bytes of a .wav file. */
	FIVEBELLS_API TArray<uint8> ToWav(const FClip& Clip);
}
