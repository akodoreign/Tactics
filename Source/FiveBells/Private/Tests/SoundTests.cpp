#include "BattleFeel.h"
#include "Engine/GameInstance.h"
#include "GameSound.h"
#include "Misc/AutomationTest.h"
#include "Synth.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace FiveBells;

#define FB_FEEL_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, "FiveBells." Name, EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

namespace
{
	/** Levels as a share of full scale, 0 to 1. */
	struct FLevels
	{
		float Peak = 0.f;
		float Mean = 0.f;    // offset from zero
		float Power = 0.f;   // root mean square
		float Jump = 0.f;    // largest step between two samples of one side
		int32 Flat = 0;      // samples at the 16-bit limit
	};

	FLevels Measure(const FClip& Clip, int32 From = 0, int32 To = MAX_int32)
	{
		FLevels Out;
		To = FMath::Min(To, Clip.Samples.Num());
		double Sum = 0.0, Squares = 0.0;
		for (int32 I = From; I < To; ++I)
		{
			const float V = Clip.Samples[I] / 32768.f;
			Out.Peak = FMath::Max(Out.Peak, FMath::Abs(V));
			Sum += V;
			Squares += V * V;
			Out.Flat += FMath::Abs(int32(Clip.Samples[I])) >= 32767;
			if (I >= From + 2)
			{
				Out.Jump = FMath::Max(Out.Jump, FMath::Abs(V - Clip.Samples[I - 2] / 32768.f));
			}
		}
		Out.Mean = float(Sum / FMath::Max(1, To - From));
		Out.Power = float(FMath::Sqrt(Squares / FMath::Max(1, To - From)));
		return Out;
	}

	/** How much of one pitch there is between two times (Goertzel's method). */
	double Tone(const FClip& Clip, double Freq, float From, float To)
	{
		const int32 First = int32(From * FClip::Rate), Count = int32((To - From) * FClip::Rate);
		const double K = 2.0 * FMath::Cos(2.0 * PI * Freq / FClip::Rate);
		double A = 0.0, B = 0.0;
		for (int32 I = 0; I < Count; ++I)
		{
			const double Window = 0.5 - 0.5 * FMath::Cos(2.0 * PI * I / Count);
			const double C = Clip.Samples[(First + I) * 2] / 32768.0 * Window + K * A - B;
			B = A;
			A = C;
		}
		return FMath::Sqrt(FMath::Max(0.0, A * A + B * B - K * A * B)) * 4.0 / Count;
	}
}

FB_FEEL_TEST(FSoundEffectsTest, "Sound.Effects")
bool FSoundEffectsTest::RunTest(const FString&)
{
	for (int32 I = 0; I < static_cast<int32>(ESound::Num); ++I)
	{
		const ESound Sound = static_cast<ESound>(I);
		const FString Name = SoundName(Sound);
		const FClip Clip = MakeSound(Sound);
		const FLevels All = Measure(Clip);
		AddInfo(FString::Printf(TEXT("Sound %s: %.2f s, peak %.3f, rms %.4f, offset %.5f"), *Name, Clip.Seconds(), All.Peak, All.Power, All.Mean));
		// A value that is not a number would come out of the scaling as a wild sample or a silent clip; both fail here.
		TestTrue(Name + TEXT(" has a sensible length"), Clip.Seconds() >= 0.1f && Clip.Seconds() <= 8.f && Clip.Samples.Num() % 2 == 0);
		TestTrue(Name + TEXT(" is loud enough"), All.Peak >= 0.09f && All.Power >= 0.004f);
		TestTrue(Name + TEXT(" does not clip"), All.Peak <= 0.65f && All.Flat == 0);
		TestTrue(Name + TEXT(" is centred"), FMath::Abs(All.Mean) < 0.002f);
		const int32 End = Clip.Samples.Num();
		TestTrue(Name + TEXT(" starts and ends at rest"), Measure(Clip, 0, 2).Peak < 0.002f && Measure(Clip, End - 4, End).Peak < 0.002f);
		TestTrue(Name + TEXT(" does not loop"), !Clip.bLoop);
		TestTrue(Name + TEXT(" is the same every time"), MakeSound(Sound).Samples == Clip.Samples);
	}
	return true;
}

