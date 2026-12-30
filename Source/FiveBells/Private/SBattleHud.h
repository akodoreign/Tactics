#pragma once

#include "BattleController.h"
#include "Widgets/SCompoundWidget.h"

/** Everything drawn over the diorama. It reads the controller each frame and calls its commands. */
class SBattleHud : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SBattleHud) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ABattleController>, Controller)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer,
		const FWidgetStyle& Style, bool bEnabled) const override;
	virtual void Tick(const FGeometry& Geometry, const double Now, const float DeltaSeconds) override;

private:
	TWeakObjectPtr<ABattleController> Owner;

	using FText_ = TFunction<FString(const ABattleController&)>;
	using FCheck = TFunction<bool(const ABattleController&)>;

	TSharedRef<SWidget> Label(int32 Size, FLinearColor Color, FText_ Text, bool bBold = false, float Wrap = 0.f) const;
	TSharedRef<SWidget> Panel(TSharedRef<SWidget> Content, FCheck Visible) const;
	TSharedRef<SWidget> Button(FText_ Text, FCheck Enabled, TFunction<void(ABattleController&)> Command) const;
	TSharedRef<SWidget> Button(const FString& Text, FCheck Enabled, void (ABattleController::*Command)()) const;
	/** The camp panel for the campaign as it stands. Its rows change, so it is built again after each action. */
	TSharedRef<SWidget> CampPanel(const ABattleController& C) const;

	TSharedPtr<class SBox> CampBox;
	int32 CampShown = 0;
	TSharedRef<SWidget> StanceButton(FiveBells::EStance Stance) const;
	TAttribute<EVisibility> ShowIf(FCheck Check, EVisibility Shown = EVisibility::SelfHitTestInvisible) const;
};
