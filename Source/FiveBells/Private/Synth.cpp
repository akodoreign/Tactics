#include "Synth.h"

#include "Algo/Reverse.h"
#include "Math/RandomStream.h"

namespace FiveBells
{
namespace SynthParts
{
	constexpr float PerSecond = FClip::Rate;

	int32 FramesIn(float Seconds) { return FMath::RoundToInt32(Seconds * PerSecond); }
	float Midi(int32 Pitch) { return 440.f * FMath::Pow(2.f, (Pitch - 69) / 12.f); }

	/** One partial of a struck thing: how high, how loud, how many seconds until it has faded by 60 dB. */
	struct FPartial { float Ratio, Gain, Fade; };

	/** A stereo strip of samples. On a loop, whatever runs past the end lands on the start. */
	struct FTape
	{
		TArray<float> L, R;
		bool bLoop;

		FTape(float Seconds, bool bInLoop) : bLoop(bInLoop)
		{
			L.SetNumZeroed(FramesIn(Seconds));
			R.SetNumZeroed(L.Num());
		}

		int32 Num() const { return L.Num(); }

		void Add(int32 At, float Value, float Pan)
		{
			if (bLoop)
			{
				At %= Num();
			}
			if (At >= 0 && At < Num())
			{
				L[At] += Value * (1.f - FMath::Max(0.f, Pan));
				R[At] += Value * (1.f + FMath::Min(0.f, Pan));
			}
		}

		/** Decaying sines, the sound of anything that rings. */
		void Ring(float Start, float Freq, TConstArrayView<FPartial> Partials, float Gain, float Pan = 0.f, float Attack = 0.001f)
		{
			for (const FPartial& P : Partials)
			{
				const double Turn = 2.0 * PI * Freq * P.Ratio / PerSecond;
				if (Turn > 0.9 * PI)
				{
					continue; // too high to exist at this sample rate
				}
				const float Fall = FMath::Exp(-6.91f / (P.Fade * PerSecond));
				float Level = Gain * P.Gain;
				const int32 First = FramesIn(Start);
				const int32 Count = FramesIn(P.Fade * 1.3f);
				for (int32 I = 0; I < Count; ++I)
				{
					Add(First + I, float(FMath::Sin(Turn * I)) * Level * FMath::Min(1.f, I / (Attack * PerSecond)), Pan);
					Level *= Fall;
				}
			}
		}

		/** A plucked string: a burst of noise going round a delay line that dulls it a little each time. */
		void Pluck(float Start, float Freq, float Gain, float Fade, float Bright, float Pan, int32 Seed)
		{
			const float Period = PerSecond / Freq - 0.5f; // the averaging below is worth half a sample
			const int32 Whole = FMath::Max(2, FMath::FloorToInt32(Period - 0.2f));
			const float Part = Period - Whole;
			const float Tune = (1.f - Part) / (1.f + Part);
			const float Keep = FMath::Exp(-6.91f / (Fade * Freq));
			TArray<float> Line;
			Line.SetNumUninitialized(Whole);
			const FRandomStream Noise(Seed);
			// Fingertip, not plectrum: the noise is dulled twice, so the note outweighs the click.
			float Dull = 0.f, Duller = 0.f, Mean = 0.f, Power = 0.f;
			for (int32 I = -Whole; I < Whole; ++I)
			{
				Dull += (Noise.FRandRange(-1.f, 1.f) - Dull) * Bright;
				Duller += (Dull - Duller) * Bright;
				if (I >= 0)
				{
					Line[I] = Duller;
					Mean += Duller / Whole;
				}
			}
			for (float& X : Line)
			{
				X -= Mean;
				Power += X * X / Whole;
			}
			const float Even = Gain * 0.4f / FMath::Sqrt(FMath::Max(Power, 1e-6f));
			const int32 First = FramesIn(Start);
			const int32 Count = FramesIn(Fade);
			float Last = 0.f, TuneIn = 0.f, TuneOut = 0.f;
			for (int32 I = 0; I < Count; ++I)
			{
				float& Slot = Line[I % Whole];
				const float Now = Slot;
				const float Soft = 0.5f * (Now + Last) * Keep;
				Last = Now;
				TuneOut = Tune * Soft + TuneIn - Tune * TuneOut;
				TuneIn = Soft;
				Slot = TuneOut;
				const float Edge = FMath::Min(1.f, I / 130.f) * FMath::Min(1.f, (Count - I) / 2000.f);
				Add(First + I, Now * Even * Edge, Pan);
			}
		}

		/** A drum skin: a sine that drops in pitch, with a slap of dull noise. */
		void Drum(float Start, float Freq, float Gain, float Fade, float Slap, float Pan, int32 Seed)
		{
			const FRandomStream Noise(Seed);
			const int32 First = FramesIn(Start);
			const int32 Count = FramesIn(Fade * 1.3f);
			double Phase = 0.0;
			float Dull = 0.f;
			for (int32 I = 0; I < Count; ++I)
			{
				const float T = I / PerSecond;
				Phase += 2.0 * PI * Freq * (1.f + 1.1f * FMath::Exp(-T * 32.f)) / PerSecond;
				Dull += (Noise.FRandRange(-1.f, 1.f) - Dull) * 0.25f;
				const float Body = float(FMath::Sin(Phase)) * FMath::Exp(-6.91f * T / Fade);
				Add(First + I, (Body + Dull * Slap * FMath::Exp(-T * 70.f)) * Gain * FMath::Min(1.f, I / 30.f), Pan);
			}
		}

		/** Noise through a moving band: wind, water, a blade through air. Shape gives loudness over 0 to 1. */
		void Rush(float Start, float Seconds, float FromHz, float ToHz, float Width, float Gain, float Pan, int32 Seed, TFunctionRef<float(float)> Shape)
		{
			const FRandomStream Noise(Seed);
			const int32 First = FramesIn(Start);
			const int32 Count = FramesIn(Seconds);
			float Low = 0.f, Band = 0.f;
			for (int32 I = 0; I < Count; ++I)
			{
				const float T = float(I) / Count;
				const float F = 2.f * FMath::Sin(PI * FromHz * FMath::Pow(ToHz / FromHz, T) / PerSecond);
				Low += F * Band;
				Band += F * (Noise.FRandRange(-1.f, 1.f) - Low - Width * Band);
				Add(First + I, Band * Width * Gain * Shape(T), Pan);
			}
		}