FB_FEEL_TEST(FSoundMusicTest, "Sound.Music")
bool FSoundMusicTest::RunTest(const FString&)
{
	const float Toll = Measure(MakeSound(ESound::Toll)).Peak;
	for (int32 I = 1; I < static_cast<int32>(EMusic::Num); ++I)
	{
		const EMusic Music = static_cast<EMusic>(I);
		const FString Name = MusicName(Music);
		const FClip Clip = MakeMusic(Music);
		const FLevels All = Measure(Clip);
		const int32 End = Clip.Samples.Num();
		const float Seam = FMath::Max(FMath::Abs(Clip.Samples[0] - Clip.Samples[End - 2]), FMath::Abs(Clip.Samples[1] - Clip.Samples[End - 1])) / 32768.f;
		float Quietest = 1.f;
		for (int32 At = 0; At + FClip::Rate * 2 <= End; At += FClip::Rate * 2)
		{
			Quietest = FMath::Min(Quietest, Measure(Clip, At, At + FClip::Rate * 2).Power);
		}
		AddInfo(FString::Printf(TEXT("Music %s: %.2f s, peak %.3f, rms %.4f, quietest second %.4f, offset %.5f, seam %.4f, largest step inside %.4f"),
			*Name, Clip.Seconds(), All.Peak, All.Power, Quietest, All.Mean, Seam, All.Jump));
		TestTrue(Name + TEXT(" is long enough not to grate"), Clip.bLoop && Clip.Seconds() >= 30.f && Clip.Seconds() <= 90.f);
		TestTrue(Name + TEXT(" does not clip"), All.Peak <= 0.4f && All.Flat == 0);
		TestTrue(Name + TEXT(" leaves room for the loudest effect"), All.Peak + Toll <= 1.f);
		TestTrue(Name + TEXT(" is never silent"), All.Power >= 0.02f && Quietest >= 0.004f);
		TestTrue(Name + TEXT(" is centred"), FMath::Abs(All.Mean) < 0.002f);
		TestTrue(Name + TEXT(" has no click where it loops"), Seam <= All.Jump);
	}
	return true;
}

FB_FEEL_TEST(FSoundAirTest, "Sound.Air")
bool FSoundAirTest::RunTest(const FString&)
{
	const float Music = Measure(MakeMusic(EMusic::Battle)).Power;
	for (int32 I = 1; I < static_cast<int32>(EAir::Num); ++I)
	{
		const EAir Air = static_cast<EAir>(I);
		const FString Name = AirName(Air);
		const FClip Clip = MakeAir(Air);
		const FLevels All = Measure(Clip);
		const int32 End = Clip.Samples.Num();
		const float Seam = FMath::Max(FMath::Abs(Clip.Samples[0] - Clip.Samples[End - 2]), FMath::Abs(Clip.Samples[1] - Clip.Samples[End - 1])) / 32768.f;
		AddInfo(FString::Printf(TEXT("Air %s: %.2f s, peak %.3f, rms %.4f, seam %.4f, largest step inside %.4f"), *Name, Clip.Seconds(), All.Peak, All.Power, Seam, All.Jump));
		TestTrue(Name + TEXT(" goes on for a while"), Clip.bLoop && Clip.Seconds() >= 30.f);
		TestTrue(Name + TEXT(" is there, and stays behind the music"), All.Power >= 0.003f && All.Power < Music * 0.8f && All.Peak <= 0.12f);
		TestTrue(Name + TEXT(" has no click where it loops"), Seam <= All.Jump);
		TestTrue(Name + TEXT(" is the same every time"), MakeAir(Air).Samples == Clip.Samples);
	}
	const FClip Night = MakeAir(EAir::Night), Day = MakeAir(EAir::Day);
	TestTrue(TEXT("Crickets are of the night"), Tone(Night, 4200, 0.f, 8.f) > 4 * Tone(Day, 4200, 0.f, 8.f));
	return true;
}

