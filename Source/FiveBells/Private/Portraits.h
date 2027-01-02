#pragma once

#include "BattleTypes.h"

struct FSlateBrush;

/**
 * The painted bust of a person, or null while they have none. Arai Kanae is Data/Portraits/arai_kanae.png.
 * Someone among Units without a picture of their own gets the one of their kind: Captain Dogen is warden.png.
 * They look to the right. Each is read from disk once and kept.
 */
const FSlateBrush* PortraitOf(const FString& Name, const TArray<FiveBells::FUnit>& Units = {});

/** What moves a living portrait: a time, whether the eyes are shut, the wind, and whether this is the one who speaks. */
struct FLife
{
	double Seconds = 0;
	double Wind = 1.5;
	bool bShut = false;
	bool bSpeaks = true;
};

/** The same portrait, alive: its hair moves by the formula in HairMotion.h, and its eyes can shut. Null while there is none. */
const FSlateBrush* LivingOf(const FString& Name, const TArray<FiveBells::FUnit>& Units, const FLife& Life);

/** What to lay over a portrait while the eyes are shut. Null if it cannot blink. */
const FSlateBrush* BlinkOf(const FString& Name, const TArray<FiveBells::FUnit>& Units = {});

/** True for a moment every few seconds, and for everyone at a time of their own. */
bool IsBlinking(const FString& Name, double Seconds);

/** Only the face, small and in a round frame, to float over someone on the board. Made from the bust once and kept. Null while they have none. */
const FSlateBrush* TokenOf(const FString& Name);
