// The settings and difficulty panels, and moving between buttons with a gamepad.
#include "SBattleHud.h"

#include "Guide.h"
#include "PadCursor.h"
#include "SPadButton.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"

using namespace FiveBells;

namespace HudMenus
{
	const FLinearColor Ink(0.93f, 0.87f, 0.74f);
	const FLinearColor Bright(1.f, 0.72f, 0.28f);
	const FLinearColor Faint(0.62f, 0.56f, 0.48f);

	/** Every button on show, in the order they are laid out. */
	void Collect(const TSharedRef<SWidget>& Widget, TArray<TSharedRef<SPadButton>>& Out)
	{
		if (!Widget->GetVisibility().IsVisible())
		{
			return;
		}
		if (Widget->GetType() == TEXT("SPadButton"))
		{
			Out.Add(StaticCastSharedRef<SPadButton>(Widget));
			return;
		}
		FChildren* Children = Widget->GetChildren();
		for (int32 I = 0; I < Children->Num(); ++I)
		{
			Collect(Children->GetChildAt(I), Out);
		}
	}
}

void SBattleHud::ChoosePad(int32 Direction)
{
	if (!Owner.IsValid() || !Owner->IsPadMenu())
	{
		PadFocus.Reset();
		PadMenu = INDEX_NONE;
		return;
	}
	const bool bCamp = Owner->Screen == EScreen::Camp;
	const int32 Menu = static_cast<int32>(Owner->Screen) * 2 + (Owner->bAskNewGame ? 1 : 0) + (bCamp ? 100 * (Owner->CampTab + 1) : 0);
	const bool bOpened = Menu != PadMenu;
	if (bOpened)
	{
		PadMenu = Menu;
		PadIndex = Owner->bAskNewGame ? static_cast<int32>(EDifficulty::Steady) : 0;
	}

	TArray<TSharedRef<SPadButton>> Buttons;
	HudMenus::Collect(AsShared(), Buttons);
	// A page of the camp opens on its first row: three other pages come before it, and three buttons for leaving after the last.
	if (bOpened && bCamp && Buttons.Num() > 6)
	{
		PadIndex = 3;
	}
	TArray<bool> Usable;
	for (const TSharedRef<SPadButton>& Button : Buttons)
	{
		Usable.Add(Button->IsEnabled());
	}
	const int32 Chosen = StepChoice(Usable, PadIndex, Direction);
	if (Chosen == INDEX_NONE)
	{
		PadFocus.Reset();
		return;
	}
	const TSharedPtr<SPadButton> Now = Buttons[Chosen];
	PadIndex = Chosen;
	if (Now != PadFocus.Pin())
	{
		PadFocus = Now;
		for (TSharedPtr<SWidget> Parent = Now->GetParentWidget(); Parent.IsValid(); Parent = Parent->GetParentWidget())
		{
			if (Parent->GetType() == TEXT("SScrollBox"))
			{
				StaticCastSharedPtr<SScrollBox>(Parent)->ScrollDescendantIntoView(Now, false);
			}
		}
	}
}

void SBattleHud::PressPad()
{
	// The controller has already left the row of battle buttons, so do not choose again here.
	if (const TSharedPtr<SPadButton> Button = PadFocus.Pin(); Button.IsValid() && Button->IsEnabled())
	{
		Button->Press();
	}
}

int32 SBattleHud::PaintPad(FSlateWindowElementList& Out, int32 Layer) const
{
	const TSharedPtr<SPadButton> Button = PadFocus.Pin();
	if (!Button.IsValid())
	{
		return Layer;
	}
	const FGeometry& At = Button->GetPaintSpaceGeometry();
	const FVector2f Size(At.GetLocalSize());
	const auto Edge = [&](FVector2f Corner, FVector2f Extent)
	{
		FSlateDrawElement::MakeBox(Out, Layer + 1, At.ToPaintGeometry(Extent, FSlateLayoutTransform(Corner)), FCoreStyle::Get().GetBrush("WhiteBrush"), ESlateDrawEffect::None, HudMenus::Bright);
	};
	constexpr float Thick = 3.f;
	Edge(FVector2f(0, 0), FVector2f(Size.X, Thick));
	Edge(FVector2f(0, Size.Y - Thick), FVector2f(Size.X, Thick));
	Edge(FVector2f(0, 0), FVector2f(Thick, Size.Y));
	Edge(FVector2f(Size.X - Thick, 0), FVector2f(Thick, Size.Y));
	return Layer + 1;
}

