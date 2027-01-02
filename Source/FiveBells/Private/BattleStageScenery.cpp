// The board itself: ground, water, trees, buildings, and the table it all stands on.
#include "BattleStage.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"

using namespace FiveBells;

namespace
{
	const FColor Bark(96, 66, 42);
	const FColor Stone(140, 136, 128);
	const FColor Vermilion(190, 70, 44);

	bool IsWater(ETerrain T) { return T == ETerrain::Shallows || T == ETerrain::DeepWater; }
}

void ABattleStage::RebuildTerrain(const FGrid& Grid)
{
	if (Pieces.Num() > 0 && Shown.Width == Grid.Width && Shown.Tiles == Grid.Tiles)
	{
		return; // nothing has flooded or drained
	}
	Shown = Grid;
	for (const TPair<FName, TObjectPtr<UInstancedStaticMeshComponent>>& Group : Pieces)
	{
		Group.Value->ClearInstances();
	}
	for (int32 I = 0; I < Grid.Tiles.Num(); ++I)
	{
		BuildTile(Grid, Grid.Point(I));
	}
	BuildHouses(Grid);
	BuildLand(Grid);

	// The lacquered tray the diorama sits in, with a gilt lip.
	const float Deep = Grid.Height * 100.f;
	const float Wide = Grid.Width * 100.f;
	const FVector Middle((100.f - Deep) / 2.f, (Wide - 100.f) / 2.f, -75.f);
	Piece(Cube, FColor(56, 22, 20), Middle, FVector(Deep + 70.f, Wide + 70.f, 40.f), FRotator::ZeroRotator, ESkin::Satin);
	for (const float Side : { -1.f, 1.f })
	{
		Piece(Cube, FColor(56, 22, 20), Middle + FVector(Side * (Deep / 2 + 24), 0, 32), FVector(20, Wide + 70, 50), FRotator::ZeroRotator, ESkin::Satin);
		Piece(Cube, FColor(56, 22, 20), Middle + FVector(0, Side * (Wide / 2 + 24), 32), FVector(Deep + 70, 20, 50), FRotator::ZeroRotator, ESkin::Satin);
		Piece(Cube, FColor(214, 170, 70), Middle + FVector(Side * (Deep / 2 + 24), 0, 58), FVector(8, Wide + 60, 3));
		Piece(Cube, FColor(214, 170, 70), Middle + FVector(0, Side * (Wide / 2 + 24), 58), FVector(Deep + 60, 8, 3));
	}

	// A table of broad planks under it, dark enough to leave the light to the board.
	constexpr float Plank = 420.f;
	for (int32 I = -14; I <= 14; ++I)
	{
		const FColor Walnut = I % 3 == 0 ? FColor(74, 46, 32) : I % 2 == 0 ? FColor(84, 52, 35) : FColor(66, 41, 29);
		Piece(Cube, Walnut, FVector(Middle.X + I * Plank, Middle.Y, -115.f), FVector(Plank - 5.f, 14000.f, 40.f), FRotator::ZeroRotator, ESkin::Timber);
	}
	Piece(Cube, FColor(18, 11, 9), FVector(Middle.X, Middle.Y, -122.f), FVector(13000.f, 14000.f, 40.f), FRotator::ZeroRotator, ESkin::Timber);
}

