#pragma once

#include "Widgets/SLeafWidget.h"

class ABattleController;

/** The whole board at a glance, in a corner: ground, people, goals, the next Toll, and what the camera sees. A click looks there. */
class SSmallMap : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SSmallMap) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ABattleController>, Controller)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);
	virtual FVector2D ComputeDesiredSize(float) const override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;

private:
	float TileSide() const;
	FReply Look(const FGeometry& Geometry, const FPointerEvent& Event);
	TWeakObjectPtr<ABattleController> Owner;
};