TSharedRef<SWidget> SBattleHud::DifficultyPanel() const
{
	using C = const ABattleController&;
	const TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox).Visibility(ShowIf([](C X) { return X.Screen == EScreen::Title && X.bAskNewGame; }));
	Rows->AddSlot().AutoHeight().Padding(4, 0, 0, 4)[Label(18, HudMenus::Bright, [](C) { return FString(TEXT("How hard should the road be?")); }, true)];
	for (int32 I = 0; I < static_cast<int32>(EDifficulty::Num); ++I)
	{
		const EDifficulty Choice = static_cast<EDifficulty>(I);
		const FString Name = DifficultyInfo(Choice).Name + FString(Choice == EDifficulty::Steady ? TEXT(" (Enter)") : TEXT(""));
		Rows->AddSlot().AutoHeight().HAlign(HAlign_Left)[SNew(SBox).WidthOverride(320.f)
			[Button([Name](C) { return Name; }, [](C) { return true; }, [Choice](ABattleController& X) { X.StartNewGame(Choice); })]];
		Rows->AddSlot().AutoHeight().Padding(8, 0, 0, 8)[Label(12, HudMenus::Ink, [Choice](C) { return FString(DifficultyInfo(Choice).Text); }, false, 520.f)];
	}
	Rows->AddSlot().AutoHeight().HAlign(HAlign_Left)[SNew(SBox).WidthOverride(320.f)[Button(TEXT("Back (Esc)"), [](C) { return true; }, &ABattleController::Cancel)]];
	Rows->AddSlot().AutoHeight().Padding(4, 8)[Label(13, HudMenus::Ink, [](C X)
	{
		return FString(X.CanContinue() ? TEXT("The difficulty stays for the whole campaign. This replaces your current game; its save is kept beside the new one.")
			: TEXT("The difficulty stays for the whole campaign."));
	}, false, 520.f)];
	return Rows;
}

TSharedRef<SWidget> SBattleHud::SettingsPanel() const
{
	using C = const ABattleController&;
	const FCheck Always = [](C) { return true; };
	const TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	const auto Row = [&](int32 Index, TSharedRef<SWidget> Content)
	{
		Rows->AddSlot().AutoHeight().Padding(0, 2)
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.Padding(FMargin(10.f, 2.f))
			.BorderBackgroundColor_Lambda([Owner = Owner, Index]()
			{
				return Owner.IsValid() && Owner->SettingsRow == Index ? FLinearColor(0.32f, 0.2f, 0.06f, 0.9f) : FLinearColor::Transparent;
			})
			[
				Content
			]
		];
	};
	Rows->AddSlot().AutoHeight().Padding(10, 0, 0, 8)[Label(24, HudMenus::Bright, [](C) { return FString(TEXT("Settings")); }, true)];
	for (int32 I = 0; I < static_cast<int32>(ESetting::Num); ++I)
	{
		const ESetting Which = static_cast<ESetting>(I);
		Row(I,
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[Label(14, HudMenus::Ink, [Which](C) { return FString(SettingName(Which)); }, true)]
			+ SHorizontalBox::Slot().AutoWidth()[Button([](C) { return FString(TEXT("<")); }, Always, [Which](ABattleController& X) { X.StepSetting(Which, -1); })]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(120.f).HAlign(HAlign_Center)
				[Label(14, HudMenus::Bright, [Which](C X) { return X.Settings.ValueText(Which); }, true)]]
			+ SHorizontalBox::Slot().AutoWidth()[Button([](C) { return FString(TEXT(">")); }, Always, [Which](ABattleController& X) { X.StepSetting(Which, 1); })]);
	}
	Row(static_cast<int32>(ESetting::Num), SNew(SBox).HAlign(HAlign_Center)[Button(TEXT("Done (Esc)"), Always, &ABattleController::CloseSettings)]);
	const TSharedRef<SBox> Leave = SNew(SBox).HAlign(HAlign_Center).Visibility(ShowIf([](C X) { return X.IsBattle(); }))
		[Button([](C X) { return FString(X.bAskLeave ? TEXT("This battle could not be saved. Leave it?") : TEXT("Leave battle (it is saved)")); }, Always, [](ABattleController& X) { X.LeaveBattle(); })];
	Row(static_cast<int32>(ESetting::Num) + 1, SNew(SBox).HAlign(HAlign_Center)[Button(TEXT("How to play (H)"), Always, &ABattleController::OpenGuide)]);
	Row(static_cast<int32>(ESetting::Num) + 2, Leave);
	Rows->AddSlot().AutoHeight().Padding(10, 8, 0, 0)[Label(12, HudMenus::Faint, [](C X)
	{
		return !X.SettingsNote.IsEmpty() ? X.SettingsNote : FString(X.IsPad() ? TEXT("Up and down choose, left and right change") : TEXT("Click, or use the arrow keys"));
	})];

	return SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.6f))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.Visibility(ShowIf([](C X) { return X.bSettingsOpen && !X.bGuideOpen; }, EVisibility::Visible)) // so that no click reaches the game below
		[
			Panel(SNew(SBox).WidthOverride(500.f)[Rows], Always)
		];
}