		/** A short tone that glides: a bird, or one scrape of a cricket's wing. */
		void Chirp(float Start, float Seconds, float FromHz, float ToHz, float Gain, float Pan)
		{
			const int32 First = FramesIn(Start);
			const int32 Count = FramesIn(Seconds);
			double Phase = 0.0;
			for (int32 I = 0; I < Count; ++I)
			{
				const float T = float(I) / Count;
				Phase += 2.0 * PI * FMath::Lerp(FromHz, ToHz, FMath::Sin(T * PI * 0.5f)) / PerSecond;
				Add(First + I, float(FMath::Sin(Phase)) * FMath::Square(FMath::Sin(PI * T)) * Gain, Pan);
			}
		}

		/** A bamboo-like breath tone with a slow start and a little shake. */
		void Breath(float Start, float Seconds, float Freq, float Gain, float Pan, int32 Seed)
		{
			const FRandomStream Noise(Seed);
			const int32 First = FramesIn(Start);
			const int32 Count = FramesIn(Seconds);
			double Phase = 0.0;
			float Air = 0.f;
			for (int32 I = 0; I < Count; ++I)
			{
				const float T = I / PerSecond;
				const float Shake = FMath::Sin(2.f * PI * 4.7f * T) * 0.005f * FMath::Clamp((T - 0.3f) * 2.f, 0.f, 1.f);
				const float Scoop = -0.03f * FMath::Exp(-T * 14.f);
				Phase += 2.0 * PI * Freq * (1.f + Shake + Scoop) / PerSecond;
				Air += (Noise.FRandRange(-1.f, 1.f) - Air) * 0.2f;
				const float Edge = FMath::SmoothStep(0.f, 0.11f, T) * FMath::SmoothStep(0.f, 0.22f, Seconds - T);
				const float Tone = float(FMath::Sin(Phase) + 0.22 * FMath::Sin(2.0 * Phase) + 0.09 * FMath::Sin(3.0 * Phase));
				Add(First + I, (Tone + Air * 0.22f) * Gain * Edge, Pan);
			}
		}

		/** A held tone under the whole loop. Its pitch is nudged so that whole waves fit, which leaves no seam. */
		void Drone(float Freq, float Gain, float Pan, int32 SwellsPerLoop)
		{
			const double Waves = FMath::RoundToDouble(double(Freq) * Num() / PerSecond);
			for (int32 I = 0; I < Num(); ++I)
			{
				const double T = 2.0 * PI * I / Num();
				const double Tone = FMath::Sin(T * Waves) + 0.4 * FMath::Sin(T * Waves * 2.0) + 0.16 * FMath::Sin(T * Waves * 3.0);
				Add(I, float(Tone * (0.7 + 0.3 * FMath::Sin(T * SwellsPerLoop))) * Gain, Pan);
			}
		}

		/** A small hall: four echoing combs and two smearing passes a side. */
		void Hall(float Wet, float Tail)
		{
			static const int32 Combs[] = { 1557, 1617, 1491, 1422 };
			static const int32 Smears[] = { 225, 556 };
			const auto Side = [&](TArray<float>& X, int32 Spread)
			{
				TArray<float> Echo[4], Smear[2];
				float Dull[4] = {};
				for (int32 C = 0; C < 4; ++C) { Echo[C].SetNumZeroed(Combs[C] + Spread); }
				for (int32 S = 0; S < 2; ++S) { Smear[S].SetNumZeroed(Smears[S] + Spread); }
				const TArray<float> Dry = X;
				// A loop is played through once first, so the hall already holds the end when the start comes.
				const int32 Lead = bLoop ? X.Num() : 0;
				for (int32 I = 0; I < Lead + X.Num(); ++I)
				{
					const float In = Dry[I % X.Num()] * 0.25f;
					float Out = 0.f;
					for (int32 C = 0; C < 4; ++C)
					{
						float& Slot = Echo[C][I % Echo[C].Num()];
						Out += Slot;
						Dull[C] += (Slot - Dull[C]) * 0.6f;
						Slot = In + Dull[C] * Tail;
					}
					for (int32 S = 0; S < 2; ++S)
					{
						float& Slot = Smear[S][I % Smear[S].Num()];
						const float Held = Slot;
						Slot = Out + Held * 0.5f;
						Out = Held - Slot * 0.5f;
					}
					if (I >= Lead)
					{
						X[I - Lead] += Out * Wet;
					}
				}
			};
			Side(L, 0);
			Side(R, 23);
		}

		/** Removes any standing offset, sets the loudest point to Peak and rounds to 16 bits. */
		FClip Finish(float Peak)
		{
			for (TArray<float>* X : { &L, &R })
			{
				float Slow = 0.f;
				for (int32 Pass = bLoop ? 0 : 1; Pass < 2; ++Pass)
				{
					for (float& V : *X)
					{
						Slow += (V - Slow) * 0.0025f;
						if (Pass == 1)
						{
							V -= Slow;
						}
					}
				}
			}
			const int32 In = FramesIn(0.0008f);
			const int32 Out = FMath::Min(FramesIn(0.06f), Num() / 3);
			float Top = 1e-6f;
			for (int32 I = 0; I < Num(); ++I)
			{
				if (!bLoop)
				{
					const float Edge = FMath::Min3(1.f, float(I) / In, float(Num() - 1 - I) / Out);
					L[I] *= Edge;
					R[I] *= Edge;
				}
				Top = FMath::Max3(Top, FMath::Abs(L[I]), FMath::Abs(R[I]));
			}
			FClip Clip;
			Clip.bLoop = bLoop;
			Clip.Samples.SetNumUninitialized(Num() * 2);
			const float Scale = Peak * 32767.f / Top;
			for (int32 I = 0; I < Num(); ++I)
			{
				Clip.Samples[I * 2] = static_cast<int16>(FMath::RoundToInt32(L[I] * Scale));
				Clip.Samples[I * 2 + 1] = static_cast<int16>(FMath::RoundToInt32(R[I] * Scale));
			}
			return Clip;
		}
	};

	// Struck brass: small and clear. The same partials serve the charm, healing and level chimes.
	const FPartial Brass[] = { { 1.f, 1.f, 1.f }, { 2.76f, 0.45f, 0.55f }, { 5.4f, 0.22f, 0.25f }, { 8.93f, 0.08f, 0.12f } };
	// Turned wood knocked on wood.
	const FPartial Wood[] = { { 1.f, 1.f, 0.07f }, { 2.4f, 0.5f, 0.045f }, { 4.1f, 0.25f, 0.025f } };
	const FPartial Blade[] = { { 1.f, 0.5f, 0.35f }, { 1.63f, 0.6f, 0.3f }, { 2.71f, 0.5f, 0.22f }, { 4.05f, 0.35f, 0.15f }, { 5.9f, 0.2f, 0.09f } };