void ABattleStage::BuildTile(const FGrid& Grid, FIntPoint P)
{
	const ETerrain T = Grid.At(P);
	const FVector Top = TileTop(P);
	const int32 Index = Grid.Index(P);
	const bool bWet = IsWater(T);
	if (T == ETerrain::Bridge)
	{
		Piece(Cube, FColor(140, 92, 54), FVector(Top.X, Top.Y, 1.f), FVector(98, 100, 10)); // the deck, over whatever runs beneath
	}

	const auto At = [&Grid](FIntPoint Q) { return Grid.Contains(Q) ? Grid.At(Q) : ETerrain::Plain; };
	// Small fixed offsets per tile keep the scenery from lining up like wallpaper.
	const FRandomStream Vary(Index * 7919 + 13);
	const auto Somewhere = [&Vary, &Top](float Spread) { return Top + FVector(Vary.FRandRange(-Spread, Spread), Vary.FRandRange(-Spread, Spread), 0); };

	// Near a corner of the tile, clear of whoever stands in the middle.
	const auto Corner = [&Vary, &Top]()
	{
		const auto Edge = [&Vary]() { return (Vary.FRand() < 0.5f ? -1.f : 1.f) * Vary.FRandRange(34.f, 42.f); };
		const float X = Edge();
		return Top + FVector(X, Edge(), 0);
	};

	// Stones along the bank, where land meets water.
	if (!bWet && T != ETerrain::Bridge && T != ETerrain::Wall)
	{
		for (const FIntPoint& Step : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) })
		{
			if (!IsWater(At(P + Step)))
			{
				continue;
			}
			const FVector Out(-Step.Y, Step.X, 0);
			const FVector Along(Step.X, Step.Y, 0);
			for (int32 I = 0; I < 4; ++I)
			{
				if (Vary.FRand() < 0.45f)
				{
					continue;
				}
				const float Size = Vary.FRandRange(7.f, 17.f);
				Piece(Sphere, I % 2 ? Stone : FColor(118, 116, 108), Top + Out * Vary.FRandRange(43.f, 50.f) + Along * (I * 25.f - 37.f + Vary.FRandRange(-6.f, 6.f)) - FVector(0, 0, 7), FVector(Size, Size * 1.2f, Size * 0.8f));
			}
		}
	}

	const FRotator Back(0.f, 90.f * FMath::RoundToInt32(YawGoal / 90.f), 0.f); // things that stand in a tile stand on the side away from the camera

	const auto Tuft = [&](const FVector& Foot, FColor Color)
	{
		for (int32 I = 0; I < 3; ++I)
		{
			const FRotator Lean(Vary.FRandRange(-16.f, 16.f), Vary.FRandRange(0.f, 360.f), Vary.FRandRange(-16.f, 16.f));
			Piece(Cone, Color, Foot + FVector(I * 4 - 4, (I % 2) * 5 - 2, 6), FVector(4, 4, Vary.FRandRange(11.f, 18.f)), Lean);
		}
	};

	switch (T)
	{
	case ETerrain::Forest:
		for (int32 Tree = 0; Tree < 3; ++Tree)
		{
			const FVector Foot = Top + FRotator(0.f, Tree * 120.f + Vary.FRandRange(-25.f, 25.f), 0.f).Vector() * 32.f;
			const float Tall = Vary.FRandRange(52.f, 78.f);
			if (Vary.FRand() < 0.3f)
			{
				// A maple that has turned.
				static const FColor Autumn[] = { FColor(196, 78, 38), FColor(214, 122, 40), FColor(178, 52, 40) };
				const FColor Leaves = Autumn[Vary.RandRange(0, 2)];
				Piece(Cylinder, Bark, Foot + FVector(0, 0, 16), FVector(7, 7, 34), FRotator(Vary.FRandRange(-5.f, 5.f), 0, Vary.FRandRange(-5.f, 5.f)));
				for (int32 I = 0; I < 7; ++I)
				{
					// A crown of many clumps, the upper ones in the light.
					const float K = 0.78f + 0.04f * I;
					const FVector Out = FRotator(0.f, I * 137.f, 0.f).Vector() * (I == 6 ? 0.f : Vary.FRandRange(8.f, 14.f));
					const float Size = Vary.FRandRange(17.f, 25.f);
					Piece(Sphere, FColor(uint8(Leaves.R * K), uint8(Leaves.G * K), uint8(Leaves.B * K)), Foot + Out + FVector(0, 0, 32 + I * 3.2f), FVector(Size, Size, Size * 0.78f));
				}
				continue;
			}
			// A pine: skirts of needles, each a little askew, lighter towards the top.
			Piece(Cylinder, Bark, Foot + FVector(0, 0, 9), FVector(8, 8, 20));
			constexpr int32 Skirts = 6;
			for (int32 I = 0; I < Skirts; ++I)
			{
				const float K = static_cast<float>(I) / (Skirts - 1);
				const float Wide = FMath::Lerp(46.f, 13.f, K) * Vary.FRandRange(0.92f, 1.08f);
				const FColor Needles(uint8(34 + 30 * K), uint8(66 + 42 * K), uint8(44 + 14 * K));
				const FVector Off(Vary.FRandRange(-2.f, 2.f), Vary.FRandRange(-2.f, 2.f), 14 + Tall * (0.14f + 0.78f * K));
				Piece(Cone, Needles, Foot + Off, FVector(Wide, Wide * Vary.FRandRange(0.9f, 1.1f), Tall * 0.34f), FRotator(Vary.FRandRange(-5.f, 5.f), Vary.FRandRange(0.f, 360.f), Vary.FRandRange(-5.f, 5.f)));
			}
		}
		for (int32 I = 0; I < 3; ++I)
		{
			// Undergrowth: low bushes and ferns.
			const FVector Foot = Corner();
			const float Size = Vary.FRandRange(10.f, 18.f);
			Piece(Sphere, I % 2 ? FColor(70, 96, 48) : FColor(54, 82, 46), Foot + FVector(0, 0, Size * 0.2f), FVector(Size, Size * 1.25f, Size * 0.8f));
			Tuft(Foot + FVector(4, -5, 0), FColor(92, 126, 60));
		}
		break;

	case ETerrain::Hill:
		Piece(Sphere, FColor(160, 152, 108), Top + FVector(26, -24, 0), FVector(34, 30, 22));
		Piece(Sphere, Stone, Top + FVector(-30, 28, 0), FVector(22, 26, 18));
		Piece(Sphere, FColor(118, 116, 108), Top + FVector(-22, 38, 0), FVector(12, 14, 12));
		Tuft(Corner(), FColor(150, 140, 74));
		break;

	case ETerrain::Road:
		for (int32 I = 0; I < 3; ++I)
		{
			const float Size = Vary.FRandRange(4.f, 9.f);
			Piece(Sphere, FColor(158, 138, 106), Somewhere(42.f), FVector(Size, Size * 1.3f, Size * 0.4f));
		}
		break;

	case ETerrain::Bridge:
	{
		for (int32 I = -2; I <= 2; ++I)
		{
			Piece(Cube, FColor(108, 68, 40), Top + FVector(0, I * 20.f + 10.f, 0.4f), FVector(92, 2, 1)); // gaps between boards
		}
		for (const float Side : { -44.f, 44.f })
		{
			Piece(Cube, Vermilion, Top + FVector(Side, 0, 24), FVector(5, 100, 5));
			Piece(Cube, Vermilion, Top + FVector(Side, 0, 13), FVector(4, 100, 3));
			for (const float End : { -44.f, 44.f })
			{
				Piece(Cylinder, Vermilion, Top + FVector(Side, End, 14), FVector(8, 8, 32));
				Piece(Sphere, FColor(214, 170, 70), Top + FVector(Side, End, 32), FVector(9, 9, 10));
			}
		}
		break;
	}

	case ETerrain::Shallows:
		if (Vary.FRand() < 0.35f)
		{
			// Reeds
			const FVector Foot = Somewhere(34.f);
			for (int32 I = 0; I < 5; ++I)
			{
				Piece(Cylinder, FColor(120, 136, 66), Foot + FVector(I * 4 - 8, (I % 3) * 5 - 5, 13), FVector(2, 2, Vary.FRandRange(26.f, 40.f)), FRotator(Vary.FRandRange(-9.f, 9.f), 0, Vary.FRandRange(-9.f, 9.f)));
			}
		}
		else if (Vary.FRand() < 0.25f)
		{
			const FVector Pad = Somewhere(30.f) + FVector(0, 0, 0.6f);
			Piece(Cylinder, FColor(74, 122, 62), Pad, FVector(20, 20, 1.2f));
			Piece(Cylinder, FColor(86, 134, 66), Pad + FVector(14, 12, 0), FVector(14, 14, 1.2f));
			Piece(Sphere, FColor(236, 176, 190), Pad + FVector(2, 2, 3), FVector(8, 8, 7));
		}
		break;

	case ETerrain::DeepWater:
		break;

	case ETerrain::Shrine:
		// A roadside lantern house at the back of the tile, leaving room to stand.
		for (int32 I = 0; I < 9; ++I)
		{
			Piece(Cube, I % 2 ? FColor(178, 168, 150) : FColor(206, 198, 180), Top + FVector((I / 3 - 1) * 32.f, (I % 3 - 1) * 32.f, 0.5f), FVector(30, 30, 2)); // paving
		}
		Piece(Cylinder, Stone, Top + Back.RotateVector(FVector(34, 0, 4)), FVector(30, 30, 8));
		Piece(Cylinder, Stone, Top + Back.RotateVector(FVector(34, 0, 20)), FVector(14, 14, 34));
		Piece(Cube, Stone, Top + Back.RotateVector(FVector(34, 0, 38)), FVector(28, 28, 4));
		Piece(Cube, FColor(255, 214, 130), Top + Back.RotateVector(FVector(34, 0, 49)), FVector(20, 20, 18));
		Piece(Cone, Bark, Top + Back.RotateVector(FVector(34, 0, 68)), FVector(50, 50, 20));
		Piece(Sphere, FColor(214, 170, 70), Top + Back.RotateVector(FVector(34, 0, 79)), FVector(7, 7, 8));
		break;

	case ETerrain::Grave:
		Piece(Cube, FColor(118, 116, 108), Top + Back.RotateVector(FVector(32, -18, 2)), FVector(18, 26, 5), Back);
		Piece(Cube, Stone, Top + Back.RotateVector(FVector(32, -18, 17)), FVector(10, 18, 32), Back + FRotator(0, 8, 0));
		Piece(Cube, FColor(118, 116, 108), Top + Back.RotateVector(FVector(32, 18, 2)), FVector(18, 24, 5), Back);
		Piece(Cube, Stone, Top + Back.RotateVector(FVector(32, 18, 12)), FVector(10, 16, 24), Back + FRotator(0, -10, 6));
		Piece(Sphere, FColor(88, 108, 66), Top + Back.RotateVector(FVector(28, -18, 30)), FVector(8, 14, 6), Back); // moss
		Tuft(Corner(), FColor(110, 116, 72));
		break;

	case ETerrain::Reeds:
		// Thick at the edges and thin in the middle, so that whoever hides there can still be found.
		for (int32 I = 0; I < 46; ++I)
		{
			const FVector Foot = Top + FVector(Vary.FRandRange(-49.f, 49.f), Vary.FRandRange(-49.f, 49.f), 0);
			const bool bMiddle = FVector::Dist2D(Foot, Top) < 27.f;
			const float Tall = bMiddle ? Vary.FRandRange(10.f, 18.f) : Vary.FRandRange(30.f, 54.f);
			const FRotator Lean(Vary.FRandRange(-9.f, 9.f), 0, Vary.FRandRange(-9.f, 9.f));
			Piece(Cone, I % 3 == 0 ? FColor(168, 158, 84) : I % 3 == 1 ? FColor(126, 142, 66) : FColor(146, 152, 76), Foot + FVector(0, 0, Tall / 2), FVector(4.5f, 4.5f, Tall), Lean);
			if (!bMiddle && I % 4 == 0)
			{
				Piece(Cylinder, FColor(104, 66, 38), Foot + Lean.RotateVector(FVector(0, 0, Tall / 2)) + FVector(0, 0, Tall / 2), FVector(4.5f, 4.5f, 11), Lean);
			}
		}
		break;

	case ETerrain::Ice:
		Piece(Cube, FColor(176, 212, 226), Top - FVector(0, 0, 4), FVector(100, 100, 8), FRotator::ZeroRotator, ESkin::Satin);
		for (int32 I = 0; I < 3; ++I) // cracks
		{
			Piece(Cube, FColor(226, 242, 248), Somewhere(30.f) + FVector(0, 0, 0.1f), FVector(Vary.FRandRange(18.f, 44.f), 1.2f, 0.5f), FRotator(0, Vary.FRandRange(0.f, 180.f), 0), ESkin::Satin);
		}
		for (const FIntPoint& Step : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) })
		{
			if (At(P + Step) != ETerrain::Ice)
			{
				for (int32 I = 0; I < 5; ++I) // snow along the shore
				{
					const FVector Out(-Step.Y, Step.X, 0), Along(Step.X, Step.Y, 0);
					const float Long = Vary.FRandRange(30.f, 52.f), Across = Vary.FRandRange(12.f, 26.f);
					Piece(Sphere, FColor(222, 230, 236), Top + Out * Vary.FRandRange(43.f, 49.f) + Along * (I * 22.f - 44.f) - FVector(0, 0, 1), FVector(FMath::Abs(Out.X) * Across + FMath::Abs(Along.X) * Long, FMath::Abs(Out.Y) * Across + FMath::Abs(Along.Y) * Long, 5));
				}
			}
		}
		break;

	case ETerrain::Tower:
	{
		// A platform of planks on four legs, with a rail and a small roof at the back.
		const FColor Beam(104, 70, 46);
		const float High = Top.Z;
		const auto Lay = [&](FColor Color, FVector Place, FVector Size) { Piece(Cube, Color, Top + Back.RotateVector(Place), Size, Back); };
		for (int32 I = 0; I < 5; ++I)
		{
			Lay(I % 2 ? FColor(158, 114, 74) : FColor(146, 102, 64), FVector(0, I * 18.4f - 36.8f, -2.5f), FVector(92, 17.6f, 5));
		}
		for (const float X : { -40.f, 40.f })
		{
			for (const float Y : { -40.f, 40.f })
			{
				Lay(Beam, FVector(X, Y, X > 0 ? 7.f - High / 2 : -High / 2), FVector(7, 7, X > 0 ? High + 14 : High));
			}
			Lay(Beam, FVector(X, 0, -High * 0.45f), FVector(4, 80, 5));
		}
		for (const float Y : { -40.f, 40.f })
		{
			Lay(Beam, FVector(0, Y, -High * 0.45f), FVector(80, 4, 5));
		}
		Lay(Beam, FVector(40, 0, 13), FVector(4, 84, 4));
		for (const float Y : { -9.f, 9.f })
		{
			Lay(Beam, FVector(-47, Y, 1 - High / 2), FVector(3, 3, High + 2)); // the ladder
		}
		for (float Z = 8.f; Z < High; Z += 10.f)
		{
			Lay(Beam, FVector(-47, 0, Z - High), FVector(3, 18, 2));
		}
		break;
	}

	case ETerrain::Wall:
		break; // BuildHouses raises whole buildings

	default:
	{
		const FColor Blades = Vary.FRand() < 0.5f ? FColor(104, 142, 62) : FColor(132, 158, 72);
		for (int32 I = Vary.RandRange(1, 4); I > 0; --I)
		{
			Tuft(Somewhere(47.f), I % 2 ? Blades : FColor(86, 116, 54));
		}
		if (Vary.FRand() < 0.22f)
		{
			static const FColor Petals[] = { FColor(238, 226, 236), FColor(232, 190, 80), FColor(196, 120, 176) };
			const FColor Petal = Petals[Vary.RandRange(0, 2)];
			const FVector Patch = Corner();
			for (int32 I = 0; I < 5; ++I)
			{
				const FVector Stem = Patch + FVector(Vary.FRandRange(-8.f, 8.f), Vary.FRandRange(-8.f, 8.f), 0);
				Piece(Cylinder, FColor(92, 126, 60), Stem + FVector(0, 0, 4), FVector(1.4f, 1.4f, 8));
				Piece(Sphere, Petal, Stem + FVector(0, 0, 9), FVector(5, 5, 4));
			}
		}
		break;
	}
	}
}
