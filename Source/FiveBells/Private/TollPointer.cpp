#include "TollPointer.h"

#include "BattleController.h"
#include "BattleFeel.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

using namespace FiveBells;

namespace
{
	/** One arrow with a label, if none of the tiles is in view. */
	void Point(const ABattleController& C, const FGeometry& Geometry, FSlateWindowElementList& Out, int32 Layer, const TArray<FIntPoint>& Place, const FString& Text, FLinearColor Color, FLinearColor Ink, const FMargin& Edge)
	{
		const FVector2D Screen(Geometry.GetLocalSize());
		const float Scale = Geometry.GetAccumulatedLayoutTransform().GetScale();
		bool bSeen = false;
		FVector Middle = FVector::ZeroVector;
		for (const FIntPoint& P : Place)
		{
			const FVector Top = C.GetStage()->TileTop(P);
			Middle += Top / Place.Num();
			for (const float Height : { 0.f, 95.f }) // the tile, or the flag on it
			{
				FVector2D At;
				bSeen |= C.ProjectWorldLocationToScreen(Top + FVector(0, 0, Height), At, true) && At.X > 30.f * Scale && At.Y > 30.f * Scale && At.X < (Screen.X - 30.f) * Scale && At.Y < (Screen.Y - 30.f) * Scale;
			}
		}
		if (bSeen)
		{
			return;
		}
		FVector2D At;
		if (C.ProjectWorldLocationToScreen(Middle, At, true))
		{
			At /= Scale;
		}
		else
		{
			At = Screen / 2 + FVector2D(0, 1e5); // behind the camera, which always looks north
		}
		const FVector2D Tip = EdgeTowards(At, Screen, Edge);
		const FVector2D Way = (At - Tip).GetSafeNormal();
		const FVector2D Side(-Way.Y, Way.X);
		const float Beat = 4.f * FMath::Sin(FPlatformTime::Seconds() * 5.0);
		const FVector2D Nose = Tip + Way * (18.f + Beat);
		const FVector2D Back = Nose - Way * 22.f;
		const TArray<FVector2f> Arrow = { FVector2f(Back + Side * 18.f), FVector2f(Nose), FVector2f(Back - Side * 18.f) };
		FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), Arrow, ESlateDrawEffect::None, FLinearColor(0, 0, 0, 0.8f), true, 11.f);
		FSlateDrawElement::MakeLines(Out, Layer + 1, Geometry.ToPaintGeometry(), Arrow, ESlateDrawEffect::None, Color, true, 6.f);

		const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Bold", 13, FFontOutlineSettings(1, FLinearColor::Black));
		const FVector2D Box(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, Font));
		FVector2D Corner = Tip - Way * (22.0 + FMath::Abs(Way.X) * Box.X / 2 + FMath::Abs(Way.Y) * Box.Y / 2) - Box / 2; // a wide label starts further back
		Corner.X = FMath::Clamp(Corner.X, 24.0, FMath::Max(24.0, Screen.X - Box.X - 24.0));
		FSlateDrawElement::MakeText(Out, Layer + 1, Geometry.ToPaintGeometry(FVector2f(Box), FSlateLayoutTransform(FVector2f(Corner))), Text, Font, ESlateDrawEffect::None, Ink);
	}
}

void PaintPointers(const ABattleController& C, const FGeometry& Geometry, FSlateWindowElementList& Out, int32 Layer)
{
	const bool bPlaying = C.Screen == EScreen::Choosing || C.Screen == EScreen::Selected || C.Screen == EScreen::Watching;
	if (!C.GetStage() || !C.IsBattle() || !bPlaying || C.GetStage()->TollShown > 0.f)
	{
		return;
	}
	if (const FTollEvent* Next = C.Battle().NextToll())
	{
		const FString Text = FString::Printf(TEXT("%s (%s)"), TollName(Next->Effect), C.IsPad() ? TEXT("View") : TEXT("T"));
		for (const TArray<FIntPoint>& Place : TollPlaces(C.GetStage()->TollTiles))
		{
			Point(C, Geometry, Out, Layer, Place, Text, FLinearColor(0.6f, 0.25f, 1.f), FLinearColor(0.9f, 0.76f, 1.f), FMargin(70.f, 170.f, C.bSmallMap ? 290.f : 70.f, 150.f)); // clear of the panels
		}
	}
	for (const FGoalPlace& Place : GoalPlaces(C.Battle().GoalMarks()))
	{
		// A little further in, so that the two kinds never cover each other.
		const FString Text = FString::Printf(TEXT("%s (%s)"), *Place.Name, C.IsPad() ? TEXT("LT") : TEXT("G"));
		Point(C, Geometry, Out, Layer, Place.Tiles, Text, FLinearColor(1.f, 0.42f, 0.04f), FLinearColor(1.f, 0.8f, 0.5f), FMargin(150.f, 235.f, 150.f, 215.f));
	}
}