FB_FEEL_TEST(FSoundLandingTest, "Sound.EveryWeaponItsOwn")
bool FSoundLandingTest::RunTest(const FString&)
{
	FUnit Who;
	Who.Weapon.Might = 5;
	Who.Weapon.Crit = 5;
	TSet<ESound> All;
	for (int32 Blow = 1; Blow <= 5; ++Blow)
	{
		All.Add(LandingOf(Who, Blow));
	}
	TestEqual(TEXT("Five ways to strike, five sounds"), All.Num(), 5);
	TestTrue(TEXT("Two hands on a sword cut like one"), LandingOf(Who, 6) == LandingOf(Who, 1));
	Who.Weapon.Might = 8;
	Who.Weapon.Crit = 0;
	TestTrue(TEXT("A maul thumps"), LandingOf(Who, 1) == ESound::Strike);
	return true;
}

FB_FEEL_TEST(FSoundBellTest, "Sound.TheTollIsABell")
bool FSoundBellTest::RunTest(const FString&)
{
	const FClip Clip = MakeSound(ESound::Toll);
	const double Prime = 146.83;
	const auto Rings = [&](const TCHAR* What, double Ratio, float From, float To)
	{
		const double On = Tone(Clip, Prime * Ratio, From, To);
		const double Beside = FMath::Max(Tone(Clip, Prime * Ratio * 0.93, From, To), Tone(Clip, Prime * Ratio * 1.075, From, To));
		AddInfo(FString::Printf(TEXT("Bell %s: %.5f on pitch, %.5f beside it"), What, On, Beside));
		TestTrue(FString(What) + TEXT(" rings"), On > Beside * 4.0);
	};
	Rings(TEXT("hum"), 0.5, 0.5f, 2.f);
	Rings(TEXT("prime"), 1.0, 0.5f, 2.f);
	Rings(TEXT("minor third"), 1.19, 0.5f, 2.f);
	Rings(TEXT("octave"), 2.0, 0.5f, 2.f);
	const int32 Second = FClip::Rate * 2;
	const float Start = Measure(Clip, 0, Second).Power, Late = Measure(Clip, Second * 3, Second * 4).Power, Last = Measure(Clip, Second * 6, Second * 7).Power;
	AddInfo(FString::Printf(TEXT("Bell rms: first second %.4f, fourth %.4f, seventh %.4f"), Start, Late, Last));
	TestTrue(TEXT("the bell still sounds after three seconds and dies away"), Late > 0.01f && Late < Start * 0.7f && Last < Late * 0.7f);
	return true;
}

FB_FEEL_TEST(FSoundNewBellTest, "Sound.TheNewBellIsWhole")
bool FSoundNewBellTest::RunTest(const FString&)
{
	const FClip Cracked = MakeSound(ESound::Toll);
	const FClip Whole = MakeSound(ESound::NewBell);
	const double Prime = 146.83;
	for (const double Ratio : { 0.5, 1.0, 1.19, 2.0 })
	{
		const double On = Tone(Whole, Prime * Ratio, 0.5f, 2.f);
		const double Beside = FMath::Max(Tone(Whole, Prime * Ratio * 0.93, 0.5f, 2.f), Tone(Whole, Prime * Ratio * 1.075, 0.5f, 2.f));
		TestTrue(FString::Printf(TEXT("It has the old bell's voice at %.2f"), Ratio), On > Beside * 4.0 && Tone(Cracked, Prime * Ratio, 0.5f, 2.f) > 0.0);
	}
	// A voice with a close twin swells again after it has faded. One alone only fades.
	const auto Swell = [Prime](const FClip& Clip, double Ratio)
	{
		double Least = 1.0, Most = 0.0;
		for (float At = 0.4f; At < 4.f; At += 0.1f)
		{
			const double Now = Tone(Clip, Prime * Ratio, At, At + 0.3f);
			Least = FMath::Min(Least, Now);
			Most = FMath::Max(Most, Now / Least);
		}
		return Most;
	};
	for (const double Ratio : { 1.0, 2.0 })
	{
		const double Old = Swell(Cracked, Ratio), New = Swell(Whole, Ratio);
		AddInfo(FString::Printf(TEXT("Swell at %.0f: cracked %.3f, whole %.3f"), Ratio, Old, New));
		TestTrue(TEXT("The cracked bell wavers"), Old > 1.3);
		TestTrue(TEXT("The new one does not"), New < 1.05);
	}
	const int32 Second = FClip::Rate * 2;
	const float Start = Measure(Whole, 0, Second).Power, Late = Measure(Whole, Second * 3, Second * 4).Power, Last = Measure(Whole, Second * 6, Second * 7).Power;
	TestTrue(TEXT("It sings on and dies away"), Late > 0.01f && Late < Start && Last < Late * 0.7f);
	return true;
}

