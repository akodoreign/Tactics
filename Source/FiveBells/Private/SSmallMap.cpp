#include "SSmallMap.h"

#include "BattleController.h"
#include "BattleStage.h"
#include "Styling/CoreStyle.h"

using namespace FiveBells;

namespace
{
	FLinearColor GroundColor(ETerrain T)
	{
		switch (T)
		{
		case ETerrain::Road:      return FLinearColor(0.30f, 0.19f, 0.10f);
		case ETerrain::Bridge:    return FLinearColor(0.34f, 0.10f, 0.05f);
		case ETerrain::Forest:    return FLinearColor(0.02f, 0.10f, 0.03f);
		case ETerrain::Hill:      return FLinearColor(0.28f, 0.24f, 0.09f);
		case ETerrain::Shallows:  return FLinearColor(0.05f, 0.30f, 0.32f);
		case ETerrain::DeepWater: return FLinearColor(0.01f, 0.06f, 0.18f);
		case ETerrain::Shrine:    return FLinearColor(0.50f, 0.40f, 0.20f);
		case ETerrain::Grave:     return FLinearColor(0.16f, 0.16f, 0.17f);
		case ETerrain::Wall:      return FLinearColor(0.03f, 0.03f, 0.035f);
		case ETerrain::Reeds:     return FLinearColor(0.20f, 0.24f, 0.05f);
		case ETerrain::Ice:       return FLinearColor(0.50f, 0.66f, 0.74f);
		case ETerrain::Tower:     return FLinearColor(0.36f, 0.20f, 0.08f);
		default:                  return FLinearColor(0.08f, 0.17f, 0.04f);
		}
	}
}

void SSmallMap::Construct(const FArguments& Args)
{
	Owner = Args._Controller;
}

float SSmallMap::TileSide() const
{
	const FGrid* Grid = Owner.IsValid() && Owner->IsBattle() ? &Owner->Battle().Grid : nullptr;
	return Grid && Grid->Width > 0 && Grid->Height > 0 ? FMath::Min3(190.f / Grid->Width, 130.f / Grid->Height, 12.f) : 0.f;
}

FVector2D SSmallMap::ComputeDesiredSize(float) const
{
	const float Side = TileSide();
	return Side > 0.f ? FVector2D(Owner->Battle().Grid.Width * Side, Owner->Battle().Grid.Height * Side) : FVector2D::ZeroVector;
}

FReply SSmallMap::Look(const FGeometry& Geometry, const FPointerEvent& Event)
{
	const float Side = TileSide();
	if (Side <= 0.f || !Owner->GetStage())
	{
		return FReply::Unhandled();
	}
	const FVector2D At = FVector2D(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition())) / Side;
	const FGrid& Grid = Owner->Battle().Grid;
	Owner->LookAtTile(FIntPoint(FMath::Clamp(FMath::FloorToInt32(At.X), 0, Grid.Width - 1), FMath::Clamp(FMath::FloorToInt32(At.Y), 0, Grid.Height - 1)));
	return FReply::Handled();
}

FReply SSmallMap::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	return Event.GetEffectingButton() == EKeys::LeftMouseButton ? Look(Geometry, Event) : FReply::Unhandled();
}

FReply SSmallMap::OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
	return Event.IsMouseButtonDown(EKeys::LeftMouseButton) ? Look(Geometry, Event) : FReply::Unhandled();
}