	/**
	 * The great bell. A cast bell's partials are not whole multiples; the low hum lasts longest. Each has a
	 * close twin, which makes the slow wavering, and the crack chokes the upper ones and rattles after the blow.
	 */
	void GreatBell(FTape& Tape, float Start, float Prime, float Gain)
	{
		const FPartial Cast[] = {
			{ 0.5f, 0.5f, 18.f }, { 0.503f, 0.3f, 16.f },
			{ 1.f, 0.65f, 12.f }, { 1.005f, 0.4f, 11.f },
			{ 1.19f, 0.7f, 9.f }, { 1.199f, 0.4f, 8.f },
			{ 1.52f, 0.4f, 5.f }, { 2.f, 1.1f, 6.5f }, { 2.013f, 0.6f, 6.f },
			{ 2.61f, 0.65f, 3.2f }, { 3.02f, 0.5f, 2.6f }, { 4.13f, 0.32f, 1.6f }, { 5.38f, 0.14f, 0.7f }, { 6.8f, 0.1f, 0.4f } };
		Tape.Ring(Start, Prime, Cast, Gain, 0.f, 0.004f);
		// the wooden beam
		Tape.Drum(Start, Prime * 0.62f, Gain * 0.9f, 0.18f, 1.2f, 0.f, 11);
		// the crack: its two lips meet once per wave of the hum
		const FRandomStream Noise(29);
		const int32 First = FramesIn(Start);
		float Dull = 0.f, Before = 0.f;
		for (int32 I = 0; I < FramesIn(0.9f); ++I)
		{
			const float T = I / PerSecond;
			const float Lips = FMath::Max(0.f, FMath::Sin(2.f * PI * Prime * 0.5f * T) - 0.72f) * 3.5f;
			Dull += (Noise.FRandRange(-1.f, 1.f) - Dull) * 0.35f;
			const float Buzz = Dull - Before;
			Before = Dull;
			Tape.Add(First + I, Buzz * Lips * Gain * 1.6f * FMath::Exp(-T * 5.f) * FMath::Min(1.f, T * 60.f), 0.15f);
		}
	}

	/** The bell cast at the end: the same pitch and the same voices, but none has a twin, so it does not waver, and nothing chokes the upper ones. */
	void WholeBell(FTape& Tape, float Start, float Prime, float Gain)
	{
		const FPartial Cast[] = {
			{ 0.5f, 0.7f, 18.f }, { 1.f, 0.95f, 13.f }, { 1.19f, 0.8f, 10.f }, { 1.5f, 0.45f, 8.f }, { 2.f, 1.4f, 9.f },
			{ 2.61f, 0.6f, 5.5f }, { 3.f, 0.55f, 4.5f }, { 4.f, 0.4f, 3.f }, { 5.38f, 0.17f, 1.6f }, { 6.8f, 0.1f, 0.9f } };
		Tape.Ring(Start, Prime, Cast, Gain, 0.f, 0.004f);
		Tape.Drum(Start, Prime * 0.62f, Gain * 0.7f, 0.18f, 1.2f, 0.f, 11); // the same wooden beam
	}

	/** Five notes to the octave, so any two of them get along. */
	struct FScale
	{
		int32 Root;
		int32 Steps[5];

		float Freq(int32 Degree) const
		{
			const int32 Octave = FMath::FloorToInt32(Degree / 5.f);
			return Midi(Root + Octave * 12 + Steps[Degree - Octave * 5]);
		}
	};

	struct FNote { float Beat, Length; int32 Degree; };

	/**
	 * Writes a tune of four-beat bars: one phrase, the same phrase with a new ending, a higher answer, and the phrase again.
	 * The notes come from a random walk with a fixed seed, pulled back to the middle and ending on a resting note.
	 */
	TArray<FNote> Compose(int32 Seed, int32 BarsPerPhrase, TConstArrayView<TArray<float>> Rhythms)
	{
		const auto Phrase = [&](int32 PhraseSeed, int32 Centre)
		{
			const FRandomStream Dice(PhraseSeed);
			TArray<FNote> Notes;
			int32 At = Centre;
			for (int32 Bar = 0; Bar < BarsPerPhrase; ++Bar)
			{
				const TArray<float>& Cell = Rhythms[Bar == BarsPerPhrase - 1 ? 0 : Dice.RandRange(0, Rhythms.Num() - 1)];
				float Beat = Bar * 4.f;
				for (const float Part : Cell)
				{
					if (Part > 0.f) // a negative length is a rest
					{
						const int32 Pull = At > Centre + 2 ? -1 : At < Centre - 2 ? 1 : 0;
						At += Pull != 0 ? Pull : Dice.RandRange(-1, 1) + (Dice.FRand() < 0.18f ? Dice.RandRange(-1, 1) * 2 : 0);
						Notes.Add({ Beat, Part, At });
					}
					Beat += FMath::Abs(Part);
				}
			}
			return Notes;
		};

		TArray<FNote> Tune;
		const float Long = BarsPerPhrase * 4.f;
		const auto Append = [&Tune](TArray<FNote> Notes, float From, int32 EndOn)
		{
			Notes.Last().Degree = EndOn;
			for (FNote& N : Notes)
			{
				N.Beat += From;
			}
			Tune.Append(Notes);
		};
		const TArray<FNote> A = Phrase(Seed, 5);
		Append(A, 0.f, 8);
		Append(A, Long, 5);
		Append(Phrase(Seed + 1, 8), Long * 2.f, 8);
		Append(A, Long * 3.f, 5);
		return Tune;
	}
}

const TCHAR* SoundName(ESound Sound)
{
	static const TCHAR* Names[] = { TEXT("Click"), TEXT("Select"), TEXT("Cancel"), TEXT("Page"), TEXT("Step"), TEXT("Strike"), TEXT("Critical"), TEXT("Miss"),
		TEXT("Bow"), TEXT("Heal"), TEXT("Charm"), TEXT("LevelUp"), TEXT("HeroPhase"), TEXT("EnemyPhase"), TEXT("Toll"), TEXT("NewBell"), TEXT("Water"), TEXT("Fog"),
		TEXT("Rise"), TEXT("Rewind"), TEXT("Flame"), TEXT("Douse"), TEXT("Alarm"), TEXT("Drop"), TEXT("Victory"), TEXT("Defeat"),
		TEXT("Cut"), TEXT("Thrust"), TEXT("ArrowHit"), TEXT("Punch"), TEXT("Ward"), TEXT("Hoof") };
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(ESound::Num));
	return Names[static_cast<int32>(Sound)];
}

const TCHAR* MusicName(EMusic Music)
{
	static const TCHAR* Names[] = { TEXT("None"), TEXT("TitleTheme"), TEXT("CampTheme"), TEXT("BattleTheme"),
		TEXT("RegistryTheme"), TEXT("IshiganeTheme"), TEXT("ShiomiTheme"), TEXT("KurehanaTheme"), TEXT("LastTheme") };
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(EMusic::Num));
	return Names[static_cast<int32>(Music)];
}

