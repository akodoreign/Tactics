#include "SBattleHud.h"

#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

using namespace FiveBells;

namespace
{
	const FLinearColor Paper(0.93f, 0.87f, 0.74f);
	const FLinearColor Gold(1.f, 0.72f, 0.28f);
	const FLinearColor Dim(0.62f, 0.56f, 0.48f);
	const FLinearColor Lacquer(0.035f, 0.016f, 0.018f, 0.9f);

	FLinearColor StanceColor(EStance S)
	{
		return S == EStance::Stone ? FLinearColor(0.75f, 0.6f, 0.38f) : S == EStance::Wind ? FLinearColor(0.45f, 0.85f, 0.55f) : FLinearColor(0.35f, 0.65f, 1.f);
	}

	const FUnit* HoveredUnit(const ABattleController& C)
	{
		const FBattle& B = C.Battle();
		if (B.Grid.Contains(C.Hovered))
		{
			if (const FUnit* U = B.UnitAt(C.Hovered))
			{
				return U;
			}
		}
		return B.Units.IsValidIndex(C.Selected) ? &B.Units[C.Selected] : nullptr;
	}

	FString StrikeText(const FStrikeLine& L)
	{
		if (!L.bCanStrike)
		{
			return TEXT("cannot strike back");
		}
		return FString::Printf(TEXT("%d%s damage   %d%% hit   %d%% crit"), L.Damage, L.Strikes > 1 ? TEXT(" x2") : TEXT(""), L.Hit, L.Crit);
	}

	FForecast AimForecast(const ABattleController& C)
	{
		return C.Battle().Forecast(C.Selected, C.AimTile, C.Target, C.AimStance);
	}
}

TAttribute<EVisibility> SBattleHud::ShowIf(FCheck Check, EVisibility Shown) const
{
	return TAttribute<EVisibility>::CreateLambda([Owner = Owner, Check, Shown]()
	{
		return Owner.IsValid() && Check(*Owner) ? Shown : EVisibility::Collapsed;
	});
}

TSharedRef<SWidget> SBattleHud::Label(int32 Size, FLinearColor Color, FText_ Text, bool bBold, float Wrap) const
{
	return SNew(STextBlock)
		.Font(FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size))
		.ColorAndOpacity(Color)
		.WrapTextAt(Wrap)
		.Text_Lambda([Owner = Owner, Text]() { return Owner.IsValid() ? FText::FromString(Text(*Owner)) : FText::GetEmpty(); });
}

TSharedRef<SWidget> SBattleHud::Panel(TSharedRef<SWidget> Content, FCheck Visible) const
{
	return SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(FLinearColor(0.5f, 0.33f, 0.12f, 0.95f))
		.Padding(1.5f)
		.Visibility(ShowIf(Visible))
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(Lacquer)
			.Padding(FMargin(16.f, 11.f))
			[
				Content
			]
		];
}

TSharedRef<SWidget> SBattleHud::Button(const FString& Text, FCheck Enabled, void (ABattleController::*Command)()) const
{
	return SNew(SBox).Padding(4.f)
		[
			SNew(SButton)
			.IsFocusable(false)
			.ButtonColorAndOpacity(FLinearColor(0.3f, 0.09f, 0.07f))
			.ContentPadding(FMargin(14.f, 7.f))
			.IsEnabled_Lambda([Owner = Owner, Enabled]() { return Owner.IsValid() && Enabled(*Owner); })
			.OnClicked_Lambda([Owner = Owner, Command]()
			{
				if (Owner.IsValid())
				{
					(Owner.Get()->*Command)();
				}
				return FReply::Handled();
			})
			[
				SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 12)).ColorAndOpacity(Paper).Text(FText::FromString(Text))
			]
		];
}

TSharedRef<SWidget> SBattleHud::StanceButton(EStance Stance) const
{
	return SNew(SBox).Padding(3.f)
		[
			SNew(SButton)
			.IsFocusable(false)
			.ContentPadding(FMargin(14.f, 6.f))
			.ButtonColorAndOpacity_Lambda([Owner = Owner, Stance]()
			{
				return Owner.IsValid() && Owner->AimStance == Stance ? StanceColor(Stance) * 2.5f : FLinearColor(0.12f, 0.09f, 0.09f);
			})
			.OnClicked_Lambda([Owner = Owner, Stance]()
			{
				if (Owner.IsValid())
				{
					Owner->PickStance(Stance);
				}
				return FReply::Handled();
			})
			[
				SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 13)).ColorAndOpacity(Paper)
				.Text(FText::FromString(FString::Printf(TEXT("%d  %s"), static_cast<int32>(Stance) + 1, StanceName(Stance))))
			]
		];
}

