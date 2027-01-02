#include "SBattleHud.h"

#include "SSmallMap.h"

#include "GameSound.h"
#include "Portraits.h"
#include "TollPointer.h"
#include "Fonts/FontMeasure.h"
#include "SPadButton.h"
#include "Framework/Application/SlateApplication.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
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

	/** White, for tinting, with soft corners. Kept for good, since widgets only point to their brushes. */
	const FSlateBrush& Rounded(float Radius)
	{
		static TMap<float, TUniquePtr<FSlateRoundedBoxBrush>> Kept;
		TUniquePtr<FSlateRoundedBoxBrush>& Found = Kept.FindOrAdd(Radius);
		if (!Found)
		{
			Found = MakeUnique<FSlateRoundedBoxBrush>(FLinearColor::White, Radius);
		}
		return *Found;
	}

	/** Lacquered, with a thin gilt line that brightens under the mouse. */
	const FButtonStyle& Lacquered()
	{
		static const FButtonStyle Style = FButtonStyle()
			.SetNormal(FSlateRoundedBoxBrush(FLinearColor(0.62f, 0.62f, 0.62f), 6.f, FLinearColor(1.f, 0.7f, 0.35f, 0.35f), 1.f))
			.SetHovered(FSlateRoundedBoxBrush(FLinearColor(1.9f, 1.9f, 1.9f), 6.f, FLinearColor(1.f, 0.8f, 0.45f, 0.95f), 1.5f))
			.SetPressed(FSlateRoundedBoxBrush(FLinearColor(0.4f, 0.4f, 0.4f), 6.f, FLinearColor(1.f, 0.8f, 0.45f, 0.95f), 1.5f))
			.SetDisabled(FSlateRoundedBoxBrush(FLinearColor(0.2f, 0.2f, 0.2f, 0.6f), 6.f))
			.SetNormalPadding(FMargin(0.f))
			.SetPressedPadding(FMargin(0.f, 1.f, 0.f, -1.f));
		return Style;
	}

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
		.BorderImage(&Rounded(9.f))
		.BorderBackgroundColor(FLinearColor(0.62f, 0.4f, 0.14f, 0.95f))
		.Padding(2.f)
		.Visibility(ShowIf(Visible))
		[
			SNew(SBorder)
			.BorderImage(&Rounded(7.f))
			.BorderBackgroundColor(Lacquer)
			.Padding(FMargin(16.f, 11.f))
			[
				Content
			]
		];
}

TSharedRef<SWidget> SBattleHud::Button(const FString& Text, FCheck Enabled, void (ABattleController::*Command)()) const
{
	return Button([Text](const ABattleController&) { return Text; }, Enabled, [Command](ABattleController& C) { (C.*Command)(); });
}

TSharedRef<SWidget> SBattleHud::Button(FText_ Text, FCheck Enabled, TFunction<void(ABattleController&)> Command) const
{
	return SNew(SBox).Padding(4.f)
		[
			SNew(SPadButton)
			.ButtonStyle(&Lacquered())
			.IsFocusable(false)
			.ButtonColorAndOpacity(FLinearColor(0.085f, 0.02f, 0.018f))
			.ContentPadding(FMargin(16.f, 9.f))
			.IsEnabled_Lambda([Owner = Owner, Enabled]() { return Owner.IsValid() && Enabled(*Owner); })
			.OnClicked_Lambda([Owner = Owner, Command]()
			{
				if (Owner.IsValid())
				{
					UGameSound::Play(Owner.Get(), ESound::Click);
					Command(*Owner);
				}
				return FReply::Handled();
			})
			[
				SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 12)).ColorAndOpacity(Paper)
				.Text_Lambda([Owner = Owner, Text]() { return Owner.IsValid() ? FText::FromString(Owner->Hint(Text(*Owner))) : FText::GetEmpty(); })
			]
		];
}

