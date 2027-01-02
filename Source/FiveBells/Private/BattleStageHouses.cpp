// Houses. The map only says where nobody can walk, so the buildings are found first: blocks of wall tiles, each raised as one house under one roof.
// Long thin rows are garden walls.
#include "BattleStage.h"

#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

using namespace FiveBells;

namespace
{
	enum class EHouse : uint8 { Farm, Shop, Temple, Great, GardenWall };

	struct FBlock
	{
		FIntPoint From, To; // both inside
		EHouse Kind = EHouse::Farm;
		int32 Wide() const { return To.X - From.X + 1; }
		int32 Deep() const { return To.Y - From.Y + 1; }
	};

	struct FLook
	{
		FColor Roof, Ridge, Post, Plaster, Plank;
		float Eave, Rise; // where the roof begins, and how high it goes for each unit of half its depth
		float Hip;        // 0 a gable, 1 a roof that slopes to all four sides
		float Lift;       // of the corners
		bool bTiles;
	};
	const FLook HouseLooks[] = {
		{ FColor(178, 146, 90), FColor(132, 104, 62), FColor(92, 66, 44), FColor(196, 174, 136), FColor(120, 88, 58), 50.f, 0.70f, 0.85f, 0.f, false }, // thatch over clay
		{ FColor(74, 80, 96), FColor(96, 102, 118), FColor(78, 52, 38), FColor(222, 212, 192), FColor(112, 76, 50), 56.f, 0.52f, 0.f, 3.f, true },     // tiles over plaster
		{ FColor(58, 86, 82), FColor(84, 116, 108), FColor(176, 54, 40), FColor(236, 228, 210), FColor(122, 48, 38), 60.f, 0.60f, 0.8f, 15.f, true },  // copper green on vermilion
		{ FColor(54, 58, 74), FColor(80, 84, 102), FColor(52, 38, 34), FColor(232, 224, 208), FColor(74, 52, 42), 62.f, 0.50f, 0.55f, 8.f, true },     // charcoal and white
	};

	TArray<FBlock> FindBlocks(const FGrid& Grid)
	{
		TArray<FBlock> Out;
		TArray<bool> Taken;
		Taken.Init(false, Grid.Tiles.Num());
		const auto Free = [&](int32 X, int32 Y) { return Grid.Contains(FIntPoint(X, Y)) && Grid.At(FIntPoint(X, Y)) == ETerrain::Wall && !Taken[Grid.Index(FIntPoint(X, Y))]; };
		for (;;)
		{
			// The largest block that is left, and the squarer of two that are as large.
			FBlock Best;
			float Worth = 0.f;
			for (int32 I = 0; I < Grid.Tiles.Num(); ++I)
			{
				const FIntPoint P = Grid.Point(I);
				int32 Wide = MAX_int32;
				for (int32 Y = P.Y; Free(P.X, Y); ++Y)
				{
					int32 Row = 0;
					while (Row < Wide && Row < 7 && Free(P.X + Row, Y))
					{
						++Row;
					}
					Wide = Row;
					const int32 Deep = Y - P.Y + 1;
					if (Deep > 7)
					{
						break;
					}
					const float Area = Wide * Deep + 0.5f * FMath::Min(Wide, Deep);
					if (Area > Worth)
					{
						Worth = Area;
						Best.From = P;
						Best.To = FIntPoint(P.X + Wide - 1, Y);
					}
				}
			}
			if (Worth <= 0.f)
			{
				return Out;
			}
			for (int32 Y = Best.From.Y; Y <= Best.To.Y; ++Y)
			{
				for (int32 X = Best.From.X; X <= Best.To.X; ++X)
				{
					Taken[Grid.Index(FIntPoint(X, Y))] = true;
				}
			}
			Out.Add(Best);
		}
	}

	void ChooseKinds(const FGrid& Grid, TArray<FBlock>& Blocks)
	{
		for (FBlock& B : Blocks)
		{
			const int32 Thin = FMath::Min(B.Wide(), B.Deep()), Long = FMath::Max(B.Wide(), B.Deep());
			const FRandomStream Dice(B.From.X * 131 + B.From.Y * 977 + Grid.Width);
			bool bShrine = false;
			for (int32 Y = B.From.Y - 2; Y <= B.To.Y + 2; ++Y)
			{
				for (int32 X = B.From.X - 2; X <= B.To.X + 2; ++X)
				{
					bShrine |= Grid.Contains(FIntPoint(X, Y)) && Grid.At(FIntPoint(X, Y)) == ETerrain::Shrine;
				}
			}
			const bool bEdge = B.To.X == 0 || B.To.Y == 0 || B.From.X == Grid.Width - 1 || B.From.Y == Grid.Height - 1;
			B.Kind = Thin == 1 && (Long >= 5 || (bEdge && Long >= 3)) ? EHouse::GardenWall
				: bShrine && Long >= 2 ? EHouse::Temple
				: Thin >= 2 && (Thin * Long >= 6 || Dice.FRand() < 0.45f) ? EHouse::Great
				: Dice.FRand() < 0.5f ? EHouse::Shop : EHouse::Farm;
		}
	}
}