FClip MakeSound(ESound Sound)
{
	using namespace SynthParts;
	const auto Swell = [](float T) { return FMath::Sin(PI * T); };
	const auto Fall = [](float T) { return FMath::Min(1.f, T * 30.f) * FMath::Square(1.f - T); };

	switch (Sound)
	{
	case ESound::Click:
	{
		FTape X(0.12f, false);
		X.Ring(0.f, 900.f, Wood, 1.f);
		return X.Finish(0.16f);
	}
	case ESound::Select:
	{
		FTape X(0.3f, false);
		X.Ring(0.f, 520.f, Wood, 1.f);
		X.Pluck(0.01f, Midi(74), 0.8f, 0.28f, 0.5f, 0.f, 3);
		return X.Finish(0.2f);
	}
	case ESound::Cancel:
	{
		FTape X(0.2f, false);
		X.Ring(0.f, 520.f, Wood, 0.8f);
		X.Ring(0.07f, 390.f, Wood, 1.f);
		return X.Finish(0.18f);
	}
	case ESound::Page:
	{
		FTape X(0.22f, false);
		X.Rush(0.f, 0.2f, 1800.f, 4200.f, 0.9f, 1.f, 0.f, 5, Fall);
		return X.Finish(0.1f);
	}
	case ESound::Step:
	{
		FTape X(0.14f, false);
		X.Ring(0.f, 330.f, Wood, 1.f);
		X.Drum(0.f, 120.f, 0.5f, 0.08f, 0.6f, 0.f, 7);
		return X.Finish(0.2f);
	}
	case ESound::Strike:
	{
		FTape X(0.5f, false);
		X.Drum(0.f, 105.f, 1.f, 0.2f, 1.6f, 0.f, 13);
		X.Ring(0.f, 240.f, Wood, 0.7f);
		X.Ring(0.004f, 1130.f, Blade, 0.28f, 0.2f);
		return X.Finish(0.5f);
	}
	case ESound::Cut:
	{
		// The blade in the air, then on cloth and lath, and singing after.
		FTape X(0.6f, false);
		X.Rush(0.f, 0.09f, 5200.f, 1900.f, 0.5f, 0.9f, 0.1f, 201, Swell);
		X.Drum(0.03f, 150.f, 0.6f, 0.11f, 1.8f, 0.f, 203);
		X.Ring(0.03f, 1460.f, Blade, 0.55f, 0.15f);
		X.Ring(0.034f, 2210.f, Blade, 0.3f, -0.15f);
		return X.Finish(0.46f);
	}
	case ESound::Thrust:
	{
		// Shorter and deeper: a shaft driven home.
		FTape X(0.42f, false);
		X.Rush(0.f, 0.07f, 2600.f, 1200.f, 0.5f, 0.6f, 0.f, 211, Swell);
		X.Drum(0.025f, 128.f, 1.f, 0.14f, 1.1f, 0.f, 213);
		X.Ring(0.025f, 300.f, Wood, 0.8f);
		X.Ring(0.03f, 455.f, Wood, 0.4f, 0.1f);
		return X.Finish(0.48f);
	}
	case ESound::ArrowHit:
	{
		// A knock, and the shaft trembling.
		FTape X(0.5f, false);
		X.Drum(0.f, 170.f, 0.8f, 0.07f, 1.4f, 0.f, 217);
		X.Ring(0.f, 620.f, Wood, 0.9f);
		for (int32 I = 0; I < 7; ++I)
		{
			X.Ring(0.03f + I * 0.021f, 410.f, Wood, 0.34f * FMath::Pow(0.72f, I), I % 2 ? 0.2f : -0.2f);
		}
		return X.Finish(0.44f);
	}
	case ESound::Punch:
	{
		FTape X(0.34f, false);
		X.Drum(0.f, 92.f, 1.f, 0.16f, 2.2f, 0.f, 221);
		X.Rush(0.f, 0.06f, 900.f, 400.f, 0.9f, 0.5f, 0.f, 223, Fall);
		return X.Finish(0.5f);
	}
	case ESound::Ward:
	{
		// Paper fire and a small bell, with the air drawn in first.
		FTape X(1.1f, false);
		X.Rush(0.f, 0.5f, 420.f, 2400.f, 0.45f, 0.8f, -0.2f, 227, Fall);
		X.Ring(0.01f, Midi(81), Brass, 0.7f, 0.2f, 0.004f);
		X.Ring(0.05f, Midi(74), Brass, 0.5f, -0.2f, 0.006f);
		X.Drum(0.f, 110.f, 0.4f, 0.2f, 0.4f, 0.f, 229);
		X.Hall(0.45f, 0.75f);
		return X.Finish(0.42f);
	}
	case ESound::Hoof:
	{
		FTape X(0.2f, false);
		X.Drum(0.f, 96.f, 1.f, 0.09f, 0.9f, -0.1f, 233);
		X.Ring(0.f, 215.f, Wood, 0.5f);
		X.Drum(0.07f, 88.f, 0.7f, 0.08f, 0.8f, 0.15f, 239);
		return X.Finish(0.24f);
	}
	case ESound::Critical:
	{
		FTape X(0.95f, false);
		X.Drum(0.f, 78.f, 1.2f, 0.42f, 2.f, 0.f, 17);
		X.Ring(0.f, 210.f, Wood, 0.8f);
		X.Ring(0.f, 980.f, Blade, 0.45f, -0.2f);
		X.Ring(0.035f, 1320.f, Blade, 0.4f, 0.25f);
		X.Hall(0.5f, 0.72f);
		return X.Finish(0.6f);
	}
	case ESound::Miss:
	{
		FTape X(0.32f, false);
		X.Rush(0.f, 0.3f, 2600.f, 700.f, 0.5f, 1.f, 0.f, 19, Swell);
		return X.Finish(0.26f);
	}
	case ESound::Bow:
	{
		FTape X(0.45f, false);
		X.Pluck(0.f, 165.f, 1.f, 0.22f, 0.7f, 0.f, 23);
		X.Rush(0.02f, 0.2f, 3400.f, 1500.f, 0.4f, 0.5f, 0.f, 29, Swell);
		return X.Finish(0.38f);
	}
	case ESound::Heal:
	{
		FTape X(1.5f, false);
		X.Ring(0.f, Midi(79), Brass, 0.6f, -0.3f, 0.01f);
		X.Ring(0.12f, Midi(84), Brass, 0.6f, 0.f, 0.01f);
		X.Ring(0.24f, Midi(86), Brass, 0.7f, 0.3f, 0.01f);
		X.Hall(0.7f, 0.8f);
		return X.Finish(0.3f);
	}
	case ESound::Charm:
	{
		// Shaken, not struck: a few quick unequal blows on a very small bell.
		FTape X(1.7f, false);
		const float Blows[] = { 0.f, 0.09f, 0.17f, 0.3f, 0.41f };
		for (int32 I = 0; I < UE_ARRAY_COUNT(Blows); ++I)
		{
			X.Ring(Blows[I], I % 2 ? 1890.f : 1865.f, Brass, 1.f - I * 0.15f, I % 2 ? 0.25f : -0.25f);
		}
		X.Hall(0.5f, 0.78f);
		return X.Finish(0.36f);
	}
	case ESound::LevelUp:
	{
		FTape X(1.7f, false);
		const int32 Rising[] = { 62, 67, 69, 74 };
		for (int32 I = 0; I < 4; ++I)
		{
			X.Pluck(I * 0.1f, Midi(Rising[I]), 1.f, 1.1f, 0.6f, -0.3f + I * 0.2f, 31 + I);
		}
		X.Ring(0.42f, Midi(86), Brass, 0.35f, 0.f, 0.005f);
		X.Hall(0.6f, 0.8f);
		return X.Finish(0.36f);
	}
	case ESound::HeroPhase:
	{
		FTape X(1.1f, false);
		X.Drum(0.f, 98.f, 0.7f, 0.4f, 0.8f, -0.2f, 37);
		X.Drum(0.22f, 98.f, 1.f, 0.6f, 0.8f, 0.2f, 41);
		X.Hall(0.5f, 0.75f);
		return X.Finish(0.42f);
	}
	case ESound::EnemyPhase:
	{
		FTape X(1.5f, false);
		X.Drum(0.f, 62.f, 1.f, 0.8f, 0.7f, 0.f, 43);
		X.Drum(0.34f, 62.f, 0.6f, 0.5f, 0.5f, 0.f, 47);
		X.Drum(0.46f, 58.f, 1.f, 0.9f, 0.7f, 0.f, 53);
		X.Hall(0.6f, 0.8f);
		return X.Finish(0.46f);
	}
	case ESound::Toll:
	case ESound::NewBell:
	{
		FTape X(8.f, false);
		if (Sound == ESound::Toll)
		{
			GreatBell(X, 0.f, Midi(50), 1.f);
		}
		else
		{
			WholeBell(X, 0.f, Midi(50), 1.f);
		}
		for (int32 I = 0; I < X.Num(); ++I)
		{
			// It would hum for a quarter of a minute; the game moves on sooner.
			const float Hush = 1.f - FMath::SmoothStep(4.5f, 7.9f, I / PerSecond);
			X.L[I] *= Hush;
			X.R[I] *= Hush;
		}
		X.Hall(0.55f, 0.86f);
		return X.Finish(0.62f);
	}
	case ESound::Water:
	{
		FTape X(2.2f, false);
		X.Rush(0.f, 2.1f, 240.f, 900.f, 0.6f, 1.f, -0.35f, 59, Swell);
		X.Rush(0.1f, 2.f, 500.f, 1700.f, 0.8f, 0.5f, 0.35f, 61, Swell);
		// Bubbles: short round tones.
		const FRandomStream Dice(67);
		const FPartial Drop[] = { { 1.f, 0.16f, 0.09f }, { 1.13f, 0.1f, 0.06f } };
		for (int32 I = 0; I < 14; ++I)
		{
			const float When = Dice.FRandRange(0.2f, 1.7f);
			const float High = Dice.FRandRange(420.f, 1100.f);
			X.Ring(When, High, Drop, 1.f, Dice.FRandRange(-0.7f, 0.7f), 0.012f);
		}
		return X.Finish(0.36f);
	}
	case ESound::Fog:
	{
		FTape X(2.8f, false);
		X.Rush(0.f, 2.7f, 300.f, 520.f, 0.12f, 1.f, -0.4f, 71, Swell);
		X.Rush(0.2f, 2.5f, 640.f, 410.f, 0.12f, 0.8f, 0.4f, 73, Swell);
		X.Hall(0.8f, 0.85f);
		return X.Finish(0.32f);
	}
	case ESound::Rise:
	{
		FTape X(1.6f, false);
		X.Rush(0.f, 1.3f, 70.f, 260.f, 0.35f, 1.f, 0.f, 79, Swell);
		const FRandomStream Dice(83);
		for (int32 I = 0; I < 9; ++I)
		{
			const float When = 0.15f + I * 0.1f + Dice.FRandRange(0.f, 0.06f);
			const float High = Dice.FRandRange(260.f, 480.f);
			X.Ring(When, High, Wood, 0.16f, Dice.FRandRange(-0.6f, 0.6f)); // bones
		}
		X.Hall(0.5f, 0.8f);
		return X.Finish(0.42f);
	}
	case ESound::Rewind:
	{
		FTape X(1.9f, false);
		GreatBell(X, 0.f, Midi(57), 1.f);
		for (int32 I = 0; I < X.Num(); ++I)
		{
			const float Hush = FMath::Square(1.f - float(I) / X.Num());
			X.L[I] *= Hush;
			X.R[I] *= Hush;
		}
		Algo::Reverse(X.L);
		Algo::Reverse(X.R);
		return X.Finish(0.44f);
	}
	case ESound::Flame:
	{
		// The oil catches, roars up and crackles.
		FTape X(1.8f, false);
		X.Rush(0.f, 1.7f, 180.f, 620.f, 0.8f, 1.f, -0.2f, 109, Fall);
		X.Rush(0.05f, 1.4f, 700.f, 2200.f, 0.9f, 0.5f, 0.2f, 113, Swell);
		const FRandomStream Dice(127);
		for (int32 I = 0; I < 12; ++I)
		{
			const float When = 0.25f + I * 0.1f + Dice.FRandRange(0.f, 0.07f);
			const float High = Dice.FRandRange(900.f, 2100.f);
			X.Ring(When, High, Wood, 0.14f, Dice.FRandRange(-0.6f, 0.6f));
		}
		return X.Finish(0.4f);
	}
	case ESound::Douse:
	{
		FTape X(1.2f, false);
		X.Rush(0.f, 1.1f, 3600.f, 500.f, 0.7f, 1.f, 0.f, 131, Fall);
		X.Ring(0.05f, Midi(67), Brass, 0.12f, 0.f, 0.01f);
		return X.Finish(0.32f);
	}
	case ESound::Alarm:
	{
		// A watchman's wooden clapper, faster and faster.
		FTape X(1.5f, false);
		const float Blows[] = { 0.f, 0.24f, 0.44f, 0.6f, 0.73f, 0.84f, 0.94f, 1.03f };
		for (int32 I = 0; I < UE_ARRAY_COUNT(Blows); ++I)
		{
			X.Ring(Blows[I], I % 2 ? 860.f : 740.f, Wood, 0.6f + I * 0.05f, I % 2 ? 0.3f : -0.3f);
		}
		X.Hall(0.5f, 0.75f);
		return X.Finish(0.42f);
	}
	case ESound::Drop:
	{
		// A heavy book on a wooden floor, and its pages settling.
		FTape X(0.7f, false);
		X.Drum(0.f, 88.f, 1.f, 0.18f, 1.2f, 0.f, 137);
		X.Ring(0.f, 280.f, Wood, 0.5f);
		X.Rush(0.08f, 0.45f, 3200.f, 1500.f, 0.9f, 0.4f, 0.f, 139, Fall);
		return X.Finish(0.42f);
	}
	case ESound::Victory:
	{
		FTape X(4.2f, false);
		const FNote Notes[] = { { 0.f, 0.f, 62 }, { 0.2f, 0.f, 67 }, { 0.4f, 0.f, 69 }, { 0.8f, 0.f, 74 }, { 0.8f, 0.f, 62 }, { 0.82f, 0.f, 69 } };
		for (const FNote& N : Notes)
		{
			X.Pluck(N.Beat, Midi(N.Degree), 0.9f, 2.6f, 0.55f, (N.Degree - 67) * 0.05f, 89 + N.Degree);
		}
		X.Drum(0.8f, 73.f, 0.8f, 0.9f, 0.6f, 0.f, 97);
		X.Ring(0.8f, Midi(86), Brass, 0.2f, 0.f, 0.005f);
		X.Breath(0.85f, 2.2f, Midi(81), 0.12f, 0.2f, 101);
		X.Hall(0.7f, 0.84f);
		return X.Finish(0.46f);
	}
	case ESound::Defeat:
	default:
	{
		FTape X(4.2f, false);
		const FNote Notes[] = { { 0.f, 0.f, 69 }, { 0.45f, 0.f, 67 }, { 0.9f, 0.f, 63 }, { 1.5f, 0.f, 62 }, { 1.52f, 0.f, 50 } };
		for (const FNote& N : Notes)
		{
			X.Pluck(N.Beat, Midi(N.Degree), 0.9f, 2.4f, 0.35f, (N.Degree - 63) * 0.04f, 103 + N.Degree);
		}
		X.Drum(1.5f, 55.f, 0.8f, 1.1f, 0.4f, 0.f, 107);
		X.Hall(0.7f, 0.86f);
		return X.Finish(0.42f);
	}
	}
}