TSharedRef<SWidget> SBattleHud::StanceButton(EStance Stance) const
{
	return SNew(SBox).Padding(3.f)
		[
			SNew(SButton)
			.ButtonStyle(&Lacquered())
			.IsFocusable(false)
			.ContentPadding(FMargin(14.f, 6.f))
			.ButtonColorAndOpacity_Lambda([Owner = Owner, Stance]()
			{
				return Owner.IsValid() && Owner->AimStance == Stance ? StanceColor(Stance) * 0.55f : FLinearColor(0.05f, 0.03f, 0.03f);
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

TSharedRef<SWidget> SBattleHud::CampPanel(const ABattleController& C) const
{
	using X_ = const ABattleController&;
	const FCampaign& Camp = C.Campaign;
	const auto Fixed = [](const FString& Text) { return [Text](X_) { return Text; }; };
	const FCheck Always = [](X_) { return true; };

	const TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	const auto Row = [&](TSharedRef<SWidget> Left, TSharedRef<SWidget> Right)
	{
		Rows->AddSlot().AutoHeight().Padding(0, 1)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[Left]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(130.f)[Right]]
		];
	};
	const auto Heading = [&](const TCHAR* Text) { Rows->AddSlot().AutoHeight().Padding(0, 8, 0, 2)[Label(14, Gold, Fixed(Text), true)]; };

	const TArray<int32> Ready = Camp.OpenTalks(C.Data);
	const bool bCarry = Camp.Scrolls.Num() > 0 || Camp.Heroes.ContainsByPredicate([](const FHeroRecord& H) { return H.bTraveler; });
	const int32 Counts[] = { 0, Ready.Num(), 0, C.SideTitles.Num() };
	const TCHAR* const Names[] = { TEXT("Company"), TEXT("Talks"), TEXT("Travel"), TEXT("Side roads") };
	const TSharedRef<SHorizontalBox> Tabs = SNew(SHorizontalBox);
	for (int32 I = 0; I < UE_ARRAY_COUNT(Names); ++I)
	{
		const FString Name = Counts[I] > 0 ? FString::Printf(TEXT("%s (%d)"), Names[I], Counts[I]) : FString(Names[I]);
		const TSharedRef<SWidget> Open = SNew(SBox).Padding(4.f)
			[
				SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0.5f, 0.3f, 0.06f, 0.55f)).Padding(FMargin(16.f, 9.f))[Label(12, Gold, Fixed(Name), true)]
			];
		Tabs->AddSlot().AutoWidth()[I == C.CampTab ? Open : Button(Fixed(Name), Always, [I](ABattleController& X) { X.ShowCampTab(I); })];
	}
	const auto Face = [&](const FString& Key) -> TSharedRef<SWidget>
	{
		const FUnit* U = C.Roster.FindByPredicate([&Key](const FUnit& X) { return X.Key == FName(*Key); });
		return SNew(SBox).WidthOverride(36.f).HeightOverride(36.f)[SNew(SImage).Image(U ? TokenOf(U->Name) : nullptr)];
	};
	const auto WithFaces = [&](TArray<FString> Keys, TSharedRef<SWidget> Words) -> TSharedRef<SWidget>
	{
		const TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox);
		for (const FString& Key : Keys)
		{
			Line->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 1, 5, 1)[Face(Key)];
		}
		Line->AddSlot().FillWidth(1.f).VAlign(VAlign_Center).Padding(4, 0, 0, 0)[Words];
		return Line;
	};

	if (C.CampTab == 0)
	{
	Heading(TEXT("Rest"));
	const bool bBruises = Camp.Heroes.ContainsByPredicate([](const FHeroRecord& H) { return H.bBruised; });
	Row(Label(12, bBruises ? Paper : Dim, Fixed(bBruises ? TEXT("Heals every bruise") : TEXT("Nobody is bruised"))),
		Button(TEXT("Rest"), [](X_ X) { return X.Campaign.CanRest(); }, &ABattleController::Rest));

	Heading(TEXT("Train a hero"));
	for (const FUnit& U : C.Roster)
	{
		const FString Key = U.Key.ToString().ToLower();
		const FHeroRecord* H = Camp.Hero(Key);
		const FString State = U.bBruised ? FString(TEXT("     Bruised, rest first")) : H && H->bTrained ? FString(TEXT("     Trained")) : FString();
		Row(WithFaces({ Key },
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Label(12, Paper, Fixed(U.Name), true)]
			+ SVerticalBox::Slot().AutoHeight()[Label(11, U.bBruised ? FLinearColor(1.f, 0.55f, 0.45f) : Dim, Fixed(FString::Printf(TEXT("Level %d     XP %d     HP %d%s"), U.Level, U.XP, U.Stats.MaxHP, *State)))]),
			Button(Fixed(FString::Printf(TEXT("+%d XP"), Camp.TrainXP(Key))), [Key](X_ X) { return X.Campaign.CanTrain(Key); }, [Key](ABattleController& X) { X.Train(Key); }));
	}
	}

	if (C.CampTab == 2 && !bCarry)
	{
		Rows->AddSlot().AutoHeight().Padding(0, 8)[Label(12, Dim, Fixed(TEXT("Nothing to decide here yet. Scrolls that the company finds, and travelers who join it, are kept on this page.")), false, 440.f)];
	}
	if (C.CampTab == 2 && Camp.Heroes.ContainsByPredicate([](const FHeroRecord& H) { return H.bTraveler; }))
	{
		Heading(TEXT("The Travelers"));
		const FUnit* U = C.Roster.FindByPredicate([&Camp](const FUnit& X) { return !Camp.Companion.IsEmpty() && X.Key == FName(*Camp.Companion); });
		Row(Label(12, Paper, Fixed(TEXT("One of them may come along to the next chapter")), false, 300.f),
			Button(Fixed(U ? U->Short : FString(TEXT("Nobody"))), [](X_ X) { return X.Screen == EScreen::Camp; }, [](ABattleController& X) { X.PassCompanion(); }));
	}
	if (C.CampTab == 2 && Camp.Scrolls.Num() > 0)
	{
		Heading(TEXT("Who carries which scroll"));
		for (const FScrollRecord& S : Camp.Scrolls)
		{
			const EScroll Kind = S.Kind;
			const FUnit* U = C.Roster.FindByPredicate([&S](const FUnit& X) { return !S.Bearer.IsEmpty() && X.Key == FName(*S.Bearer); });
			Row(
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[Label(12, Paper, Fixed(ScrollName(Kind)), true)]
				+ SVerticalBox::Slot().AutoHeight()[Label(11, Dim, Fixed(ScrollText(Kind)), false, 300.f)],
				Button(Fixed(U ? U->Short : FString(TEXT("Nobody"))), [](X_ X) { return X.Screen == EScreen::Camp; }, [Kind](ABattleController& X) { X.PassScroll(Kind); }));
		}
	}
	if (C.CampTab == 3 && C.SideTitles.IsEmpty())
	{
		Rows->AddSlot().AutoHeight().Padding(0, 8)[Label(12, Dim, Fixed(TEXT("No road leads off from here tonight.")))];
	}
	if (C.CampTab == 3 && C.SideTitles.Num() > 0)
	{
		Heading(TEXT("Optional battles"));
		for (const TPair<int32, FString>& Way : C.SideTitles)
		{
			const int32 Index = Way.Key;
			Row(
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[Label(12, Paper, Fixed(Way.Value), true)]
				+ SVerticalBox::Slot().AutoHeight()[Label(11, Dim, Fixed(C.Data.Sides[Index].Text), false, 300.f)]
				+ SVerticalBox::Slot().AutoHeight()[Label(11, FLinearColor(1.f, 0.55f, 0.2f), Fixed(C.SideOdds.FindRef(Index)), false, 300.f)],
				Button(Fixed(TEXT("Go")), [](X_ X) { return X.Screen == EScreen::Camp; }, [Index](ABattleController& X) { X.TakeSide(Index); }));
		}
	}

	// Whoever is closest to the next rank of their bond comes first.
	TArray<int32> Open = C.CampTab == 1 ? Ready : TArray<int32>();
	const auto ToGo = [&](int32 Index)
	{
		const int32 Points = Camp.BondPoints(C.Data.Talks[Index].A, C.Data.Talks[Index].B);
		const int32 Rank = BondRankAt(Points);
		return Rank == 3 ? 100 : (Rank == 0 ? 10 : Rank == 1 ? 25 : 45) - Points;
	};
	Open.StableSort([&ToGo](int32 A, int32 B) { return ToGo(A) < ToGo(B); });
	if (C.CampTab == 1)
	{
	Heading(TEXT("Let two heroes talk"));
	if (Open.IsEmpty())
	{
		Rows->AddSlot().AutoHeight()[Label(12, Dim, Fixed(TEXT("Nobody has more to say tonight")))];
	}
	}
	for (const int32 Index : Open)
	{
		const FTalk& Scene = C.Data.Talks[Index];
		const auto NameOf = [&](const FString& Key)
		{
			const FUnit* U = C.Roster.FindByPredicate([&](const FUnit& X) { return X.Key == FName(*Key); });
			return U ? U->Short : Key;
		};
		const int32 Points = Camp.BondPoints(Scene.A, Scene.B);
		const int32 Rank = BondRankAt(Points);
		const FString Bond = Rank == 3 ? FString(TEXT("Bond rank 3")) : FString::Printf(TEXT("Bond rank %d     %d of %d to the next"), Rank, Points, Rank == 0 ? 10 : Rank == 1 ? 25 : 45);
		Row(WithFaces({ Scene.A, Scene.B },
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Label(12, Paper, Fixed(NameOf(Scene.A) + TEXT(" and ") + NameOf(Scene.B)), true)]
			+ SVerticalBox::Slot().AutoHeight()[Label(11, Dim, Fixed(Bond))]),
			Button(Fixed(FString::Printf(TEXT("+%d bond"), FCampaign::TalkPoints)), [](X_ X) { return X.Campaign.Actions > 0; }, [Index](ABattleController& X) { X.Talk(Index); }));
	}

	const bool bRoad = !C.NextTitle.IsEmpty();
	return Panel(
		SNew(SBox).WidthOverride(470.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Label(24, Gold, Fixed(TEXT("Camp")), true)]
			+ SVerticalBox::Slot().AutoHeight()[Label(13, Paper, Fixed(FString::Printf(TEXT("Actions left tonight: %d"), Camp.Actions)))]
			+ SVerticalBox::Slot().AutoHeight().Padding(-4, 4, 0, 0)[Tabs]
			+ SVerticalBox::Slot().FillHeight(1.f)[SNew(SScrollBox) + SScrollBox::Slot()[Rows]]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 4)[Label(12, bRoad ? Paper : Dim,
				Fixed(bRoad ? TEXT("Next, ") + C.NextTitle : FString(TEXT("The next chapter is still being written. Your company is saved and will march when it arrives."))), false, 460.f)]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Title screen"), Always, &ABattleController::GoToTitle)]
				+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Settings"), Always, &ABattleController::OpenSettings)]
				+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("March"), [bRoad](X_) { return bRoad; }, &ABattleController::March)]
			]
		], [](X_ X) { return X.Screen == EScreen::Camp; });
}