FB_FEEL_TEST(FSoundReadTest, "Sound.Playback")
bool FSoundReadTest::RunTest(const FString&)
{
	FClip Clip;
	Clip.Samples = { 1, 2, 3, 4, 5, 6 };
	int32 At = 0;
	int16 Out[16];
	ReadClip(Clip, At, Out, 4);
	TestTrue(TEXT("plays from the start"), Out[0] == 1 && Out[3] == 4 && At == 4);
	ReadClip(Clip, At, Out, 4);
	TestTrue(TEXT("ends in silence"), Out[0] == 5 && Out[1] == 6 && Out[2] == 0 && Out[3] == 0);
	ReadClip(Clip, At, Out, 4);
	TestTrue(TEXT("stays silent"), Out[0] == 0 && Out[3] == 0);
	Clip.bLoop = true;
	At = 4;
	ReadClip(Clip, At, Out, 16);
	TestTrue(TEXT("loops as often as needed"), Out[0] == 5 && Out[2] == 1 && Out[8] == 1 && Out[15] == 2);
	FClip Empty;
	Empty.bLoop = true;
	At = 0;
	ReadClip(Empty, At, Out, 4);
	TestTrue(TEXT("an empty loop is silent, not endless"), Out[0] == 0 && Out[3] == 0);

	const TArray<uint8> Wav = ToWav(Clip);
	TestTrue(TEXT("wav header"), Wav.Num() == 44 + 12 && FMemory::Memcmp(Wav.GetData(), "RIFF", 4) == 0 && Wav[4] == 48 && Wav[40] == 12);
	return true;
}

FB_FEEL_TEST(FSoundQuietTest, "Sound.WithoutADevice")
bool FSoundQuietTest::RunTest(const FString&)
{
	UGameSound::Play(nullptr, ESound::Toll); // no world at all
	UGameSound* Sound = NewObject<UGameSound>(NewObject<UGameInstance>(GetTransientPackage()));
	Sound->Follow(EMusic::Battle); // a game without a world or a device
	Sound->Follow(EMusic::None);
	TestTrue(TEXT("full volume to begin with"), Sound->MusicLevel() == 1.f && Sound->EffectsLevel() == 1.f);
	Sound->SetMasterVolume(0.5f);
	Sound->SetMusicVolume(0.5f);
	Sound->SetEffectsVolume(7.f);
	TestTrue(TEXT("master scales both, and nothing goes past full"), Sound->MusicLevel() == 0.25f && Sound->EffectsLevel() == 0.5f);
	Sound->SetMasterVolume(-1.f);
	TestTrue(TEXT("master silences both"), Sound->MusicLevel() == 0.f && Sound->EffectsLevel() == 0.f);
	return true;
}

FB_FEEL_TEST(FFeelTest, "Feel.Motion")
bool FFeelTest::RunTest(const FString&)
{
	FBattleEvent Blow;
	Blow.Type = EEvent::Miss;
	TestEqual(TEXT("a miss does not stop the clock"), HitPause(Blow, false), 0.f);
	Blow.Type = EEvent::Strike;
	const float Plain = HitPause(Blow, false);
	Blow.bCrit = true;
	TestTrue(TEXT("a heavier blow holds longer, but never long"), Plain > 0.f && HitPause(Blow, false) > Plain && HitPause(Blow, true) > HitPause(Blow, false) && HitPause(Blow, true) <= 0.25f);

	const FRetreatPose Start = RetreatPose(0.f), End = RetreatPose(1.f);
	TestTrue(TEXT("a retreat starts standing"), FMath::IsNearlyZero(Start.Tilt, 0.01f) && Start.Away == 0.f && Start.Scale == 1.f && !Start.bTurned);
	TestTrue(TEXT("a retreat ends far off, upright and small"), FMath::IsNearlyZero(End.Tilt, 0.01f) && End.Away > 300.f && End.Scale < 0.1f && End.bTurned);
	FRetreatPose Last = Start;
	for (int32 I = 1; I <= 200; ++I)
	{
		const FRetreatPose Now = RetreatPose(I / 200.f);
		TestTrue(TEXT("a retreat never jumps"), FMath::Abs(Now.Away - Last.Away) < 6.f && FMath::Abs(Now.Up - Last.Up) < 6.f && FMath::Abs(Now.Tilt - Last.Tilt) < 8.f && Now.Scale > 0.f);
		Last = Now;
	}

	TestTrue(TEXT("the bell comes and goes"), TollPresence(0.f) == 0.f && TollPresence(0.5f) == 1.f && TollPresence(1.f) == 0.f);
	TestTrue(TEXT("the bell ends still"), FMath::IsNearlyZero(TollSwing(1.f), 0.01f) && FMath::Abs(TollSwing(0.1f)) > 10.f);
	TestTrue(TEXT("the ring reaches near figures first"), TollHop(0.15f, 0.f) > 0.f && TollHop(0.15f, 8.f) == 0.f && TollHop(0.5f, 8.f) > 0.f && TollHop(1.f, 0.f) == 0.f);
	return true;
}