int32 SSmallMap::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const
{
	const float Side = TileSide();
	if (Side <= 0.f || !Owner->GetStage())
	{
		return Layer;
	}
	const FBattle& B = Owner->Battle();
	const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
	const auto Box = [&](int32 On, FVector2f Corner, float Size, FLinearColor Color)
	{
		FSlateDrawElement::MakeBox(Out, On, Geometry.ToPaintGeometry(FVector2f(Size, Size), FSlateLayoutTransform(Corner)), White, ESlateDrawEffect::None, Color);
	};
	for (int32 I = 0; I < B.Grid.Tiles.Num(); ++I)
	{
		const FIntPoint P = B.Grid.Point(I);
		Box(Layer, FVector2f(P.X * Side, P.Y * Side), Side - 0.5f, GroundColor(B.Grid.Tiles[I]));
	}
	const auto Frame = [&](FIntPoint P, FLinearColor Color)
	{
		const float L = P.X * Side + 0.5f, T = P.Y * Side + 0.5f, S = Side - 1.5f;
		FSlateDrawElement::MakeLines(Out, Layer + 1, Geometry.ToPaintGeometry(), TArray<FVector2f>{ { L, T }, { L + S, T }, { L + S, T + S }, { L, T + S }, { L, T } }, ESlateDrawEffect::None, Color, true, 1.6f);
	};
	if (const FTollEvent* Next = B.NextToll())
	{
		for (const FIntPoint& P : Next->Tiles)
		{
			Frame(P, FLinearColor(0.55f, 0.2f, 1.f));
		}
	}
	for (const FGoalMark& Mark : B.GoalMarks())
	{
		if (!Mark.bDone)
		{
			Frame(Mark.Tile, FLinearColor(1.f, 0.45f, 0.05f));
		}
	}
	for (const FUnit& U : B.Units)
	{
		if (U.IsActive())
		{
			const FVector2f Corner(U.Pos.X * Side + Side * 0.16f, U.Pos.Y * Side + Side * 0.16f);
			const FLinearColor Color = U.bAlly ? FLinearColor(0.05f, 0.75f, 0.6f) : U.Team == ETeam::Player ? FLinearColor(0.12f, 0.35f, 1.f) : U.Team == ETeam::Enemy ? FLinearColor(0.95f, 0.06f, 0.04f) : FLinearColor(0.55f, 0.25f, 0.85f);
			const bool bSpent = U.bActed && U.Team == ETeam::Player && B.Phase == ETeam::Player;
			Box(Layer + 2, Corner - FVector2f(0.8f, 0.8f), Side * 0.68f + 1.6f, U.bLeader && U.Team == ETeam::Enemy ? FLinearColor(1.f, 0.8f, 0.3f) : FLinearColor(0.f, 0.f, 0.f, 0.8f));
			Box(Layer + 3, Corner, Side * 0.68f, FLinearColor(Color.R, Color.G, Color.B) * (bSpent ? 0.35f : 1.f) + FLinearColor(0.f, 0.f, 0.f, 1.f));
		}
	}

	// What the camera sees, as far as the ground goes.
	int32 Wide = 0, High = 0;
	Owner->GetViewportSize(Wide, High);
	TArray<FVector2f> Seen;
	const FVector Origin = Owner->GetStage()->TileTop(FIntPoint(0, 0));
	for (const FVector2D& Corner : { FVector2D(0, 0), FVector2D(1, 0), FVector2D(1, 1), FVector2D(0, 1), FVector2D(0, 0) })
	{
		FVector From, Way;
		if (!Owner->DeprojectScreenPositionToWorld(Corner.X * Wide, Corner.Y * High, From, Way) || Way.Z > -0.05)
		{
			return Layer + 3;
		}
		const FVector Hit = From - Way * (From.Z / Way.Z) - Origin;
		const FVector2D Tile(Hit.Y / 100.0 + 0.5, -Hit.X / 100.0 + 0.5); // rows run south, along -X
		Seen.Add(FVector2f(FMath::Clamp(Tile.X, 0.0, double(B.Grid.Width)) * Side, FMath::Clamp(Tile.Y, 0.0, double(B.Grid.Height)) * Side));
	}
	FSlateDrawElement::MakeLines(Out, Layer + 4, Geometry.ToPaintGeometry(), Seen, ESlateDrawEffect::None, FLinearColor(1.f, 0.9f, 0.65f, 0.85f), true, 1.4f);
	return Layer + 4;
}
