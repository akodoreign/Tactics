#pragma once

#include "CoreMinimal.h"
#include "Sound/SoundWaveProcedural.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Synth.h"
#include "Tasks/Task.h"
#include "GameSound.generated.h"

class UAudioComponent;

/** One playing copy of a clip. Each play needs its own, because it remembers how far it has got. */
UCLASS()
class UClipWave : public USoundWaveProcedural
{
	GENERATED_BODY()

public:
	void Use(const TSharedPtr<const FiveBells::FClip>& InClip);
	virtual int32 GeneratePCMData(uint8* PCMData, const int32 SamplesNeeded) override;

private:
	TSharedPtr<const FiveBells::FClip> Clip;
	int32 At = 0; // only the audio thread moves this
};

/**
 * Plays the generated sounds and music. The clips are made on worker threads the first time sound is wanted;
 * until then, and whenever there is no audio device, every call here does nothing.
 */
UCLASS()
class FIVEBELLS_API UGameSound : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** The one for this world's game, or null. */
	static UGameSound* Get(const UObject* World);
	/** Play an effect if there is anything to play it on. */
	static void Play(const UObject* World, FiveBells::ESound Sound, float Volume = 1.f, float Pitch = 1.f);

	/** 0 is silent, 1 is full. Music changes at once, effects from the next one on. Cheap enough to call every frame. */
	void SetMasterVolume(float Volume) { Master = FMath::Clamp(Volume, 0.f, 1.f); }
	void SetMusicVolume(float Volume) { Music = FMath::Clamp(Volume, 0.f, 1.f); }
	void SetEffectsVolume(float Volume) { Effects = FMath::Clamp(Volume, 0.f, 1.f); }
	float MusicLevel() const { return Master * Music; }
	float EffectsLevel() const { return Master * Effects; }

	/** Call every frame with the piece that should be playing. Changing it fades from one to the other. */
	void Follow(FiveBells::EMusic Piece);
	/** The same for the air of a place. It counts as an effect for the volume. */
	void Breathe(FiveBells::EAir Air);

	virtual void Deinitialize() override;

private:
	using FMade = UE::Tasks::TTask<TSharedPtr<const FiveBells::FClip>>;

	UPROPERTY()
	TObjectPtr<UAudioComponent> Player;

	UPROPERTY()
	TObjectPtr<UAudioComponent> AirPlayer;

	TArray<FMade> Sounds;
	TArray<FMade> Airs;
	FiveBells::EAir Around = FiveBells::EAir::None;
	float AirSet = -1.f;
	double NextAir = 0.0;
	TArray<FMade> Pieces;
	FiveBells::EMusic Playing = FiveBells::EMusic::None;
	float Master = 1.f;
	float Music = 1.f;
	float Effects = 1.f;
	float MusicSet = -1.f;     // what Player was last told
	double QuietUntil = 0.0;   // music steps back while the bell rings
	TMap<FiveBells::ESound, double> LastPlayed;
	double NextTry = 0.0;      // when a voice that was refused may be asked for again
	bool bQuiet = false;

	/** False without an audio device. Starts making the clips the first time it is true. */
	bool Ready();
	void PlayNow(FiveBells::ESound Sound, float Volume, float Pitch);
	UAudioComponent* Start(const FMade& Made, float Volume, float Pitch, bool bAutoDestroy);
};