namespace SynthParts
{
	/** What makes one house's battle piece different from another's. */
	struct FWar
	{
		int32 Seed;
		float Tempo;
		FScale Scale;
		float Drum;             // how deep the big drum is, in hertz
		TArray<float> Big;      // beats of a bar on the big drum
		TArray<float> Small;    // on the small one
		TArray<float> Clack;    // on wood
		int32 Steps;            // notes of the low string in a bar
		TArray<int32> Under;    // where it starts, by bar
		TArray<int32> Turn;     // and how it moves within one
		float Flute;            // how much of the tune is blown, the rest being plucked
		bool bBell;
	};

	FClip War(const FWar& W)
	{
		const float Beat = 60.f / W.Tempo;
		FTape X(64 * Beat, true);
		X.Drone(W.Scale.Freq(-5), 0.045f, 0.f, 7);
		const FRandomStream Dice(W.Seed);
		for (int32 Bar = 0; Bar < 16; ++Bar)
		{
			const auto At = [&](float B) { return (Bar * 4 + B) * Beat; };
			// The third phrase lets go of the drums, so that the last can bring them back.
			const float Push = Bar / 4 == 2 ? 0.45f : 1.f;
			for (const float B : W.Big)
			{
				X.Drum(At(B), W.Drum * (B == 0.f ? 1.f : 1.1f), (B == 0.f ? 0.56f : 0.38f) * Push, 0.55f, 0.7f, 0.f, W.Seed + Bar * 16 + int32(B * 4));
			}
			for (const float B : W.Small)
			{
				X.Drum(At(B), W.Drum * 2.6f, 0.22f * Push, 0.2f, 1.2f, 0.4f, W.Seed + 300 + Bar * 16 + int32(B * 4));
			}
			for (const float B : W.Clack)
			{
				X.Ring(At(B), 760.f, Wood, 0.20f, -0.45f);
			}
			for (int32 I = 0; I < W.Steps; ++I)
			{
				const int32 Degree = W.Under[Bar % W.Under.Num()] - 5 + W.Turn[I % W.Turn.Num()];
				X.Pluck(At(I * 4.f / W.Steps), W.Scale.Freq(Degree), I == 0 ? 0.42f : 0.25f + Dice.FRandRange(0.f, 0.05f), 0.65f, 0.4f, -0.2f, W.Seed + 600 + Bar * 16 + I);
			}
			if (W.bBell && Bar % 8 == 0)
			{
				GreatBell(X, At(0.f), Midi(50), 0.16f);
			}
		}
		const TArray<float> Rhythms[] = { { 1.f, 1.f, -2.f }, { 0.5f, 0.5f, 1.f, 0.5f, 0.5f, 1.f }, { 1.5f, 0.5f, 1.f, -1.f }, { 1.f, 0.5f, 0.5f, 2.f } };
		const FRandomStream Who(W.Seed + 1);
		for (const FNote& N : Compose(W.Seed + 2, 4, Rhythms))
		{
			if (Who.FRand() < W.Flute)
			{
				X.Breath(N.Beat * Beat, N.Length * Beat, W.Scale.Freq(N.Degree), 0.24f, -0.2f, W.Seed + 1500 + int32(N.Beat * 4));
			}
			else
			{
				X.Pluck(N.Beat * Beat, W.Scale.Freq(N.Degree), 0.6f, 1.5f, 0.7f, 0.2f, W.Seed + 1300 + int32(N.Beat * 4));
			}
		}
		X.Hall(0.4f, 0.76f);
		return X.Finish(0.34f);
	}
}