void SBattleHud::Construct(const FArguments& Args)
{
	Owner = Args._Controller;
	SetVisibility(EVisibility::SelfHitTestInvisible);
	using C = const ABattleController&;
	const FCheck Always = [](C) { return true; };
	const FCheck InBattle = [](C X) { return X.LoadError.IsEmpty() && X.Screen != EScreen::Story && X.Screen != EScreen::Finished; };

	const TSharedRef<SWidget> Header = Panel(
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[Label(17, Gold, [](C X) { return X.Chapter.Title; }, true)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)[Label(12, Paper, [](C X) { return X.Chapter.Objective; })]
		+ SVerticalBox::Slot().AutoHeight()[Label(12, Dim, [](C X)
		{
			return FString::Printf(TEXT("Round %d     Rewinds %d     Bonus: win by round %d with no retreats"), X.Battle().Round, X.RewindsLeft, X.Battle().RewardRounds);
		})], Always);

	const TSharedRef<SWidget> TollPanel = Panel(
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[Label(15, FLinearColor(0.78f, 0.6f, 1.f), [](C X)
		{
			const FTollEvent* T = X.Battle().NextToll();
			const int32 In = T ? T->Round - X.Battle().Round : 0;
			return T ? FString::Printf(TEXT("%s in %d round%s"), TollName(T->Effect), In, In == 1 ? TEXT("") : TEXT("s")) : FString(TEXT("The bell is silent"));
		}, true)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)[Label(12, Paper, [](C X)
		{
			const FTollEvent* T = X.Battle().NextToll();
			return FString(T ? TollText(T->Effect) : TEXT(""));
		}, false, 330.f)]
		+ SVerticalBox::Slot().AutoHeight()[Label(12, Gold, [](C X)
		{
			return FString(X.Battle().IsFoggy() ? TEXT("Now: Grave Fog") : X.Battle().IsDeepRing() ? TEXT("Now: Deep Ring") : TEXT(""));
		})], Always);

	const TSharedRef<SWidget> UnitPanel = Panel(
		SNew(SBox).WidthOverride(350.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Label(17, Gold, [](C X) { const FUnit* U = HoveredUnit(X); return U ? U->Name : FString(); }, true)]
			+ SVerticalBox::Slot().AutoHeight()[Label(12, Dim, [](C X)
			{
				const FUnit* U = HoveredUnit(X);
				return U ? FString::Printf(TEXT("%s, %s     Level %d%s"), *U->Role, *U->House, U->Level,
					U->Team == ETeam::Player ? *FString::Printf(TEXT("     XP %d"), U->XP) : TEXT("")) : FString();
			})]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 5)[Label(14, Paper, [](C X)
			{
				const FUnit* U = HoveredUnit(X);
				return U ? FString::Printf(TEXT("HP %d / %d     %s stance"), U->HP, U->Stats.MaxHP, StanceName(U->Stance)) : FString();
			}, true)]
			+ SVerticalBox::Slot().AutoHeight()[Label(12, Paper, [](C X)
			{
				const FUnit* U = HoveredUnit(X);
				return U ? FString::Printf(TEXT("Power %d   Skill %d   Speed %d\nGuard %d   Ward %d   Move %d"), U->Stats.Power, U->Stats.Skill, U->Stats.Speed,
					U->Stats.Guard, U->Stats.Ward, X.Battle().MoveOf(*U)) : FString();
			})]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 5, 0, 0)[Label(12, Dim, [](C X)
			{
				const FUnit* U = HoveredUnit(X);
				if (!U)
				{
					return FString();
				}
				FString S = FString::Printf(TEXT("%s: might %d, hit %d, range %d"), *U->Weapon.Name, U->Weapon.Might, U->Weapon.Hit, U->Weapon.MinRange);
				S += U->Weapon.MaxRange > U->Weapon.MinRange ? FString::Printf(TEXT("-%d"), U->Weapon.MaxRange) : FString();
				S += U->bCarrying ? TEXT("\nCarrying a comrade: -2 move") : TEXT("");
				S += U->ResolvePhases > 0 ? TEXT("\nResolve: +2 damage") : TEXT("");
				return S;
			}, false, 340.f)]
		], [InBattle](C X) { return InBattle(X) && X.Screen != EScreen::Aiming && HoveredUnit(X); });

	const TSharedRef<SWidget> GroundPanel = Panel(
		Label(12, Paper, [](C X)
		{
			const FBattle& B = X.Battle();
			if (!B.Grid.Contains(X.Hovered))
			{
				return FString();
			}
			const FTerrainInfo& T = TerrainInfo(B.Grid.At(X.Hovered));
			FString S = FString::Printf(TEXT("%s     avoid %+d     guard %+d"), T.Name, T.Avoid, T.Guard);
			S += T.FootCost == 0 ? TEXT("     impassable") : *FString::Printf(TEXT("     move %d"), T.FootCost);
			S += T.Heal > 0 ? *FString::Printf(TEXT("     heals %d"), T.Heal) : TEXT("");
			return S;
		}), [InBattle](C X) { return InBattle(X) && X.Battle().Grid.Contains(X.Hovered); });

	const TSharedRef<SWidget> Forecast = Panel(
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Label(16, Gold, [](C X)
		{
			return FString::Printf(TEXT("%s  against  %s"), *X.Battle().Units[X.Selected].Name, *X.Battle().Units[X.Target].Name);
		}, true)]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 6, 0, 0)[Label(15, Paper, [](C X) { return StrikeText(AimForecast(X).Attacker); }, true)]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 3)[Label(13, FLinearColor(1.f, 0.55f, 0.45f), [](C X)
		{
			return TEXT("In return: ") + StrikeText(AimForecast(X).Defender);
		})]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 6, 0, 0)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[StanceButton(EStance::Stone)]
			+ SHorizontalBox::Slot().AutoWidth()[StanceButton(EStance::Wind)]
			+ SHorizontalBox::Slot().AutoWidth()[StanceButton(EStance::Tide)]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Label(12, Dim, [](C X)
		{
			const int32 Edge = AimForecast(X).Edge;
			const TCHAR* Foe = StanceName(X.Battle().Units[X.Target].Stance);
			return FString::Printf(TEXT("%s stands in %s: %s"), *X.Battle().Units[X.Target].Name, Foe,
				Edge > 0 ? TEXT("you have the edge") : Edge < 0 ? TEXT("they have the edge") : TEXT("evenly matched"));
		})]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 6, 0, 0)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Attack (Enter)"), Always, &ABattleController::Confirm)]
			+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Back (Esc)"), Always, &ABattleController::Cancel)]
		], [](C X) { return X.Screen == EScreen::Aiming; });

	const TSharedRef<SWidget> Actions =
		SNew(SHorizontalBox)
		.Visibility(ShowIf(InBattle))
		+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Wait (Space)"), [](C X) { return X.Screen == EScreen::Selected; }, &ABattleController::WaitHere)]
		+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Undo move (Esc)"), [](C X) { return X.CanUndo(); }, &ABattleController::Cancel)]
		+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Rewind (R)"), [](C X) { return X.CanRewind(); }, &ABattleController::Rewind)]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6, 0)[Label(12, Paper, [](C X) { return FString(X.IsAuto() ? TEXT("Auto-battle on") : TEXT("")); })]
		+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Auto (F)"), Always, &ABattleController::ToggleAuto)]
		+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("End turn (E)"), [](C X) { return X.CanEndTurn(); }, &ABattleController::EndTurn)];

	const TSharedRef<SWidget> StoryPanel = Panel(
		SNew(SBox).WidthOverride(860.f).MinDesiredHeight(110.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Label(18, Gold, [](C X) { return X.Story.Num() > 0 ? X.Story[0].Who : FString(); }, true)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 6)[Label(16, Paper, [](C X) { return X.Story.Num() > 0 ? X.Story[0].Text : FString(); }, false, 820.f)]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[Label(11, Dim, [](C) { return FString(TEXT("Click to continue")); })]
		], [](C X) { return X.Screen == EScreen::Story; });

	const TSharedRef<SWidget> Result = Panel(
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Label(34, Gold, [](C X)
		{
			return FString(X.Battle().Outcome == EOutcome::Victory ? TEXT("The road is won") : TEXT("The field is lost"));
		}, true)]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 8)[Label(15, Paper, [](C X)
		{
			FString S = FString::Printf(TEXT("Rounds: %d\n"), X.Battle().Round);
			for (const FUnit& U : X.Battle().Units)
			{
				if (U.Team == ETeam::Player)
				{
					S += FString::Printf(TEXT("%s: level %d, %s\n"), *U.Name, U.Level, U.bRetreated ? TEXT("retreated, and will be back") : TEXT("held the field"));
				}
			}
			return S + (X.Battle().EarnedReward() ? TEXT("\nBonus earned") : TEXT("\nBonus missed"));
		})]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Play again"), Always, &ABattleController::Restart)]
			+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Rewind"), [](C X) { return X.CanRewind(); }, &ABattleController::Rewind)]
		], [](C X) { return X.Screen == EScreen::Finished; });

	ChildSlot
	[
		SNew(SOverlay)
		.Visibility(EVisibility::SelfHitTestInvisible)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(22.f)[Header]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(22.f)[TollPanel]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(22.f)[UnitPanel]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(22.f)[Forecast]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(22.f)[StoryPanel]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[Result]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(22.f)
		[
			SNew(SVerticalBox)
			.Visibility(EVisibility::SelfHitTestInvisible)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(4.f)[GroundPanel]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[Actions]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			Label(22, FLinearColor(1.f, 0.4f, 0.3f), [](C X) { return X.LoadError; }, true, 900.f)
		]
	];
}