TSharedRef<SWidget> SBattleHud::GuidePanel() const
{
	using C = const ABattleController&;
	const FCheck Always = [](C) { return true; };
	const TArray<FGuidePage> Pages = GuidePages();
	const TSharedRef<SVerticalBox> Names = SNew(SVerticalBox);
	const TSharedRef<SOverlay> Texts = SNew(SOverlay);
	for (int32 I = 0; I < Pages.Num(); ++I)
	{
		const FString Title = Pages[I].Title;
		Names->AddSlot().AutoHeight().Padding(0, 2)
		[
			SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).Padding(FMargin(2.f))
			.BorderBackgroundColor_Lambda([Owner = Owner, I]() { return Owner.IsValid() && Owner->GuidePage == I ? FLinearColor(0.5f, 0.3f, 0.06f, 0.7f) : FLinearColor::Transparent; })
			[Button([Title](C) { return Title; }, Always, [I](ABattleController& X) { X.ShowGuidePage(I); })]
		];
		const TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox).Visibility(ShowIf([I](C X) { return X.GuidePage == I; }));
		Rows->AddSlot().AutoHeight().Padding(0, 0, 0, 6)[Label(22, HudMenus::Bright, [Title](C) { return Title; }, true)];
		for (const FGuideEntry& Entry : Pages[I].Entries)
		{
			Rows->AddSlot().AutoHeight().Padding(0, 5, 0, 1)[Label(14, HudMenus::Ink, [Entry](C) { return Entry.What; }, true)];
			Rows->AddSlot().AutoHeight()[Label(13, HudMenus::Ink, [Entry](C) { return Entry.How; }, false, 640.f)];
		}
		Texts->AddSlot()[Rows];
	}
	return SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.6f))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.Visibility(ShowIf([](C X) { return X.bSettingsOpen && X.bGuideOpen; }, EVisibility::Visible))
		[
			Panel(SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(200.f)[Names]]
					+ SHorizontalBox::Slot().AutoWidth().Padding(18, 4, 6, 4)[SNew(SBox).WidthOverride(660.f).HeightOverride(560.f)[Texts]]
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 12, 0)[Label(12, HudMenus::Faint, [](C X) { return FString(X.IsPad() ? TEXT("Up and down turn the page") : TEXT("Click, or use the arrow keys")); })]
					+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Done (Esc)"), Always, &ABattleController::CloseSettings)]
				], Always)
		];
}

TSharedRef<SWidget> SBattleHud::PadHelp() const
{
	using C = const ABattleController&;
	return Panel(Label(12, HudMenus::Faint, [](C X)
	{
		return FString(X.Screen == EScreen::Ending ? TEXT("A turn the page     Menu settings")
			: X.bPadBar ? TEXT("A press     B back to the board")
			: X.IsAuto() ? TEXT("B stop auto-battle     RT faster")
			: X.Screen == EScreen::Aiming ? TEXT("Left and right change stance     A attack     B back")
			: X.Screen == EScreen::Selected ? TEXT("A go or strike     X wait     B back     Y buttons")
			: TEXT("A choose     LB RB next hero     Y buttons     LT goal     RT faster     Menu settings"));
	}), [](C X) { return X.IsPad() && (X.Screen == EScreen::Ending || (X.IsBattle() && X.Screen != EScreen::Story && X.Screen != EScreen::Finished)); });
}