const TCHAR* AirName(EAir Air)
{
	static const TCHAR* Names[] = { TEXT("None"), TEXT("DayAir"), TEXT("NightAir"), TEXT("RiverAir") };
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(EAir::Num));
	return Names[static_cast<int32>(Air)];
}

FClip MakeAir(EAir Air)
{
	using namespace SynthParts;
	const auto Swell = [](float T) { return FMath::Square(FMath::Sin(PI * T)); };
	constexpr float Long = 36.f;
	FTape X(Long, true);
	const FRandomStream Dice(700 + static_cast<int32>(Air));
	// Two layers of breeze, each half a length behind the other, so that one is always there.
	const float Low = Air == EAir::River ? 700.f : 260.f, High = Air == EAir::River ? 1150.f : 520.f;
	const float Wind = Air == EAir::River ? 0.9f : Air == EAir::Night ? 0.45f : 0.6f;
	for (int32 I = 0; I < 12; ++I)
	{
		const float Tone = Dice.FRandRange(Low, High);
		X.Rush(I * 3.f, 6.f, Tone, Dice.FRandRange(Low, High), Air == EAir::River ? 0.9f : 0.5f, Wind, Dice.FRandRange(-0.5f, 0.5f), 710 + I, Swell);
	}
	if (Air == EAir::River)
	{
		const FPartial Drop[] = { { 1.f, 0.16f, 0.08f }, { 1.13f, 0.1f, 0.05f } };
		for (int32 I = 0; I < 90; ++I)
		{
			X.Ring(Dice.FRandRange(0.f, Long), Dice.FRandRange(380.f, 1000.f), Drop, Dice.FRandRange(0.3f, 0.9f), Dice.FRandRange(-0.8f, 0.8f), 0.012f);
		}
	}
	if (Air == EAir::Night)
	{
		// Two crickets who do not agree on the time, and an owl who does not care.
		for (float At = 0.3f; At < Long - 0.3f; At += 0.72f)
		{
			for (int32 I = 0; I < 3; ++I)
			{
				X.Chirp(At + I * 0.045f, 0.034f, 4150.f, 4250.f, 0.20f * (0.6f + 0.4f * FMath::Sin(At * 0.5f)), -0.7f);
			}
		}
		for (float At = 0.5f; At < Long - 0.4f; At += 1.13f)
		{
			for (int32 I = 0; I < 4; ++I)
			{
				X.Chirp(At + I * 0.05f, 0.036f, 3620.f, 3680.f, 0.13f * (0.6f + 0.4f * FMath::Cos(At * 0.37f)), 0.75f);
			}
		}
		for (const float At : { 9.f, 27.f })
		{
			X.Breath(At, 0.5f, 348.f, 0.22f, 0.45f, 731);
			X.Breath(At + 0.85f, 0.28f, 348.f, 0.18f, 0.45f, 733);
			X.Breath(At + 1.2f, 0.9f, 330.f, 0.22f, 0.45f, 737);
		}
	}
	else
	{
		// Small birds, a phrase at a time, from different trees.
		for (int32 I = 0; I < (Air == EAir::Day ? 9 : 4); ++I)
		{
			const float At = (I + Dice.FRandRange(0.1f, 0.8f)) * Long / (Air == EAir::Day ? 9 : 4);
			const float Voice = Dice.FRandRange(2300.f, 3900.f), Pan = Dice.FRandRange(-0.8f, 0.8f), Loud = Dice.FRandRange(0.14f, 0.34f);
			const int32 Notes = Dice.RandRange(3, 7);
			for (int32 N = 0; N < Notes; ++N)
			{
				X.Chirp(At + N * 0.13f, Dice.FRandRange(0.05f, 0.11f), Voice * Dice.FRandRange(0.9f, 1.05f), Voice * Dice.FRandRange(0.95f, 1.3f), Loud, Pan);
			}
		}
	}
	X.Hall(0.25f, 0.7f);
	return X.Finish(Air == EAir::Day ? 0.11f : 0.10f);
}

