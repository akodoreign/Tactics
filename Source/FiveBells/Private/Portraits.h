#pragma once

#include "CoreMinimal.h"

struct FSlateBrush;

/**
 * The painted bust of a person, by name, or null while they have none. Arai Kanae is Data/Portraits/arai_kanae.png.
 * They look to the right. Each is read from disk once and kept.
 */
const FSlateBrush* PortraitOf(const FString& Name);