int32 SBattleHud::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer,
	const FWidgetStyle& Style, bool bEnabled) const
{
	const ABattleController* C = Owner.Get();
	const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");

	const auto Text = [&](int32 OnLayer, const FString& What, FVector2D Centre, int32 Size, FLinearColor Color)
	{
		const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Bold", Size, FFontOutlineSettings(FMath::Max(1, Size / 12), FLinearColor(0, 0, 0, Color.A)));
		const FVector2D Box(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(What, Font));
		FSlateDrawElement::MakeText(Out, OnLayer, Geometry.ToPaintGeometry(FVector2f(Box), FSlateLayoutTransform(FVector2f(Centre - Box / 2))), What, Font, ESlateDrawEffect::None, Color);
	};

	if (C && C->GetStage())
	{
		const float Scale = Geometry.GetAccumulatedLayoutTransform().GetScale();
		const auto ToHud = [&](const FVector& World, FVector2D& At)
		{
			const bool bSeen = C->ProjectWorldLocationToScreen(World, At, true);
			At /= Scale;
			return bSeen;
		};

		for (const FFigure& Figure : C->GetStage()->Figures)
		{
			FVector2D At;
			if (!Figure.bVisible || Figure.HP <= 0 || !ToHud(Figure.Root->GetComponentLocation() + FVector(-34, 0, 0), At))
			{
				continue;
			}
			const FVector2D Size(54, 7);
			const auto Bar = [&](FVector2D Offset, FVector2D Extent, FLinearColor Color, int32 OnLayer)
			{
				FSlateDrawElement::MakeBox(Out, OnLayer, Geometry.ToPaintGeometry(FVector2f(Extent), FSlateLayoutTransform(FVector2f(At + Offset))), White, ESlateDrawEffect::None, Color);
			};
			const float Share = FMath::Clamp(float(Figure.HP) / Figure.MaxHP, 0.f, 1.f);
			Bar(-Size / 2 - FVector2D(1.5, 1.5), Size + FVector2D(3, 3), FLinearColor(0, 0, 0, 0.8f), Layer);
			Bar(-Size / 2, FVector2D(Size.X * Share, Size.Y), FMath::Lerp(FLinearColor(0.9f, 0.16f, 0.08f), FLinearColor(0.3f, 0.75f, 0.2f), Share), Layer + 1);
			// The stance letter sits beside the bar, always visible.
			Bar(FVector2D(-Size.X / 2 - 19, -9), FVector2D(17, 17), StanceColor(Figure.Stance) * 0.4f, Layer);
			Text(Layer + 1, FString(StanceName(Figure.Stance)).Left(1), At + FVector2D(-Size.X / 2 - 9, -1), 10, FLinearColor::White);
		}

		for (const FFloater& F : C->Floaters)
		{
			FVector2D At;
			if (ToHud(F.At, At))
			{
				FLinearColor Color = F.Color;
				Color.A = FMath::Clamp((1.2f - F.Age) * 2.5f, 0.f, 1.f);
				Text(Layer + 2, F.Text, At - FVector2D(0, F.Age * 40.f), 22, Color);
			}
		}

		if (C->BannerTime > 0.f && C->Screen != EScreen::Story)
		{
			const FVector2D Full(Geometry.GetLocalSize());
			const float Alpha = FMath::Clamp(C->BannerTime * 2.5f, 0.f, 1.f);
			FSlateDrawElement::MakeBox(Out, Layer + 3, Geometry.ToPaintGeometry(FVector2f(Full.X, 86.f), FSlateLayoutTransform(FVector2f(0.f, Full.Y * 0.3f - 43.f))), White,
				ESlateDrawEffect::None, FLinearColor(0.03f, 0.01f, 0.012f, 0.78f * Alpha));
			Text(Layer + 4, C->Banner, FVector2D(Full.X / 2, Full.Y * 0.3f), 32, FLinearColor(Gold.R, Gold.G, Gold.B, Alpha));
		}
	}
	return SCompoundWidget::OnPaint(Args, Geometry, Cull, Out, Layer + 5, Style, bEnabled);
}