FClip MakeMusic(EMusic Music)
{
	using namespace SynthParts;
	const FScale Dusk = { 50, { 0, 1, 5, 7, 8 } };   // D, dark
	const FScale Hearth = { 55, { 0, 2, 4, 7, 9 } }; // G, warm

	switch (Music)
	{
	case EMusic::Title:
	{
		// Slow and mostly empty: a far bell, a drone, a few plucked notes, a breath of flute.
		const float Beat = 60.f / 66.f;
		FTape X(48 * Beat, true);
		X.Drone(Dusk.Freq(-5), 0.07f, 0.f, 3);
		X.Drone(Dusk.Freq(-2), 0.045f, -0.3f, 5);
		const TArray<float> Rhythms[] = { { 3.f, -1.f }, { 1.5f, 0.5f, 2.f }, { 2.f, 1.f, 1.f } };
		for (const FNote& N : Compose(271, 3, Rhythms))
		{
			X.Pluck(N.Beat * Beat, Dusk.Freq(N.Degree), 0.42f, 3.2f, 0.4f, (N.Degree % 3 - 1) * 0.3f, 200 + int32(N.Beat * 4));
			if (N.Beat >= 24.f && N.Beat < 36.f && N.Length >= 1.5f)
			{
				X.Breath(N.Beat * Beat, N.Length * Beat * 1.05f, Dusk.Freq(N.Degree), 0.13f, 0.25f, 300 + int32(N.Beat * 4));
			}
		}
		GreatBell(X, 0.f, Midi(50), 0.16f);
		GreatBell(X, 24 * Beat, Midi(50), 0.11f);
		X.Hall(0.9f, 0.86f);
		return X.Finish(0.32f);
	}
	case EMusic::Camp:
	{
		// A turning figure on low strings, and the tune above it.
		const float Beat = 60.f / 76.f;
		FTape X(64 * Beat, true);
		X.Drone(Hearth.Freq(-5), 0.09f, 0.f, 4);
		const int32 Under[] = { 0, 3, -1, -2 }; // one low note a bar
		for (int32 Bar = 0; Bar < 16; ++Bar)
		{
			const int32 Low = Under[Bar % 4] - 5;
			const int32 Turn[] = { Low, Low + 3, Low + 5, Low + 3, Low + 6, Low + 5, Low + 3, Low + 5 };
			for (int32 I = 0; I < 8; ++I)
			{
				X.Pluck((Bar * 4 + I * 0.5f) * Beat, Hearth.Freq(Turn[I]), I == 0 ? 0.3f : 0.16f, 1.8f, 0.3f, I % 2 ? 0.35f : -0.35f, 400 + Bar * 8 + I);
			}
		}
		const TArray<float> Rhythms[] = { { 2.f, -2.f }, { 1.f, 1.f, 2.f }, { 1.5f, 0.5f, 1.f, 1.f }, { 3.f, 1.f } };
		for (const FNote& N : Compose(577, 4, Rhythms))
		{
			if (N.Beat >= 32.f && N.Beat < 48.f)
			{
				X.Breath(N.Beat * Beat, N.Length * Beat * 1.05f, Hearth.Freq(N.Degree), 0.15f, 0.15f, 600 + int32(N.Beat * 4));
			}
			else
			{
				X.Pluck(N.Beat * Beat, Hearth.Freq(N.Degree), 0.38f, 2.4f, 0.55f, 0.1f, 700 + int32(N.Beat * 4));
			}
		}
		X.Hall(0.7f, 0.82f);
		return X.Finish(0.3f);
	}
	case EMusic::Registry: // exact and cold: wood on every beat, and a string that turns like a wheel
		return War({ 2003, 96.f, { 52, { 0, 1, 5, 7, 8 } }, 58.f, { 0.f, 2.f }, {}, { 0.f, 1.f, 2.f, 3.f }, 8, { 0, 0, 1, 1 }, { 0, 5, 3, 5, 0, 5, 3, 5 }, 0.15f, false });
	case EMusic::Ishigane: // slow and very heavy
		return War({ 2111, 84.f, { 48, { 0, 3, 5, 7, 10 } }, 52.f, { 0.f, 1.f, 1.5f, 3.f }, { 2.f, 2.5f }, {}, 4, { 0, 0, -2, -1 }, { 0, 0, 3, 2 }, 0.1f, false });
	case EMusic::Shiomi: // three notes to the beat, like a boat
		return War({ 2203, 92.f, { 55, { 0, 2, 5, 7, 9 } }, 66.f, { 0.f, 2.f }, { 1.33f, 3.33f }, {}, 12, { 0, 2, 1, -1 }, { 0, 2, 4, 5, 4, 2 }, 0.45f, false });
	case EMusic::Kurehana: // quick, light and not quite friendly
		return War({ 2309, 116.f, { 54, { 0, 1, 5, 6, 10 } }, 74.f, { 0.f, 2.5f }, { 1.f, 1.5f, 3.f }, { 3.5f }, 8, { 0, 1, 0, 2 }, { 0, 3, 5, 6, 5, 3, 6, 5 }, 0.25f, false });
	case EMusic::Last: // all of it, and the bell
		return War({ 2411, 108.f, { 50, { 0, 1, 5, 7, 8 } }, 56.f, { 0.f, 1.5f, 2.f, 3.5f }, { 1.f, 3.f }, { 0.f, 2.f }, 8, { 0, 1, 3, -2 }, { 0, 5, 3, 5, 6, 5, 3, 1 }, 0.35f, true });
	case EMusic::Battle:
	default:
	{
		const float Beat = 60.f / 104.f;
		FTape X(64 * Beat, true);
		X.Drone(Dusk.Freq(-5), 0.04f, 0.f, 8);
		const FRandomStream Dice(809);
		for (int32 Bar = 0; Bar < 16; ++Bar)
		{
			const auto At = [&](float B) { return (Bar * 4 + B) * Beat; };
			// Big drum with a push before the third beat, small drum answering, a roll into each new phrase.
			X.Drum(At(0.f), 64.f, 0.55f, 0.6f, 0.7f, 0.f, 900 + Bar);
			X.Drum(At(1.5f), 64.f, 0.34f, 0.4f, 0.7f, 0.f, 920 + Bar);
			X.Drum(At(2.f), 72.f, 0.42f, 0.4f, 0.7f, 0.f, 940 + Bar);
			for (const float B : { 1.f, 3.f, 3.5f })
			{
				X.Drum(At(B), 172.f, B == 3.5f ? 0.16f : 0.26f, 0.2f, 1.2f, 0.4f, 960 + Bar * 4 + int32(B * 2));
			}
			for (int32 I = 0; Bar % 4 == 3 && I < 8; ++I)
			{
				X.Drum(At(2.f + I * 0.25f), 130.f, 0.1f + I * 0.035f, 0.22f, 0.9f, -0.4f, 1040 + I);
			}
			// Low string, driving in half beats.
			const int32 Low = (Bar % 8 < 4 ? 0 : Bar % 8 < 6 ? 1 : -2) - 5;
			for (int32 I = 0; I < 8; ++I)
			{
				const int32 Lift = I == 3 || I == 6 ? 5 : I == 7 ? 3 : 0;
				X.Pluck(At(I * 0.5f), Dusk.Freq(Low + Lift), I == 0 ? 0.42f : 0.26f + Dice.FRandRange(0.f, 0.05f), 0.6f, 0.4f, -0.2f, 1100 + Bar * 8 + I);
			}
		}
		const TArray<float> Rhythms[] = { { 1.f, 1.f, -2.f }, { 0.5f, 0.5f, 1.f, 0.5f, 0.5f, 1.f }, { 1.5f, 0.5f, 1.f, -1.f }, { 1.f, 0.5f, 0.5f, 2.f } };
		for (const FNote& N : Compose(1013, 4, Rhythms))
		{
			X.Pluck(N.Beat * Beat, Dusk.Freq(N.Degree), 0.62f, 1.5f, 0.7f, 0.2f, 1300 + int32(N.Beat * 4));
			if (N.Beat >= 32.f && N.Beat < 48.f)
			{
				X.Breath(N.Beat * Beat, N.Length * Beat, Dusk.Freq(N.Degree), 0.16f, -0.25f, 1500 + int32(N.Beat * 4));
			}
		}
		X.Hall(0.4f, 0.76f);
		return X.Finish(0.34f);
	}
	}
}

