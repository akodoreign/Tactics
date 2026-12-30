#pragma once

#include "CoreMinimal.h"

class ABattleController;
class FSlateWindowElementList;
struct FGeometry;

/** Arrows at the edge of the screen towards the Toll's marked tiles and what the goal needs, for as long as they are out of view. */
void PaintPointers(const ABattleController& C, const FGeometry& Geometry, FSlateWindowElementList& Out, int32 Layer);
