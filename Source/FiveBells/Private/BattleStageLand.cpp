// The ground itself: one piece of land for the whole board, with slopes and banks, and the water that lies in it.
#include "BattleStage.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

using namespace FiveBells;

namespace
{
	constexpr int32 LandSteps = 8;      // of the ground, along one tile
	constexpr float LandRim = 12.f;     // how far the land runs on under the lip of the tray
	constexpr float LandBottom = -62.f;

	float HeightOf(ETerrain T)
	{
		switch (T)
		{
		case ETerrain::Hill:      return 34.f;
		case ETerrain::Shallows:  return -26.f;
		case ETerrain::DeepWater: return -40.f;
		case ETerrain::Bridge:    return -30.f;
		default:                  return 0.f;
		}
	}

	/** Height of the land at a place on the board, in tiles. Flat in the middle of every tile, where somebody may stand. */
	float HeightAt(const FGrid& Grid, FVector2D At)
	{
		// The borders wander a little, so that no bank or slope is a straight line.
		const FVector2D Bend(FMath::PerlinNoise2D(At * 1.3 + FVector2D(7.1, 3.7)), FMath::PerlinNoise2D(At * 1.3 + FVector2D(31.9, 18.3)));
		const FVector2D P = At + Bend * 0.16;
		const int32 X = FMath::FloorToInt32(P.X);
		const int32 Y = FMath::FloorToInt32(P.Y);
		const auto Of = [&Grid](int32 I, int32 J) { return HeightOf(Grid.At(FIntPoint(FMath::Clamp(I, 0, Grid.Width - 1), FMath::Clamp(J, 0, Grid.Height - 1)))); };
		const float U = FMath::SmoothStep(0.36f, 0.64f, static_cast<float>(P.X - X));
		const float V = FMath::SmoothStep(0.36f, 0.64f, static_cast<float>(P.Y - Y));
		const float Flat = FMath::Lerp(FMath::Lerp(Of(X, Y), Of(X + 1, Y), U), FMath::Lerp(Of(X, Y + 1), Of(X + 1, Y + 1), U), V);
		// Slight swells, kept below the marks that lie on the tiles.
		return Flat - 0.7f + 0.7f * FMath::PerlinNoise2D(At * 2.3);
	}
}

