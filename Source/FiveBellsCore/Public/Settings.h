#pragma once

#include "CoreMinimal.h"

namespace FiveBells
{
	/** The rows of the settings screen, in order. */
	enum class ESetting : uint8 { Speed, Window, Graphics, Text, Master, Music, Effects, Lessons, Num };

	/** What the player prefers, whatever campaign is being played. Kept in its own file, never in a campaign save. */
	struct FIVEBELLSCORE_API FSettings
	{
		static constexpr int32 FastestSpeed = 2;
		static constexpr int32 FullVolume = 10;

		int32 Speed = 0; // 0 normal, 1 brisk, 2 fast
		bool bFullScreen = false;
		int32 Graphics = 1; // 0 light, for weaker computers, 1 full
		int32 Text = 0;     // 0 normal, 1 large, 2 largest
		int32 Master = 8; // volumes run from 0 to FullVolume
		int32 Music = 7;
		int32 Effects = 8;
		bool bLessons = true; // short explanations during the first chapters

		/** How many times faster than normal a battle plays back. */
		float PlaySpeed() const { return 1.f + 0.5f * Speed; }
		/** How much larger than normal words and panels are. */
		float TextScale() const { return 1.f + 0.13f * Text; }
		/** 0 to 1, with the master volume counted in. */
		float MusicGain() const { return Gain(Music); }
		float EffectsGain() const { return Gain(Effects); }

		/** Moves one setting up or down a step. False if it was already at that end. */
		bool Step(ESetting Which, int32 Direction);
		/** One step up, or back to the lowest from the highest. */
		void Cycle(ESetting Which);
		FString ValueText(ESetting Which) const;

		bool operator==(const FSettings&) const = default;

	private:
		float Gain(int32 Volume) const { return static_cast<float>(Master * Volume) / (FullVolume * FullVolume); }
		int32 Get(ESetting Which) const;
		void Set(ESetting Which, int32 Value);
	};

	FIVEBELLSCORE_API const TCHAR* SettingName(ESetting Which);

	FIVEBELLSCORE_API FString SettingsToJson(const FSettings& Settings);
	/** Anything missing or out of range keeps its default: a damaged settings file is never worth stopping for. */
	FIVEBELLSCORE_API FSettings SettingsFromJson(const FString& Json);
	FIVEBELLSCORE_API bool WriteSettings(const FString& Path, const FSettings& Settings);
	/** Defaults if there is no file. */
	FIVEBELLSCORE_API FSettings ReadSettings(const FString& Path);
}
