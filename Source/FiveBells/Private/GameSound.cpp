#include "GameSound.h"

#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

using namespace FiveBells;

DEFINE_LOG_CATEGORY_STATIC(LogFiveBellsSound, Log, All);

void UClipWave::Use(const TSharedPtr<const FClip>& InClip)
{
	Clip = InClip;
	SetSampleRate(FClip::Rate);
	NumChannels = FClip::Channels;
	bLooping = Clip->bLoop;
	// The engine stops a sound once it has lasted this long.
	Duration = Clip->bLoop ? INDEFINITELY_LOOPING_DURATION : Clip->Seconds() + 0.1f;
	SoundGroup = Clip->bLoop ? SOUNDGROUP_Music : SOUNDGROUP_Effects;
	// Music turned down to nothing keeps its place, so turning it up again brings it back.
	VirtualizationMode = Clip->bLoop ? EVirtualizationMode::PlayWhenSilent : EVirtualizationMode::Disabled;
	// When there are more sounds than voices, the engine drops the least important, and that is never the music.
	Priority = Clip->bLoop ? 100.f : Clip->Seconds() > 3.f ? 10.f : 1.f;
}

int32 UClipWave::GeneratePCMData(uint8* PCMData, const int32 SamplesNeeded)
{
	ReadClip(*Clip, At, reinterpret_cast<int16*>(PCMData), SamplesNeeded);
	return SamplesNeeded * sizeof(int16);
}

UGameSound* UGameSound::Get(const UObject* World)
{
	const UWorld* In = World ? World->GetWorld() : nullptr;
	UGameInstance* Game = In ? In->GetGameInstance() : nullptr;
	return Game ? Game->GetSubsystem<UGameSound>() : nullptr;
}

void UGameSound::Play(const UObject* World, ESound Sound, float Volume, float Pitch)
{
	if (UGameSound* Here = Get(World))
	{
		Here->PlayNow(Sound, Volume, Pitch);
	}
}

bool UGameSound::Ready()
{
	const UWorld* World = GetGameInstance()->GetWorld();
	if (!World || !GEngine || !GEngine->UseSound() || !World->GetAudioDeviceRaw())
	{
		return false;
	}
	if (Sounds.IsEmpty())
	{
		for (int32 I = 0; I < static_cast<int32>(ESound::Num); ++I)
		{
			Sounds.Add(UE::Tasks::Launch(UE_SOURCE_LOCATION, [I]() { return TSharedPtr<const FClip>(MakeShared<FClip>(MakeSound(static_cast<ESound>(I)))); }, UE::Tasks::ETaskPriority::BackgroundNormal));
		}
		for (int32 I = 1; I < static_cast<int32>(EAir::Num); ++I)
		{
			Airs.Add(UE::Tasks::Launch(UE_SOURCE_LOCATION, [I]() { return TSharedPtr<const FClip>(MakeShared<FClip>(MakeAir(static_cast<EAir>(I)))); }, UE::Tasks::ETaskPriority::BackgroundNormal));
		}
		for (int32 I = 1; I < static_cast<int32>(EMusic::Num); ++I)
		{
			Pieces.Add(UE::Tasks::Launch(UE_SOURCE_LOCATION, [I]() { return TSharedPtr<const FClip>(MakeShared<FClip>(MakeMusic(static_cast<EMusic>(I)))); }, UE::Tasks::ETaskPriority::BackgroundNormal));
		}
	}
	return true;
}

UAudioComponent* UGameSound::Start(const FMade& Made, float Volume, float Pitch, bool bAutoDestroy)
{
	if (!Made.IsCompleted())
	{
		return nullptr;
	}
	UClipWave* Wave = NewObject<UClipWave>(this);
	Wave->Use(const_cast<FMade&>(Made).GetResult());
	return UGameplayStatics::CreateSound2D(GetGameInstance()->GetWorld(), Wave, Volume, Pitch, 0.f, nullptr, false, bAutoDestroy);
}

void UGameSound::PlayNow(ESound Sound, float Volume, float Pitch)
{
	const float Level = EffectsLevel() * Volume;
	if (!Ready() || Level <= 0.f)
	{
		return;
	}
	// Fast-forward can ask for the same sound many times at once, which only makes it harsh.
	const double Now = GetGameInstance()->GetWorld()->GetRealTimeSeconds();
	double& Last = LastPlayed.FindOrAdd(Sound, -1.0);
	if (Now - Last < 0.06)
	{
		return;
	}
	Last = Now;
	if (UAudioComponent* One = Start(Sounds[static_cast<int32>(Sound)], Level, Pitch, true))
	{
		One->Play();
		if (Sound == ESound::Toll || Sound == ESound::NewBell)
		{
			QuietUntil = GetGameInstance()->GetWorld()->GetRealTimeSeconds() + 3.5;
		}
	}
}