FB_FEEL_TEST(FGoalFeelTest, "Feel.Goals")
bool FGoalFeelTest::RunTest(const FString&)
{
	TSet<ESound> Heard;
	for (const EEvent Type : { EEvent::Beacon, EEvent::ItemTaken, EEvent::ItemDropped })
	{
		FBattleEvent Event;
		Event.Type = Type;
		ESound Sound = ESound::Num;
		TestTrue(TEXT("a goal event has a sound"), SoundOf(Event, Sound));
		Heard.Add(Sound);
	}
	TestEqual(TEXT("and each its own"), Heard.Num(), 3);
	for (const EEvent Type : { EEvent::Gate, EEvent::Stage, EEvent::Metals })
	{
		FBattleEvent Event;
		Event.Type = Type;
		ESound Sound = ESound::Num;
		TestTrue(TEXT("a gate, a stage and the pouring are heard"), SoundOf(Event, Sound));
	}

	const TArray<FGoalPlace> Places = GoalPlaces({ { FIntPoint(1, 1), TEXT("book"), false }, { FIntPoint(2, 1), TEXT("EXIT"), false }, { FIntPoint(20, 1), TEXT("EXIT"), false },
		{ FIntPoint(20, 2), TEXT("EXIT"), false }, { FIntPoint(9, 9), TEXT("LIT"), true } });
	TestEqual(TEXT("one place for each name and spot, none for what is done"), Places.Num(), 3);
	TestTrue(TEXT("the first mark comes first"), Places.Num() == 3 && Places[0].Name == TEXT("book") && Places[1].Tiles.Num() == 1 && Places[2].Tiles.Num() == 2);
	return true;
}

FB_FEEL_TEST(FTollPointerTest, "Feel.TollPointer")
bool FTollPointerTest::RunTest(const FString&)
{
	const TArray<TArray<FIntPoint>> Places = TollPlaces({ FIntPoint(7, 9), FIntPoint(20, 1), FIntPoint(9, 9), FIntPoint(8, 9) });
	TestTrue(TEXT("near tiles are one place"), Places.Num() == 2 && Places[0].Num() == 3 && Places[1].Num() == 1);
	TestEqual(TEXT("no tiles, no places"), TollPlaces({}).Num(), 0);

	const FVector2D Screen(1600, 900);
	const FMargin Margin(60.f, 150.f, 60.f, 130.f);
	TestTrue(TEXT("a point inside is left alone"), EdgeTowards(FVector2D(500, 400), Screen, Margin).Equals(FVector2D(500, 400), 0.01));
	TestTrue(TEXT("far right lands on the right edge"), FMath::IsNearlyEqual(EdgeTowards(FVector2D(9000, 460), Screen, Margin).X, 1540.0, 0.01));
	for (const FVector2D Far : { FVector2D(-5000, -300), FVector2D(800, 1e6), FVector2D(1e6, 1e6), FVector2D(800, -4000) })
	{
		const FVector2D At = EdgeTowards(Far, Screen, Margin);
		TestTrue(TEXT("a pointer is always on screen"), At.X >= 59.9 && At.X <= 1540.1 && At.Y >= 149.9 && At.Y <= 770.1);
	}
	return true;
}

#endif