void ABattleStage::BuildLand(const FGrid& Grid)
{
	if (!TileMap || TileMap->GetSizeX() != Grid.Width || TileMap->GetSizeY() != Grid.Height)
	{
		TileMap = UTexture2D::CreateTransient(Grid.Width, Grid.Height, PF_B8G8R8A8);
		TileMap->SRGB = false;
		TileMap->Filter = TF_Nearest;
	}
	FTexture2DMipMap& Mip = TileMap->GetPlatformData()->Mips[0];
	FColor* Texels = static_cast<FColor*>(Mip.BulkData.Lock(LOCK_READ_WRITE));
	for (int32 I = 0; I < Grid.Tiles.Num(); ++I)
	{
		const uint8 Kind = static_cast<uint8>(Grid.Tiles[I]);
		Texels[I] = FColor(Kind, Kind, Kind, 255);
	}
	Mip.BulkData.Unlock();
	TileMap->UpdateResource();

	if (!Land)
	{
		Land = NewObject<UProceduralMeshComponent>(this);
		Land->SetupAttachment(RootComponent);
		Land->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Land->RegisterComponent();
		LandSkin = UMaterialInstanceDynamic::Create(GroundMaterial, this);

		Water = NewObject<UStaticMeshComponent>(this);
		Water->SetStaticMesh(Plane);
		Water->SetMaterial(0, UMaterialInstanceDynamic::Create(WaterMaterial, this));
		Water->SetCastShadow(false);
		Water->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Water->SetupAttachment(RootComponent);
		Water->RegisterComponent();
	}
	LandSkin->SetTextureParameterValue(TEXT("Map"), TileMap);
	CastChecked<UMaterialInstanceDynamic>(Water->GetMaterial(0))->SetTextureParameterValue(TEXT("Map"), TileMap);

	const float Deep = Grid.Height * 100.f;
	const float Wide = Grid.Width * 100.f;
	const int32 Columns = Grid.Width * LandSteps + 1;
	const int32 Rows = Grid.Height * LandSteps + 1;
	const auto Place = [&](int32 C, int32 R)
	{
		// East is +Y and south is -X. The outermost points run on under the lip.
		const float East = -50.f + C * 100.f / LandSteps + (C == 0 ? -LandRim : C == Columns - 1 ? LandRim : 0.f);
		const float South = -50.f + R * 100.f / LandSteps + (R == 0 ? -LandRim : R == Rows - 1 ? LandRim : 0.f);
		return FVector(-South, East, HeightAt(Grid, FVector2D(East, South) / 100.0));
	};

	TArray<FVector> Points, Normals;
	TArray<int32> Triangles;
	Points.Reserve(Columns * Rows + 4 * (Columns + Rows));
	for (int32 R = 0; R < Rows; ++R)
	{
		for (int32 C = 0; C < Columns; ++C)
		{
			Points.Add(Place(C, R));
		}
	}
	for (int32 R = 0; R < Rows; ++R)
	{
		for (int32 C = 0; C < Columns; ++C)
		{
			const auto At = [&](int32 I, int32 J) { return Points[FMath::Clamp(J, 0, Rows - 1) * Columns + FMath::Clamp(I, 0, Columns - 1)]; };
			const FVector Normal = FVector::CrossProduct(At(C, R - 1) - At(C, R + 1), At(C + 1, R) - At(C - 1, R)).GetSafeNormal();
			Normals.Add(Normal.Z < 0 ? -Normal : Normal);
		}
	}
	const auto Quad = [&Triangles](int32 A, int32 B, int32 C, int32 D)
	{
		Triangles.Append({ A, B, C, A, C, D });
	};
	for (int32 R = 0; R + 1 < Rows; ++R)
	{
		for (int32 C = 0; C + 1 < Columns; ++C)
		{
			const int32 A = R * Columns + C;
			Quad(A, A + Columns, A + Columns + 1, A + 1);
		}
	}
	// Sides, down to the tray.
	const auto Side = [&](int32 From, int32 Step, int32 Count, const FVector& Out, bool bFlip)
	{
		const int32 First = Points.Num();
		for (int32 I = 0; I < Count; ++I)
		{
			const FVector P = Points[From + I * Step];
			Points.Append({ P, FVector(P.X, P.Y, LandBottom) });
			Normals.Append({ Out, Out });
		}
		for (int32 I = 0; I + 1 < Count; ++I)
		{
			const int32 A = First + 2 * I;
			bFlip ? Quad(A, A + 2, A + 3, A + 1) : Quad(A, A + 1, A + 3, A + 2);
		}
	};
	Side(0, 1, Columns, FVector(1, 0, 0), true);
	Side((Rows - 1) * Columns, 1, Columns, FVector(-1, 0, 0), false);
	Side(0, Columns, Rows, FVector(0, -1, 0), false);
	Side(Columns - 1, Columns, Rows, FVector(0, 1, 0), true);

	Land->CreateMeshSection(0, Points, Triangles, Normals, TArray<FVector2D>(), TArray<FColor>(), TArray<FProcMeshTangent>(), false);
	Land->SetMaterial(0, LandSkin);

	const bool bWet = Grid.Tiles.ContainsByPredicate([](ETerrain T) { return T == ETerrain::Shallows || T == ETerrain::DeepWater || T == ETerrain::Bridge; });
	Water->SetVisibility(bWet);
	Water->SetRelativeTransform(FTransform(FRotator::ZeroRotator, FVector((100.f - Deep) / 2.f, (Wide - 100.f) / 2.f, -12.f), FVector((Deep + 2 * LandRim) / 100.f, (Wide + 2 * LandRim) / 100.f, 1.f)));
}