void UGameSound::Follow(EMusic Piece)
{
	if (!Ready())
	{
		return;
	}
	if (Player && !Player->IsPlaying())
	{
		// The engine gave the voice up, for instance when the sound device changed.
		Playing = EMusic::None;
		Player = nullptr;
		NextTry = GetGameInstance()->GetWorld()->GetRealTimeSeconds() + 2.0;
	}
	if (Piece != Playing && GetGameInstance()->GetWorld()->GetRealTimeSeconds() >= NextTry)
	{
		if (Piece != EMusic::None && !Pieces[static_cast<int32>(Piece) - 1].IsCompleted())
		{
			return; // still being made; asked again next frame
		}
		if (Player)
		{
			Player->bAutoDestroy = true;
			Player->FadeOut(1.4f, 0.f);
			Player = nullptr;
		}
		Playing = Piece;
		if (Piece != EMusic::None)
		{
			MusicSet = MusicLevel();
			Player = Start(Pieces[static_cast<int32>(Piece) - 1], MusicSet, 1.f, false);
			bQuiet = false;
			if (Player)
			{
				Player->FadeIn(1.4f);
				UE_LOG(LogFiveBellsSound, Display, TEXT("Music: %s"), MusicName(Piece));
			}
			else
			{
				Playing = EMusic::None;
			}
		}
	}
	if (!Player)
	{
		return;
	}
	if (MusicSet != MusicLevel())
	{
		MusicSet = MusicLevel();
		Player->SetVolumeMultiplier(MusicSet);
	}
	const bool bHush = GetGameInstance()->GetWorld()->GetRealTimeSeconds() < QuietUntil;
	if (bHush != bQuiet)
	{
		bQuiet = bHush;
		Player->AdjustVolume(bHush ? 0.2f : 2.5f, bHush ? 0.3f : 1.f);
	}
}

void UGameSound::Breathe(EAir Air)
{
	if (!Ready())
	{
		return;
	}
	const double Now = GetGameInstance()->GetWorld()->GetRealTimeSeconds();
	if (AirPlayer && !AirPlayer->IsPlaying())
	{
		Around = EAir::None;
		AirPlayer = nullptr;
		NextAir = Now + 2.0;
	}
	if (Air != Around && Now >= NextAir && (Air == EAir::None || Airs[static_cast<int32>(Air) - 1].IsCompleted()))
	{
		if (AirPlayer)
		{
			AirPlayer->bAutoDestroy = true;
			AirPlayer->FadeOut(2.f, 0.f);
			AirPlayer = nullptr;
		}
		Around = Air;
		if (Air != EAir::None)
		{
			AirSet = EffectsLevel();
			AirPlayer = Start(Airs[static_cast<int32>(Air) - 1], AirSet, 1.f, false);
			if (AirPlayer)
			{
				AirPlayer->FadeIn(2.5f);
				UE_LOG(LogFiveBellsSound, Display, TEXT("Air: %s"), AirName(Air));
			}
			else
			{
				Around = EAir::None;
			}
		}
	}
	if (AirPlayer && AirSet != EffectsLevel())
	{
		AirSet = EffectsLevel();
		AirPlayer->SetVolumeMultiplier(AirSet);
	}
}

void UGameSound::Deinitialize()
{
	if (AirPlayer)
	{
		AirPlayer->Stop();
		AirPlayer = nullptr;
	}
	if (Player)
	{
		Player->Stop();
		Player = nullptr;
	}
	// The worker threads run this module's code, so none may outlive it.
	UE::Tasks::Wait(Sounds);
	UE::Tasks::Wait(Pieces);
	UE::Tasks::Wait(Airs);
	Super::Deinitialize();
}

/** For listening to the clips outside the game, or measuring them. */
static FAutoConsoleCommand WriteSounds(TEXT("FiveBells.WriteSounds"), TEXT("Writes every generated sound and piece of music as .wav files to Saved/Sounds."),
	FConsoleCommandDelegate::CreateLambda([]()
	{
		const FString Folder = FPaths::ProjectSavedDir() / TEXT("Sounds");
		bool bOk = true;
		for (int32 I = 0; I < static_cast<int32>(ESound::Num); ++I)
		{
			bOk &= FFileHelper::SaveArrayToFile(ToWav(MakeSound(static_cast<ESound>(I))), *(Folder / SoundName(static_cast<ESound>(I)) + TEXT(".wav")));
		}
		for (int32 I = 1; I < static_cast<int32>(EMusic::Num); ++I)
		{
			bOk &= FFileHelper::SaveArrayToFile(ToWav(MakeMusic(static_cast<EMusic>(I))), *(Folder / MusicName(static_cast<EMusic>(I)) + TEXT(".wav")));
		}
		for (int32 I = 1; I < static_cast<int32>(EAir::Num); ++I)
		{
			bOk &= FFileHelper::SaveArrayToFile(ToWav(MakeAir(static_cast<EAir>(I))), *(Folder / AirName(static_cast<EAir>(I)) + TEXT(".wav")));
		}
		UE_LOG(LogFiveBellsSound, Display, TEXT("%s %s"), bOk ? TEXT("Sounds written to") : TEXT("Could not write every sound to"), *Folder);
	}));