void SBattleHud::Tick(const FGeometry& Geometry, const double Now, const float DeltaSeconds)
{
	SCompoundWidget::Tick(Geometry, Now, DeltaSeconds);
	if (Owner.IsValid() && CampShown != Owner->CampRevision)
	{
		CampShown = Owner->CampRevision;
		CampBox->SetContent(CampPanel(*Owner));
	}
	ChoosePad(0);
}

void SBattleHud::Construct(const FArguments& Args)
{
	Owner = Args._Controller;
	SetVisibility(EVisibility::SelfHitTestInvisible);
	using C = const ABattleController&;
	const FCheck Always = [](C) { return true; };
	const FCheck OnBoard = [](C X) { return X.LoadError.IsEmpty() && X.IsBattle(); };
	const FCheck InBattle = [](C X) { return X.LoadError.IsEmpty() && X.IsBattle() && X.Screen != EScreen::Story && X.Screen != EScreen::Finished; };

	const TSharedRef<SWidget> Header = Panel(
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[Label(17, Gold, [](C X) { return X.Chapter.Title; }, true)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)[Label(12, Paper, [](C X) { return X.Battle().Goal.Objective.IsEmpty() ? X.Chapter.Objective : X.Battle().Goal.Objective; })]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 2)[Label(12, FLinearColor(1.f, 0.55f, 0.2f), [](C X) { return X.Battle().GoalProgress(); }, true)]
		+ SVerticalBox::Slot().AutoHeight()[Label(12, Dim, [](C X)
		{
			const FString Now = FString::Printf(TEXT("Round %d     Rewinds %d"), X.Battle().Round, X.RewindsLeft);
			return X.IsLastBattle() ? Now : Now + FString::Printf(TEXT("     Bonus camp action: win by round %d with %s"), X.Battle().RewardRounds,
				X.Battle().RewardRetreats == 0 ? TEXT("no retreats") : *FString::Printf(TEXT("at most %d retreat%s"), X.Battle().RewardRetreats, X.Battle().RewardRetreats == 1 ? TEXT("") : TEXT("s"))); // no camp follows the last battle
		})], OnBoard);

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
		})], OnBoard);

	const TSharedRef<SWidget> UnitPanel = Panel(
		SNew(SBox).WidthOverride(350.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Label(17, Gold, [](C X) { const FUnit* U = HoveredUnit(X); return U ? U->Name : FString(); }, true)]
			+ SVerticalBox::Slot().AutoHeight()[Label(12, Dim, [](C X)
			{
				const FUnit* U = HoveredUnit(X);
				return U ? FString::Printf(TEXT("%s, %s     Level %d%s"), *U->Role, *U->House, U->Level,
					U->IsHero() ? *FString::Printf(TEXT("     XP %d"), U->XP) : TEXT("")) : FString();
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
				FString S = U->Weapon.MaxRange == 0 ? U->Weapon.Name : FString::Printf(TEXT("%s: might %d, hit %d, range %d"), *U->Weapon.Name, U->Weapon.Might, U->Weapon.Hit, U->Weapon.MinRange);
				S += U->Weapon.MaxRange > U->Weapon.MinRange ? FString::Printf(TEXT("-%d"), U->Weapon.MaxRange) : FString();
				if (U->bAlly)
				{
					S += X.Battle().Goal.Type == EGoal::Escort && U->bInGoal
						? FString::Printf(TEXT("\nAlly: walks to the goal when you end the turn, if a hero is within %d tiles"), FBattle::CompanyRange)
						: FString(TEXT("\nAlly: holds this place"));
				}
				S += U->Team != ETeam::Player ? FString::Printf(TEXT("\n%s: %s"), TemperName(U->Temper), TemperText(U->Temper)) : FString();
				S += U->Trait != ETrait::None ? FString::Printf(TEXT("\n%s: %s"), TraitName(U->Trait), TraitText(U->Trait)) : FString();
				S += U->bBruised ? TEXT("\nBruised: less max HP until rested at camp") : TEXT("");
				S += U->bCarrying ? TEXT("\nCarrying a comrade: -2 move") : TEXT("");
				S += U->ResolvePhases > 0 ? TEXT("\nResolve: +2 damage") : TEXT("");
				S += U->Keen > 0 ? FString::Printf(TEXT("\nKeen: the next attack cannot miss, +%d damage"), U->Keen) : FString();
				S += U->Braced > 0 ? FString::Printf(TEXT("\nBraced: %d less damage taken"), U->Braced) : U->Braced < 0 ? FString::Printf(TEXT("\nExposed: %d more damage taken"), -U->Braced) : FString();
				S += U->bPinned ? TEXT("\nPinned: cannot walk") : TEXT("");
				if (U->Team == ETeam::Enemy && U->bLeader && U->Art.Kind != EArt::None && !U->bArtUsed)
				{
					S += FString::Printf(TEXT("\n%s%s: %s"), U->bArtReady ? TEXT("NEXT TURN, ") : TEXT(""), *U->Art.Name, *U->Art.Text);
				}
				if (U->Scroll != EScroll::None)
				{
					S += FString::Printf(TEXT("\n%s%s: %s"), ScrollName(U->Scroll), U->bScrollUsed ? TEXT(" (used)") : TEXT(""), ScrollText(U->Scroll));
				}
				if (U->Team == ETeam::Enemy && X.Battle().Units.ContainsByPredicate([](const FUnit& H) { return H.Scroll == EScroll::Wind && H.IsActive(); }))
				{
					const int32 After = X.Battle().Intent(U->Id);
					S += After == INDEX_NONE ? FString(TEXT("\nWind: it reaches nobody now")) : FString::Printf(TEXT("\nWind: it is after %s"), *X.Battle().Units[After].Name);
				}
				if (U->IsHero() && U->Art.Kind != EArt::None)
				{
					S += U->bArtUsed ? FString::Printf(TEXT("\n%s: used"), *U->Art.Name) : FString::Printf(TEXT("\n%s: %s"), *U->Art.Name, *U->Art.Text);
				}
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
			const FString Extra = TerrainNote(B.Grid.At(X.Hovered));
			S += Extra.IsEmpty() ? Extra : TEXT("\n") + Extra.TrimStart();
			return S;
		}), [InBattle](C X) { return InBattle(X) && X.Battle().Grid.Contains(X.Hovered); });

	// The forecast: whoever strikes on the left, whoever is struck on the right, and what it costs each if every blow lands.
	const auto Fighter = [](C X, bool bRight) { return &X.Battle().Units[bRight ? X.Target : X.Selected]; };
	const auto Blows = [](C X, bool bRight) { return bRight ? AimForecast(X).Defender : AimForecast(X).Attacker; };
	const auto Left = [Fighter, Blows](C X, bool bRight)
	{
		const FStrikeLine By = Blows(X, !bRight);
		return By.bCanStrike ? FMath::Max(0, Fighter(X, bRight)->HP - By.Damage * By.Strikes) : Fighter(X, bRight)->HP;
	};
	const auto Side = [&](bool bRight)
	{
		const EHorizontalAlignment To = bRight ? HAlign_Right : HAlign_Left;
		constexpr float Long = 236.f;
		const auto Bar = [&](FLinearColor Color, TFunction<int32(C)> HP)
		{
			return SNew(SBox).HeightOverride(12.f).HAlign(To)
				[
					SNew(SBox).WidthOverride_Lambda([Owner = Owner, Fighter, bRight, HP]()
					{
						const ABattleController* X = Owner.Get();
						const bool bAiming = X && X->Screen == EScreen::Aiming && X->Battle().Units.IsValidIndex(X->Selected) && X->Battle().Units.IsValidIndex(X->Target);
						return FOptionalSize(bAiming ? Long * HP(*X) / FMath::Max(1, Fighter(*X, bRight)->Stats.MaxHP) : 0.f);
					})
					[SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(Color)]
				];
		};
		return SNew(SBox).WidthOverride(Long)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(To)[Label(17, Gold, [Fighter, bRight](C X) { return Fighter(X, bRight)->Name; }, true)]
			+ SVerticalBox::Slot().AutoHeight().HAlign(To)[Label(11, Dim, [Fighter, bRight](C X) { return Fighter(X, bRight)->Role + TEXT(", ") + Fighter(X, bRight)->Weapon.Name; })]
			+ SVerticalBox::Slot().AutoHeight().HAlign(To).Padding(0, 5, 0, 1)[Label(19, Paper, [Fighter, Left, bRight](C X)
			{
				const int32 Now = Fighter(X, bRight)->HP;
				const int32 Then = Left(X, bRight);
				return Then == Now ? FString::Printf(TEXT("HP %d"), Now) : FString::Printf(TEXT("HP %d  >  %d"), Now, Then);
			}, true)]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SOverlay)
				+ SOverlay::Slot()[SNew(SBox).HeightOverride(12.f)[SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(FLinearColor(0.02f, 0.01f, 0.01f, 0.9f))]]
				+ SOverlay::Slot()[Bar(FLinearColor(0.75f, 0.16f, 0.07f), [Fighter, bRight](C X) { return Fighter(X, bRight)->HP; })]
				+ SOverlay::Slot()[Bar(FLinearColor(0.28f, 0.66f, 0.2f), [Left, bRight](C X) { return Left(X, bRight); })]
			]
		];
	};
	const TSharedRef<SVerticalBox> Numbers = SNew(SVerticalBox);
	const auto Number = [&](const TCHAR* What, TFunction<FString(const FStrikeLine&)> Value)
	{
		const auto Cell = [&](bool bRight)
		{
			return SNew(SBox).WidthOverride(150.f).HAlign(HAlign_Center)[Label(16, Paper, [Blows, Value, bRight](C X)
			{
				const FStrikeLine L = Blows(X, bRight);
				return L.bCanStrike ? Value(L) : FString(TEXT("-"));
			}, true)];
		};
		Numbers->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0, 1)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[Cell(false)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(80.f).HAlign(HAlign_Center)[Label(12, Dim, [What](C) { return FString(What); })]]
			+ SHorizontalBox::Slot().AutoWidth()[Cell(true)]
		];
	};
	Number(TEXT("Damage"), [](const FStrikeLine& L) { return L.Strikes > 1 ? FString::Printf(TEXT("%d x %d"), L.Damage, L.Strikes) : FString::FromInt(L.Damage); });
	Number(TEXT("Hit"), [](const FStrikeLine& L) { return FString::Printf(TEXT("%d%%"), L.Hit); });
	Number(TEXT("Crit"), [](const FStrikeLine& L) { return FString::Printf(TEXT("%d%%"), L.Crit); });

	const TSharedRef<SWidget> Forecast = Panel(
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[Side(false)]
			+ SHorizontalBox::Slot().AutoWidth().Padding(18, 0)[SNew(SBox).WidthOverride(4.f)]
			+ SHorizontalBox::Slot().AutoWidth()[Side(true)]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 6, 0, 0)[Numbers]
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
				Edge > 0 ? TEXT("you have the edge") : Edge < 0 ? TEXT("they have the edge") : TEXT("evenly matched")) + (AimForecast(X).bDefenderFirst ? TEXT(". They strike first!") : TEXT(""))
				+ (AimForecast(X).bSplash ? TEXT(". A hit sends them into the water!") : AimForecast(X).bSlides ? TEXT(". A hit sends them sliding") : TEXT(""));
		})]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 6, 0, 0)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Attack (Enter)"), Always, &ABattleController::Confirm)]
			+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Back (Esc)"), Always, &ABattleController::Cancel)]
		], [](C X) { return X.Screen == EScreen::Aiming; });

	const TSharedRef<SWidget> Actions =
		SNew(SHorizontalBox)
		.Visibility(ShowIf([InBattle](C X) { return InBattle(X) && X.Screen != EScreen::Aiming; })) // the forecast has its own buttons
		+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Wait (Space)"), [](C X) { return X.Screen == EScreen::Selected; }, &ABattleController::WaitHere)]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SBox).Visibility(ShowIf([](C X) { return X.Screen == EScreen::Selected && X.Battle().Units[X.Selected].Art.Kind != EArt::None; }))
			[
				Button([](C X)
				{
					return X.Screen != EScreen::Selected ? FString() : X.bArtAim ? FString(TEXT("Choose a foe in red")) : X.Battle().Units[X.Selected].Art.Name + TEXT(" (X)");
				}, [](C X) { return X.CanUseArt(); }, [](ABattleController& X) { X.UseArt(); })
			]
		]
		+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Undo move (Esc)"), [](C X) { return X.CanUndo(); }, &ABattleController::Cancel)]
		+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Rewind (R)"), [](C X) { return X.CanRewind(); }, &ABattleController::Rewind)]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6, 0)[Label(12, Paper, [](C X) { return FString(X.IsAuto() ? TEXT("Auto-battle on") : TEXT("")); })]
		+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Auto (F)"), Always, &ABattleController::ToggleAuto)]
		+ SHorizontalBox::Slot().AutoWidth()[Button([](C X) { return FString(X.bDanger ? TEXT("Hide danger (V)") : TEXT("Danger (V)")); }, Always, [](ABattleController& X) { X.ToggleDanger(); })]
		+ SHorizontalBox::Slot().AutoWidth()[Button([](C X) { return FString(X.bAskEndTurn ? TEXT("End anyway (E)") : TEXT("End turn (E)")); }, [](C X) { return X.CanEndTurn(); }, [](ABattleController& X) { X.AskEndTurn(); })]
		+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Settings (O)"), Always, &ABattleController::OpenSettings)];

	const TSharedRef<SWidget> StoryPanel = Panel(
		SNew(SBox).WidthOverride(860.f).MinDesiredHeight(110.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Label(18, Gold, [](C X) { return X.Story.Num() > 0 ? X.Story[0].Who : FString(); }, true)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 6)[Label(16, Paper, [](C X) { return X.Story.Num() > 0 ? X.Story[0].Text : FString(); }, false, 820.f)]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[Label(11, Dim, [](C X) { return FString(X.IsPad() ? TEXT("Press A to continue") : TEXT("Click to continue")); })]
		], [](C X) { return X.Screen == EScreen::Story; });

	const TSharedRef<SWidget> Result = Panel(
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Label(34, Gold, [](C X)
		{
			return FString(X.Battle().Outcome == EOutcome::Victory ? TEXT("The field is won") : TEXT("The field is lost"));
		}, true)]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 8)[Label(15, Paper, [](C X)
		{
			FString S = FString::Printf(TEXT("%s\nRounds: %d\n"), *X.Battle().GoalProgress(), X.Battle().Round);
			for (const FUnit& U : X.Battle().Units)
			{
				if (U.IsHero())
				{
					S += FString::Printf(TEXT("%s: level %d, %s\n"), *U.Name, U.Level, !U.bRetreated ? TEXT("held the field")
						: X.Battle().Outcome == EOutcome::Victory ? TEXT("retreated, and is bruised") : TEXT("retreated, and will be back"));
				}
			}
			return S + (X.Battle().Outcome != EOutcome::Victory ? TEXT("\nThe company regroups and can try again")
				: X.IsLastBattle() ? TEXT("\nThe metal is ready")
				: X.Battle().EarnedReward() ? TEXT("\nBonus earned: one more action at camp") : TEXT("\nBonus missed: two actions at camp"));
		})]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).Visibility(ShowIf([](C X) { return X.Battle().Outcome == EOutcome::Victory; }))
				[
					Button([](C X) { return FString(X.IsLastBattle() ? TEXT("Ring the bell") : TEXT("Make camp")); }, Always, [](ABattleController& X) { X.MakeCamp(); })
				]
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).Visibility(ShowIf([](C X) { return X.Battle().Outcome != EOutcome::Victory; }))[Button(TEXT("Try again"), Always, &ABattleController::Retry)]
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).Visibility(ShowIf([](C X) { return X.Battle().Outcome != EOutcome::Victory && !X.Campaign.Side.IsEmpty(); }))[Button(TEXT("Back to camp"), Always, &ABattleController::GiveUpSide)]
			]
			+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Rewind"), [](C X) { return X.CanRewind(); }, &ABattleController::Rewind)]
		], [](C X) { return X.Screen == EScreen::Finished; });

	const TSharedRef<SWidget> EndingPanel = Panel(
		SNew(SBox).WidthOverride(620.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Label(28, Gold, [](C X) { return X.Pages.Num() > 0 ? X.Pages[0].Heading : FString(); }, true)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 12)[Label(15, Paper, [](C X) { return X.Pages.Num() > 0 ? FString::Join(X.Pages[0].Lines, TEXT("\n\n")) : FString(); }, false, 610.f)]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
			[
				Button([](C X) { return FString(X.Pages.Num() > 1 ? TEXT("Next (Enter)") : X.IsPartOnly() ? TEXT("Back to camp (Enter)") : TEXT("Title screen (Enter)")); }, Always, [](ABattleController& X) { X.NextPage(); })
			]
		], [](C X) { return X.Screen == EScreen::Ending; });

	const FCheck TitleMenu = [](C X) { return !X.bAskNewGame; };
	const TSharedRef<SWidget> TitlePanel =
		SNew(SBox).WidthOverride(560.f).Visibility(ShowIf([](C X) { return X.Screen == EScreen::Title; }))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Label(64, Gold, [](C) { return FString(TEXT("Five Rings")); }, true)]
			+ SVerticalBox::Slot().AutoHeight().Padding(4, 0, 0, 26)[Label(22, Paper, [](C) { return FString(TEXT("War of the Bells")); })]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)
			[
				SNew(SBox).WidthOverride(320.f).Visibility(ShowIf([](C X) { return X.CanContinue() && !X.bAskNewGame; }))[Button(TEXT("Continue (Enter)"), Always, &ABattleController::ContinueGame)]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)
			[
				SNew(SBox).WidthOverride(320.f).Visibility(ShowIf([](C X) { return X.HasBattle() && !X.bAskNewGame; }))[Button(TEXT("Start this battle over"), Always, &ABattleController::StartOver)]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)
			[
				SNew(SBox).WidthOverride(320.f).Visibility(ShowIf(TitleMenu))
				[
					Button([](C X) { return FString(X.CanContinue() ? TEXT("New game") : TEXT("New game (Enter)")); },
						Always, [](ABattleController& X) { X.NewGame(); })
				]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[SNew(SBox).WidthOverride(320.f).Visibility(ShowIf(TitleMenu))[Button(TEXT("How to play (H)"), Always, &ABattleController::OpenGuide)]]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[SNew(SBox).WidthOverride(320.f).Visibility(ShowIf(TitleMenu))[Button(TEXT("Settings (O)"), Always, &ABattleController::OpenSettings)]]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[SNew(SBox).WidthOverride(320.f).Visibility(ShowIf(TitleMenu))[Button(TEXT("Quit"), Always, &ABattleController::QuitGame)]]
			+ SVerticalBox::Slot().AutoHeight().Padding(6, 6, 0, 0)[Label(11, Dim, [TitleMenu](C X) { return TitleMenu(X) ? FString(TEXT("Version ")) + GameVersion : FString(); })]
			+ SVerticalBox::Slot().AutoHeight().Padding(4, 12)[Label(13, Paper, [](C X) { return X.bAskNewGame ? FString() : X.TitleNote; }, false, 540.f)]
			+ SVerticalBox::Slot().AutoHeight()[DifficultyPanel()]
		];

	// A painted bust in a lower corner, looking in. Whoever has none yet leaves the corner empty.
	const auto Bust = [this](bool bRight, TFunction<FString(C)> Who)
	{
		const auto Brush = [Owner = Owner, Who]() -> const FSlateBrush*
		{
			const ABattleController* X = Owner.Get();
			return X && X->LoadError.IsEmpty() ? PortraitOf(Who(*X), X->Battle().Units) : nullptr;
		};
		const auto Alive = [Owner = Owner, Who]() -> const FSlateBrush*
		{
			const ABattleController* X = Owner.Get();
			const FString Name = X && X->LoadError.IsEmpty() ? Who(*X) : FString();
			const double Now = FSlateApplication::Get().GetCurrentTime();
			if (Name.IsEmpty())
			{
				return nullptr;
			}
			FLife Life;
			Life.Seconds = Now;
			Life.Wind = X->Wind();
			Life.bShut = X->bEyesShut || IsBlinking(Name, Now);
			Life.bSpeaks = X->Screen != EScreen::Story || X->Story.Num() == 0 || X->Story[0].Who == Name;
			return LivingOf(Name, X->Battle().Units, Life);
		};
		const auto Light = [Owner = Owner, Who]()
		{
			// In a talk both are there, and whoever listens stands in the shade.
			const ABattleController* X = Owner.Get();
			const bool bListens = X && X->Screen == EScreen::Story && X->Story.Num() > 0 && X->Story[0].Who != Who(*X);
			return bListens ? FSlateColor(FLinearColor(0.32f, 0.3f, 0.36f)) : FSlateColor(FLinearColor::White);
		};
		return SNew(SBox).WidthOverride(480.f).HeightOverride(576.f)
			.Visibility_Lambda([Brush]() { return Brush() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			[
				SNew(SOverlay)
				.RenderTransformPivot(FVector2D(0.5f, 0.5f))
				.RenderTransform_Lambda([bRight]()
				{
					// They breathe: a little down and up again.
					const float Breath = 1.5f + 1.5f * FMath::Sin(FSlateApplication::Get().GetCurrentTime() * 1.7 + (bRight ? 2. : 0.));
					return TOptional<FSlateRenderTransform>(FSlateRenderTransform(FScale2D(bRight ? -1.f : 1.f, 1.f), FVector2D(0.f, Breath)));
				})
				+ SOverlay::Slot()[SNew(SImage).Image_Lambda(Alive).ColorAndOpacity_Lambda(Light)]
			];
	};
	const TSharedRef<SWidget> Speaker = Bust(false, [](C X) { return X.Screen != EScreen::Story || X.Story.Num() == 0 ? FString() : X.Talker(false).IsEmpty() ? X.Story[0].Who : X.Talker(false); });
	const TSharedRef<SWidget> Partner = Bust(true, [](C X) { return X.Screen == EScreen::Story && X.Story.Num() > 0 ? X.Talker(true) : FString(); });
	const TSharedRef<SWidget> Striker = Bust(false, [](C X) { return X.Screen == EScreen::Aiming && X.Battle().Units.IsValidIndex(X.Selected) ? X.Battle().Units[X.Selected].Name : FString(); });
	const TSharedRef<SWidget> Struck = Bust(true, [](C X) { return X.Screen == EScreen::Aiming && X.Battle().Units.IsValidIndex(X.Target) ? X.Battle().Units[X.Target].Name : FString(); });

	ChildSlot
	[
		SNew(SOverlay)
		.Visibility(EVisibility::SelfHitTestInvisible)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom)[Speaker]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom)[Partner]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(20.f, 0.f)[Striker]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(20.f, 0.f)[Struck]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(22.f)
		[
			SNew(SVerticalBox)
			.Visibility(EVisibility::SelfHitTestInvisible)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[Header]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0, 8, 0, 0)
			[
				Panel(Label(13, FLinearColor(0.72f, 0.9f, 1.f), [](C X) { return X.Lesson(); }, false, 400.f), [](C X) { return !X.Lesson().IsEmpty(); })
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(22.f)
		[
			SNew(SVerticalBox)
			.Visibility(EVisibility::SelfHitTestInvisible)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[TollPanel]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0, 8, 0, 0)
			[
				Panel(SNew(SSmallMap).Controller(Owner), [](C X) { return X.bSmallMap && X.LoadError.IsEmpty() && X.IsBattle() && X.Screen != EScreen::Story && X.Screen != EScreen::Finished && X.Screen != EScreen::Aiming; })
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(22.f)[UnitPanel]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(22.f)[Forecast]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(22.f)[StoryPanel]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[Result]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(90.f, 0.f)[TitlePanel]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(40.f, 0.f)[EndingPanel]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Fill).Padding(22.f)[SAssignNew(CampBox, SBox).Visibility(EVisibility::SelfHitTestInvisible)]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(22.f)
		[
			SNew(SVerticalBox)
			.Visibility(EVisibility::SelfHitTestInvisible)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(4.f)[PadHelp()]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(4.f)[GroundPanel]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[Actions]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			Label(22, FLinearColor(1.f, 0.4f, 0.3f), [](C X) { return X.LoadError; }, true, 900.f)
		]
		+ SOverlay::Slot()[SettingsPanel()]
		+ SOverlay::Slot()[GuidePanel()]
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

		const TArray<FFigure>& Figures = C->GetStage()->Figures;
		for (int32 I = 0; C->Screen == EScreen::Camp && I < FMath::Min(Figures.Num(), C->Roster.Num()); ++I)
		{
			FVector2D At;
			if (ToHud(Figures[I].Root->GetComponentLocation() + C->GetStage()->Nearer(34.f), At))
			{
				Text(Layer + 1, C->Roster[I].Short + (C->Roster[I].bBruised ? TEXT(" (bruised)") : TEXT("")), At + FVector2D(0, 8), 12,
					C->Roster[I].bBruised ? FLinearColor(1.f, 0.55f, 0.45f) : Paper);
			}
		}

		for (const FGoalMark& Mark : C->Battle().GoalMarks())
		{
			FVector2D At;
			if (C->IsBattle() && !C->Battle().UnitAt(Mark.Tile) && ToHud(C->GetStage()->TileTop(Mark.Tile), At))
			{
				Text(Layer, Mark.Text, At, 11, FLinearColor(1.f, 0.7f, 0.35f));
			}
		}

		for (const FFigure& Figure : Figures)
		{
			if (!C->IsBattle())
			{
				break;
			}
			FVector2D At;
			if (!Figure.bVisible || !Figure.Root->IsVisible() || Figure.HP <= 0 || !ToHud(Figure.Root->GetComponentLocation() + C->GetStage()->Nearer(34.f), At))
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
			const int32 Id = static_cast<int32>(&Figure - Figures.GetData());
			if (C->Battle().Units.IsValidIndex(Id) && C->Battle().Units[Id].bArtReady)
			{
				Text(Layer + 1, C->Battle().Units[Id].Art.Name + TEXT("!"), At + FVector2D(0, 14), 11, FLinearColor(1.f, 0.5f, 0.15f));
			}
			else if (C->Battle().Units.IsValidIndex(Id) && C->Battle().Units[Id].bInGoal)
			{
				Text(Layer + 1, Id == C->Battle().Holder ? C->Battle().Goal.ItemName : C->Battle().Units[Id].Name, At + FVector2D(0, 14), 10, FLinearColor(1.f, 0.7f, 0.35f));
			}
		}

		for (int32 I = 0; C->IsBattle() && I < FMath::Min(Figures.Num(), C->Battle().Units.Num()); ++I)
		{
			// Each hero's face floats over them, so that they are quickly found.
			const FUnit& U = C->Battle().Units[I];
			FVector2D At;
			const FSlateBrush* Token = U.IsHero() && Figures[I].bVisible && Figures[I].Root->IsVisible() && Figures[I].HP > 0 ? TokenOf(U.Name) : nullptr;
			if (Token && ToHud(Figures[I].Root->GetComponentLocation() + FVector(0, 0, U.bMounted ? 148.f : 132.f), At))
			{
				const FVector2D Size(40, 40);
				const bool bSpent = U.bActed && C->Battle().Phase == ETeam::Player;
				FSlateDrawElement::MakeBox(Out, Layer, Geometry.ToPaintGeometry(FVector2f(Size), FSlateLayoutTransform(FVector2f(At - FVector2D(Size.X / 2, Size.Y)))), Token,
					ESlateDrawEffect::None, bSpent ? FLinearColor(0.3f, 0.3f, 0.34f) : FLinearColor::White);
			}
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

		PaintPointers(*C, Geometry, Out, Layer + 2);
		if (C->BannerTime > 0.f && C->Screen != EScreen::Story)
		{
			const FVector2D Full(Geometry.GetLocalSize());
			const float Alpha = FMath::Clamp(C->BannerTime * 2.5f, 0.f, 1.f);
			FSlateDrawElement::MakeBox(Out, Layer + 3, Geometry.ToPaintGeometry(FVector2f(Full.X, 86.f), FSlateLayoutTransform(FVector2f(0.f, Full.Y * 0.3f - 43.f))), White,
				ESlateDrawEffect::None, FLinearColor(0.03f, 0.01f, 0.012f, 0.78f * Alpha));
			Text(Layer + 4, C->Banner, FVector2D(Full.X / 2, Full.Y * 0.3f), 32, FLinearColor(Gold.R, Gold.G, Gold.B, Alpha));
		}
	}
	return PaintPad(Out, SCompoundWidget::OnPaint(Args, Geometry, Cull, Out, Layer + 5, Style, bEnabled));
}
