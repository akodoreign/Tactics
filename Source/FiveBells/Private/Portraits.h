#pragma once

#include "BattleTypes.h"

struct FSlateBrush;

/**
 * The painted bust of a person, or null while they have none. Arai Kanae is Data/Portraits/arai_kanae.png.
 * Someone among Units without a picture of their own gets the one of their kind: Captain Dogen is warden.png.
 * They look to the right. Each is read from disk once and kept.
 */
const FSlateBrush* PortraitOf(const FString& Name, const TArray<FiveBells::FUnit>& Units = {});

/** Only the face, small and in a round frame, to float over someone on the board. Made from the bust once and kept. Null while they have none. */
const FSlateBrush* TokenOf(const FString& Name);
