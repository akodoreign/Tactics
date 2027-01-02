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

	void MovePad(int32 Direction) { ChoosePad(Direction); }
	void PressPad();
	bool HasPadFocus() const { return PadFocus.IsValid(); }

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
	// Settings, difficulty and gamepad, in HudMenus.cpp
	TSharedRef<SWidget> SettingsPanel() const;
	TSharedRef<SWidget> GuidePanel() const;
	TSharedRef<SWidget> DifficultyPanel() const;
	TSharedRef<SWidget> PadHelp() const;
	/** Keeps the pad on a usable button of the menu on show, one along in Direction, or as near as possible for 0. */
	void ChoosePad(int32 Direction);
	int32 PaintPad(FSlateWindowElementList& Out, int32 Layer) const;
	TWeakPtr<class SPadButton> PadFocus;
	int32 PadIndex = 0;
	int32 PadMenu = INDEX_NONE;

	TSharedRef<SWidget> StanceButton(FiveBells::EStance Stance) const;
	TAttribute<EVisibility> ShowIf(FCheck Check, EVisibility Shown = EVisibility::SelfHitTestInvisible) const;
};