void ABattleStage::BuildHouses(const FGrid& Grid)
{
	TArray<FBlock> Blocks = FindBlocks(Grid);
	ChooseKinds(Grid, Blocks);
	const bool bRoofs = Roofs.IsEmpty(); // walls never move, so roofs are made once. The small pieces are laid again with the ground
	const auto IsWall = [&Grid](FIntPoint P) { return Grid.Contains(P) && Grid.At(P) == ETerrain::Wall; };
	for (const FBlock& B : Blocks)
	{
		const FVector Middle((-B.From.Y - B.To.Y) * 50.f, (B.From.X + B.To.X) * 50.f, 0.f);
		const float Deep = B.Deep() * 100.f, Wide = B.Wide() * 100.f;
		const FRandomStream Dice(B.From.X * 37 + B.From.Y * 1009 + 5);
		if (B.Kind == EHouse::GardenWall)
		{
			// White plaster on a stone foot, under a little roof of its own.
			const bool bAlong = B.Wide() >= B.Deep();
			const float Long = bAlong ? Wide : Deep;
			const auto Lay = [&](FColor Color, float Across, float Height, float Z, float Length) { Piece(Cube, Color, Middle + FVector(0, 0, Z), bAlong ? FVector(Across, Length, Height) : FVector(Length, Across, Height)); };
			Lay(FColor(126, 122, 114), 46.f, 12.f, 6.f, Long);
			Lay(FColor(226, 218, 200), 34.f, 44.f, 32.f, Long);
			Lay(FColor(96, 66, 48), 37.f, 4.f, 46.f, Long);
			Lay(FColor(62, 68, 82), 62.f, 5.f, 56.f, Long + 6.f);
			Lay(FColor(74, 80, 96), 42.f, 5.f, 61.f, Long + 6.f);
			Lay(FColor(92, 98, 114), 14.f, 8.f, 66.f, Long + 8.f);
			for (float At = -Long / 2; At <= Long / 2 + 1.f; At += 100.f)
			{
				Piece(Cube, FColor(96, 66, 48), Middle + (bAlong ? FVector(0, At, 32) : FVector(At, 0, 32)), FVector(39, 39, 46));
			}
			continue;
		}

		const FLook& Look = HouseLooks[static_cast<int32>(B.Kind)];
		// The front is the long side that is seen, or whichever other side is open.
		const auto Open = [&](FIntPoint Step)
		{
			int32 Count = 0;
			for (int32 Y = B.From.Y; Y <= B.To.Y; ++Y)
			{
				for (int32 X = B.From.X; X <= B.To.X; ++X)
				{
					const FIntPoint Next = FIntPoint(X, Y) + Step;
					const bool bOut = Next.X < B.From.X || Next.X > B.To.X || Next.Y < B.From.Y || Next.Y > B.To.Y;
					Count += bOut && Grid.Contains(Next) && !IsWall(Next) ? 1 : 0;
				}
			}
			return Count;
		};
		const FIntPoint Steps[] = { FIntPoint(0, 1), FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, -1) };
		int32 Front = 0, Most = -1;
		for (int32 I = 0; I < 4; ++I)
		{
			const int32 Here = Open(Steps[I]) * 4 + (I == 0 ? 6 : 0);
			if (Here > Most)
			{
				Most = Here;
				Front = I;
			}
		}

		constexpr float Inset = 5.f, Porch = 17.f; // the porch is cut out of the house, so that nobody trips over it on the next tile
		const FVector Ahead(-Steps[Front].Y, Steps[Front].X, 0);
		const FVector Body = FVector(Deep, Wide, 0) - FVector(Inset * 2, Inset * 2, 0) - FVector(FMath::Abs(Ahead.X), FMath::Abs(Ahead.Y), 0) * (Porch - Inset);
		const FVector Centre = Middle - Ahead * (Porch - Inset) / 2;
		const float Foot = 9.f, High = Look.Eave - Foot;
		Piece(Cube, FColor(122, 118, 110), Middle + FVector(0, 0, 3), FVector(Deep - 2, Wide - 2, 8));
		Piece(Cube, Look.Plaster, Centre + FVector(0, 0, Foot + High / 2), FVector(Body.X, Body.Y, High + 4));
		Piece(Cube, Look.Plank, Centre + FVector(0, 0, Foot + High * 0.18f), FVector(Body.X + 2, Body.Y + 2, High * 0.36f)); // boards below, plaster above

		for (int32 I = 0; I < 4; ++I)
		{
			const FVector Out(-Steps[I].Y, Steps[I].X, 0), Along(Steps[I].X, Steps[I].Y, 0);
			const float Length = FMath::Abs(Along.X) > 0.5f ? Body.X : Body.Y;
			const FVector Side = Centre + Out * (FMath::Abs(Out.X) > 0.5f ? Body.X : Body.Y) / 2;
			const FRotator Turn(0.f, Out.Rotation().Yaw, 0.f);
			const int32 Bays = FMath::Max(1, FMath::RoundToInt32(Length / 100.f));
			const float Bay = Length / Bays;
			for (int32 J = 0; J <= Bays; ++J)
			{
				const bool bCorner = J == 0 || J == Bays;
				Piece(Cube, Look.Post, Side + Along * (J * Bay - Length / 2) + FVector(0, 0, Foot + High / 2), FVector(bCorner ? 9 : 6, bCorner ? 9 : 6, High + 2), Turn);
			}
			Piece(Cube, Look.Post, Side + FVector(0, 0, Look.Eave - 3), FVector(6, Length, 6), Turn);
			if (!Grid.Contains(B.From + Steps[I]) && !Grid.Contains(B.To + Steps[I]))
			{
				continue; // the edge of the board: nobody sees it
			}
			const int32 Door = I == Front ? Bays / 2 : INDEX_NONE;
			for (int32 J = 0; J < Bays; ++J)
			{
				const FVector Here = Side + Along * ((J + 0.5f) * Bay - Length / 2);
				if (J == Door)
				{
					Piece(Cube, FColor(38, 28, 26), Here + FVector(0, 0, Foot + High * 0.43f), FVector(3, 44, High * 0.86f), Turn);
					if (B.Kind == EHouse::Shop)
					{
						// Cloth over the door, and a board with the trade on it.
						const FColor Cloth = Dice.FRand() < 0.5f ? FColor(48, 72, 120) : FColor(150, 52, 46);
						for (const float Half : { -11.5f, 11.5f })
						{
							Piece(Cube, Cloth, Here + Out * 3.f + Along * Half + FVector(0, 0, Foot + High * 0.66f), FVector(1.5f, 21, High * 0.36f), Turn);
						}
						Piece(Cube, FColor(206, 176, 126), Here + Out * 9.f + Along * 38.f + FVector(0, 0, Foot + High * 0.62f), FVector(13, 3, High * 0.5f), Turn);
					}
					else
					{
						// Two sliding doors, one of them open.
						Piece(Cube, FColor(228, 214, 184), Here + Out * 2.f + Along * 12.f + FVector(0, 0, Foot + High * 0.43f), FVector(3, 22, High * 0.84f), Turn);
						for (const float Bar : { 0.25f, 0.5f, 0.75f })
						{
							Piece(Cube, Look.Post, Here + Out * 3.6f + Along * 12.f + FVector(0, 0, Foot + High * 0.86f * Bar), FVector(1.5f, 22, 1.6f), Turn);
						}
					}
					continue;
				}
				if (Dice.FRand() < (I == Front ? 0.95f : 0.6f))
				{
					// Paper behind a lattice. Some of it is lit.
					const float Wide_ = B.Kind == EHouse::Farm ? 30.f : 46.f, Tall = High * (B.Kind == EHouse::Farm ? 0.34f : 0.46f);
					const FVector Pane = Here + FVector(0, 0, Foot + High * 0.66f);
					Piece(Cube, Dice.FRand() < 0.6f ? FColor(255, 214, 130) : FColor(224, 214, 190), Pane, FVector(3, Wide_, Tall), Turn);
					for (float Bar = -Wide_ / 2; Bar <= Wide_ / 2 + 0.5f; Bar += Wide_ / 4)
					{
						Piece(Cube, Look.Post, Pane + Out * 1.2f + Along * Bar, FVector(2.4f, 1.8f, Tall + 2), Turn);
					}
					for (const float Bar : { -0.5f, 0.f, 0.5f })
					{
						Piece(Cube, Look.Post, Pane + Out * 1.2f + FVector(0, 0, Tall * Bar), FVector(2.4f, Wide_ + 2, 1.8f), Turn);
					}
				}
			}
			if (I == Front)
			{
				// The porch: boards, posts at its lip, a rail on a great house, and a lantern beside the door.
				Piece(Cube, FColor(150, 108, 70), Side + Out * (Porch / 2 - 1) + FVector(0, 0, Foot - 1), FVector(Porch - 1, Length, 5), Turn);
				for (int32 J = 0; J <= Bays; ++J)
				{
					Piece(Cylinder, Look.Post, Side + Out * (Porch - 4) + Along * ((J * Bay - Length / 2) * 0.98f) + FVector(0, 0, Foot + High / 2), FVector(5, 5, High));
				}
				if (B.Kind == EHouse::Great || B.Kind == EHouse::Temple)
				{
					for (int32 J = 0; J < Bays; ++J)
					{
						if (J != Door)
						{
							Piece(Cube, Look.Post, Side + Out * (Porch - 4) + Along * ((J + 0.5f) * Bay - Length / 2) + FVector(0, 0, Foot + 13), FVector(3, Bay, 3), Turn);
						}
					}
				}
				const FVector Lamp = Side + Out * (Porch - 5) + Along * ((Door + 0.5f) * Bay - Length / 2 - 27.f) + FVector(0, 0, Look.Eave - 15);
				Piece(Sphere, B.Kind == EHouse::Temple ? FColor(255, 120, 30) : FColor(255, 206, 110), Lamp, FVector(11, 11, 15));
				Piece(Cylinder, FColor(40, 28, 24), Lamp + FVector(0, 0, 8), FVector(6, 6, 2));
				Piece(Cylinder, FColor(40, 28, 24), Lamp - FVector(0, 0, 8), FVector(6, 6, 2));
			}
		}

		// The roof, in a frame of its own: U along the ridge, V down the slopes.
		const bool bAcross = Wide >= Deep;
		const FVector U = bAcross ? FVector(0, 1, 0) : FVector(1, 0, 0), V = bAcross ? FVector(1, 0, 0) : FVector(0, 1, 0);
		const float Over = B.Kind == EHouse::Farm ? 11.f : 9.f;
		const float HalfU = FMath::Max(Wide, Deep) / 2 + Over, HalfV = FMath::Min(Wide, Deep) / 2 + Over;
		const float Rise = FMath::Min(HalfV * Look.Rise, 62.f);
		const float RidgeU = FMath::Max(HalfU - HalfV * Look.Hip - 1.f, HalfU * 0.12f);
		if (bRoofs)
		{
			TArray<FVector> Points, Normals;
			TArray<int32> Triangles;
			const auto Slope = [&](bool bEnd, float Way)
			{
				const float Base = bEnd ? HalfV : HalfU;
				const int32 Across = FMath::Max(8, FMath::RoundToInt32(Base * 2 / (Look.bTiles ? 3.6f : 12.f)));
				constexpr int32 Up = 6;
				const int32 First = Points.Num();
				for (int32 J = 0; J <= Up; ++J)
				{
					const float T = static_cast<float>(J) / Up;
					for (int32 I = 0; I <= Across; ++I)
					{
						const float S = 2.f * I / Across - 1.f;
						const float Edge = FMath::Lerp(HalfU, RidgeU, T);
						const float AtU = bEnd ? Way * Edge : S * Edge;
						const float AtV = bEnd ? S * HalfV * (1 - T) : Way * HalfV * (1 - T);
						// It sags a little between eave and ridge, the corners turn up, and tiles lie in rows.
						float Z = Look.Eave + Rise * FMath::Pow(T, 1.25f) + Look.Lift * FMath::Pow(FMath::Abs(S), 5.f) * FMath::Square(1 - T);
						Z += Look.bTiles ? 3.2f * FMath::Abs(FMath::Sin((bEnd ? AtV : AtU) * PI / 18.f)) + (J % 2 ? 0.f : 0.9f) : 1.2f * FMath::Sin(AtU * 0.31f + AtV * 0.53f);
						Points.Add(Middle + U * AtU + V * AtV + FVector(0, 0, Z));
					}
				}
				const bool bTurn = (bEnd ? 1.f : -1.f) * Way * (bAcross ? 1.f : -1.f) > 0.f;
				for (int32 J = 0; J < Up; ++J)
				{
					for (int32 I = 0; I < Across; ++I)
					{
						const int32 A = First + J * (Across + 1) + I, C = A + Across + 1;
						bTurn ? Triangles.Append({ A, A + 1, C, A + 1, C + 1, C }) : Triangles.Append({ A, C, A + 1, A + 1, C, C + 1 });
					}
				}
			};
			Slope(false, 1.f);
			Slope(false, -1.f);
			Slope(true, 1.f);
			Slope(true, -1.f);
			Normals.Init(FVector::ZeroVector, Points.Num());
			for (int32 I = 0; I < Triangles.Num(); I += 3)
			{
				FVector N = FVector::CrossProduct(Points[Triangles[I + 2]] - Points[Triangles[I]], Points[Triangles[I + 1]] - Points[Triangles[I]]);
				if (N.Z < 0)
				{
					Swap(Triangles[I + 1], Triangles[I + 2]); // every slope is seen from above
					N = -N;
				}
				for (int32 J = 0; J < 3; ++J)
				{
					Normals[Triangles[I + J]] += N;
				}
			}
			for (FVector& N : Normals)
			{
				N = N.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
			}
			UProceduralMeshComponent* Roof = NewObject<UProceduralMeshComponent>(this);
			Roof->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Roof->bCastShadowAsTwoSided = true;
			Roof->SetupAttachment(RootComponent);
			Roof->RegisterComponent();
			Roof->CreateMeshSection(0, Points, Triangles, Normals, {}, {}, {}, false);
			Roof->SetMaterial(0, Paint(Look.Roof, ESkin::Ground));
			Roofs.Add(Roof);
		}

		// Under the eaves, and along the ridge.
		const auto Beam = [&](FColor Color, float AtU, float AtV, float Z, float LongU, float LongV, float Tall)
		{
			Piece(Cube, Color, Middle + U * AtU + V * AtV + FVector(0, 0, Z), bAcross ? FVector(LongV, LongU, Tall) : FVector(LongU, LongV, Tall));
		};
		const float Thick = Look.bTiles ? 5.f : 9.f;
		Beam(Look.bTiles ? Look.Post : Look.Ridge, 0, 0, Look.Eave - Thick / 2 + 1, HalfU * 2 - 4, HalfV * 2 - 4, Thick);
		const float Top = Look.Eave + Rise;
		Beam(Look.Ridge, 0, 0, Top + 2, RidgeU * 2 + 4, Look.bTiles ? 9 : 15, Look.bTiles ? 8 : 7);
		if (Look.bTiles)
		{
			Beam(Look.Roof, 0, 0, Top + 7, RidgeU * 2, 5, 4);
			for (const float End : { -1.f, 1.f })
			{
				Beam(B.Kind == EHouse::Shop ? Look.Ridge : FColor(214, 170, 70), End * (RidgeU + 2), 0, Top + 7, 7, 11, 15); // the end tiles, gilt on a great roof
			}
		}
		else
		{
			for (float At = -RidgeU + 8; At <= RidgeU - 7; At += FMath::Max(16.f, RidgeU / 3))
			{
				Beam(FColor(110, 82, 50), At, 0, Top + 4, 5, 24, 5); // logs that hold the thatch down
			}
		}
		if (B.Kind == EHouse::Shop || B.Kind == EHouse::Farm)
		{
			// Something that belongs to somebody: barrels, or a stack of wood.
			const FVector Spot = Middle + Ahead * ((FMath::Abs(Ahead.X) > 0.5f ? Deep : Wide) / 2 - 7) + FVector(FMath::Abs(Ahead.Y), FMath::Abs(Ahead.X), 0) * ((FMath::Abs(Ahead.X) > 0.5f ? Wide : Deep) / 2 - 20);
			if (B.Kind == EHouse::Shop)
			{
				Piece(Cylinder, FColor(146, 100, 60), Spot + FVector(0, 0, Foot + 9), FVector(15, 15, 19));
				Piece(Cylinder, FColor(70, 72, 80), Spot + FVector(0, 0, Foot + 12), FVector(16, 16, 2));
			}
			else
			{
				for (int32 I = 0; I < 5; ++I)
				{
					Piece(Cylinder, I % 2 ? FColor(132, 92, 58) : FColor(112, 78, 50), Spot + FVector(0, 0, Foot + 4 + (I / 3) * 7.f) + FVector(FMath::Abs(Ahead.Y), FMath::Abs(Ahead.X), 0) * ((I % 3) * 8.f - 8.f + (I / 3) * 4.f), FVector(7.5f, 7.5f, 15), FRotationMatrix::MakeFromZ(Ahead).Rotator());
				}
			}
		}
	}
}
