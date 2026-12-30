#include "TollPointer.h"

#include "BattleController.h"
#include "BattleFeel.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

using namespace FiveBells;

void PaintTollPointers(const ABattleController& C, const FGeometry& Geometry, FSlateWindowElementList& Out, int32 Layer)
{
	const FTollEvent* Next = C.Battle().NextToll();
	const bool bPlaying = C.Screen == EScreen::Choosing || C.Screen == EScreen::Selected || C.Screen == EScreen::Watching;
	if (!C.GetStage() || !C.IsBattle() || !bPlaying || !Next || C.GetStage()->TollShown > 0.f)
	{
		return;
	}
	const FVector2D Screen(Geometry.GetLocalSize());
	const float Scale = Geometry.GetAccumulatedLayoutTransform().GetScale();
	const FMargin Edge(70.f, 170.f, 70.f, 150.f); // clear of the panels
	for (const TArray<FIntPoint>& Place : TollPlaces(C.GetStage()->TollTiles))
	{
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
			continue;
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
		const FVector2D Point = Tip + Way * (18.f + Beat);
		const FVector2D Back = Point - Way * 22.f;
		const TArray<FVector2f> Arrow = { FVector2f(Back + Side * 18.f), FVector2f(Point), FVector2f(Back - Side * 18.f) };
		FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), Arrow, ESlateDrawEffect::None, FLinearColor(0, 0, 0, 0.8f), true, 11.f);
		FSlateDrawElement::MakeLines(Out, Layer + 1, Geometry.ToPaintGeometry(), Arrow, ESlateDrawEffect::None, FLinearColor(0.6f, 0.25f, 1.f), true, 6.f);

		const FString Text = FString::Printf(TEXT("%s (%s)"), TollName(Next->Effect), C.IsPad() ? TEXT("View") : TEXT("T"));
		const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Bold", 13, FFontOutlineSettings(1, FLinearColor::Black));
		const FVector2D Box(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, Font));
		FVector2D Corner = Tip - Way * 34.f - Box / 2;
		Corner.X = FMath::Clamp(Corner.X, 24.0, FMath::Max(24.0, Screen.X - Box.X - 24.0));
		FSlateDrawElement::MakeText(Out, Layer + 1, Geometry.ToPaintGeometry(FVector2f(Box), FSlateLayoutTransform(FVector2f(Corner))), Text, Font, ESlateDrawEffect::None, FLinearColor(0.9f, 0.76f, 1.f));
	}
}