void ReadClip(const FClip& Clip, int32& At, int16* Out, int32 Count)
{
	const int32 Total = Clip.Samples.Num();
	while (Count > 0)
	{
		if (At >= Total && Clip.bLoop)
		{
			At = 0;
		}
		const int32 Some = FMath::Min(Count, Total - At);
		if (Some <= 0)
		{
			FMemory::Memzero(Out, Count * sizeof(int16));
			return;
		}
		FMemory::Memcpy(Out, Clip.Samples.GetData() + At, Some * sizeof(int16));
		At += Some;
		Out += Some;
		Count -= Some;
	}
}

TArray<uint8> ToWav(const FClip& Clip)
{
	const uint32 Bytes = Clip.Samples.Num() * sizeof(int16);
	TArray<uint8> File;
	const auto Word = [&File](uint32 Value, int32 Size) { for (int32 I = 0; I < Size; ++I) { File.Add(uint8(Value >> (8 * I))); } };
	const auto Tag = [&File](const char* Text) { File.Append(reinterpret_cast<const uint8*>(Text), 4); };
	Tag("RIFF"); Word(36 + Bytes, 4); Tag("WAVE");
	Tag("fmt "); Word(16, 4); Word(1, 2); Word(FClip::Channels, 2); Word(FClip::Rate, 4); Word(FClip::Rate * FClip::Channels * 2, 4); Word(FClip::Channels * 2, 2); Word(16, 2);
	Tag("data"); Word(Bytes, 4);
	File.Append(reinterpret_cast<const uint8*>(Clip.Samples.GetData()), Bytes);
	return File;
}
}
