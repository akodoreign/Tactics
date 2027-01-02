// What a blow leaves in the air: the arc of a blade, the streak of a spear, an arrow or a light on its way, and a flash. And the hour of the day.
#include "BattleStage.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

using namespace FiveBells;

namespace
{
	constexpr float SweepTime = 0.24f;
	constexpr float FlashTime = 0.35f;

	struct FHour
	{
		const TCHAR* Name;
		FRotator Sun;
		float Bright;
		FLinearColor Tint;
		float Sky;
		FLinearColor Haze;
		bool bLamps; // dark enough for shrines and lanterns to light the ground
	};
	const FHour Hours[] = {
		{ TEXT(""), FRotator(-42.f, 48.f, 0.f), 3.6f, FLinearColor(1.f, 0.88f, 0.72f), 2.6f, FLinearColor(0.34f, 0.2f, 0.13f), false },       // late afternoon
		{ TEXT("dawn"), FRotator(-27.f, 66.f, 0.f), 3.3f, FLinearColor(1.f, 0.80f, 0.70f), 2.7f, FLinearColor(0.36f, 0.24f, 0.24f), false },
		{ TEXT("noon"), FRotator(-62.f, 38.f, 0.f), 3.9f, FLinearColor(1.f, 0.96f, 0.88f), 2.9f, FLinearColor(0.26f, 0.26f, 0.24f), false },
		{ TEXT("dusk"), FRotator(-30.f, 40.f, 0.f), 3.9f, FLinearColor(1.f, 0.66f, 0.44f), 3.1f, FLinearColor(0.34f, 0.14f, 0.10f), true },
		{ TEXT("night"), FRotator(-50.f, 52.f, 0.f), 2.3f, FLinearColor(0.56f, 0.70f, 1.f), 2.3f, FLinearColor(0.05f, 0.08f, 0.16f), true },
	};
}

void ABattleStage::SetHour(const FString& Name)
{
	const FHour* Found = &Hours[0];
	for (const FHour& Each : Hours)
	{
		Found = Name == Each.Name ? &Each : Found;
	}
	Sun->SetRelativeRotation(Found->Sun);
	Bright = MoodBright = HourBright = Found->Bright;
	Tint = MoodTint = HourTint = Found->Tint;
	Sun->SetIntensity(Bright);
	Sun->SetLightColor(Tint);
	Sky->SetIntensity(Found->Sky);
	Haze->SetFogInscatteringColor(Found->Haze);
	bLamps = Found->bLamps;
}

void ABattleStage::LightLamps(const FBattle& Battle)
{
	if (!bLamps)
	{
		return;
	}
	int32 Left = 8; // enough for the eye, and few enough for the computer
	for (const FUnit& U : Battle.Units)
	{
		if (Left > 0 && U.Move == 0 && U.Role == TEXT("Shrine lantern"))
		{
			Glow(TileTop(U.Pos) + FVector(-50, 0, 150), 3200.f, 560.f);
			--Left;
		}
	}
	for (int32 I = 0; I < Battle.Grid.Tiles.Num() && Left > 0; ++I)
	{
		if (Battle.Grid.Tiles[I] == ETerrain::Shrine)
		{
			Glow(TileTop(Battle.Grid.Point(I)) + FVector(-10, 0, 215), 2600.f, 520.f);
			--Left;
		}
	}
	// Light falls out of houses, on the side that is seen.
	for (int32 I = 0; I < Battle.Grid.Tiles.Num() && Left > 0; ++I)
	{
		const FIntPoint P = Battle.Grid.Point(I), Below = P + FIntPoint(0, 1);
		const bool bFront = Battle.Grid.Tiles[I] == ETerrain::Wall && Battle.Grid.Contains(Below) && Battle.Grid.At(Below) != ETerrain::Wall;
		if (bFront && (P.X * 7 + P.Y * 13) % 5 == 0)
		{
			Glow(TileTop(Below) + FVector(25, 0, 55), 2200.f, 300.f);
			--Left;
		}
	}
}

void ABattleStage::BuildEffects()
{
	// A crescent, thick in the middle and pointed at both ends, standing on edge.
	Sweep = NewObject<UProceduralMeshComponent>(this);
	Sweep->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sweep->SetCastShadow(false);
	Sweep->SetupAttachment(RootComponent);
	Sweep->RegisterComponent();
	TArray<FVector> Points;
	TArray<int32> Triangles;
	constexpr int32 Steps = 24;
	for (int32 I = 0; I <= Steps; ++I)
	{
		const float K = static_cast<float>(I) / Steps;
		const float Turn = FMath::DegreesToRadians(FMath::Lerp(-70.f, 80.f, K));
		const float Wide = FMath::Sin(K * PI) * 9.f + 0.05f;
		const FVector Out(FMath::Cos(Turn), 0.f, FMath::Sin(Turn));
		Points.Append({ Out * (50.f - Wide), Out * 50.f });
		if (I < Steps)
		{
			const int32 A = I * 2;
			Triangles.Append({ A, A + 1, A + 2, A + 2, A + 1, A + 3, A, A + 2, A + 1, A + 2, A + 3, A + 1 }); // both sides
		}
	}
	Sweep->CreateMeshSection(0, Points, Triangles, {}, {}, {}, {}, false);
	Sweep->SetVisibility(false);

	const auto Thing = [this](UStaticMesh* Mesh, FColor Color, USceneComponent* Parent, const FVector& At, const FVector& Size, const FRotator& Turn)
	{
		UStaticMeshComponent* Made = NewObject<UStaticMeshComponent>(this);
		Made->SetStaticMesh(Mesh);
		Made->SetMaterial(0, Paint(Color, SkinOf(Color, ESkin::Satin)));
		Made->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Made->SetupAttachment(Parent);
		Made->SetRelativeTransform(FTransform(Turn, At, Size / 100.f));
		Made->RegisterComponent();
		return Made;
	};
	Arrow = NewObject<USceneComponent>(this);
	Arrow->SetupAttachment(RootComponent);
	Arrow->RegisterComponent();
	Thing(Cylinder, FColor(110, 76, 48), Arrow, FVector::ZeroVector, FVector(3.4f, 3.4f, 54), FRotator(90, 0, 0));
	Thing(Cone, FColor(188, 194, 204), Arrow, FVector(31, 0, 0), FVector(8, 8, 15), FRotator(-90, 0, 0));
	Thing(Cube, FColor(244, 236, 216), Arrow, FVector(-23, 0, 0), FVector(15, 1.5f, 11), FRotator::ZeroRotator);
	Thing(Cube, FColor(244, 236, 216), Arrow, FVector(-23, 0, 0), FVector(15, 11, 1.5f), FRotator::ZeroRotator);
	Arrow->SetVisibility(false, true);

	Spell = Thing(Sphere, FColor(255, 214, 90), RootComponent, FVector::ZeroVector, FVector(17), FRotator::ZeroRotator);
	Spell->SetCastShadow(false);
	Spell->SetVisibility(false);

	Flash = NewObject<UPointLightComponent>(this);
	Flash->SetMobility(EComponentMobility::Movable);
	Flash->SetupAttachment(RootComponent);
	Flash->SetIntensityUnits(ELightUnits::Unitless);
	Flash->SetIntensity(0.f);
	Flash->SetAttenuationRadius(420.f);
	Flash->SetCastShadows(false);
	Flash->RegisterComponent();
}

void ABattleStage::ShowBlow(int32 From, int32 To, float T, bool bCrit)
{
	if (!Sweep)
	{
		BuildEffects();
	}
	// 1 and 6 chop, 2 thrusts, 3 shoots, 4 throws a light, 5 punches. See figure.py.
	const int32 Kind = Figures[From].Blow;
	const FVector Start = Figures[From].Home, End = Figures[To].Home;
	const FVector Way = (End - Start).GetSafeNormal2D();
	const float Along = (T - 0.30f) / (BlowLands - 0.30f);
	const bool bOnWay = Along > 0.f && Along < 1.f;
	Arrow->SetVisibility(Kind == 3 && bOnWay, true);
	Spell->SetVisibility(Kind == 4 && bOnWay);
	if (bOnWay)
	{
		const FVector Hand(0, 0, Figures[From].bMounted ? 92.f : 68.f);
		const float Arch = FMath::Sin(Along * PI) * FVector::Dist(Start, End) * 0.10f;
		const FVector Now = FMath::Lerp(Start + Hand + Way * 25.f, End + FVector(0, 0, 58), Along) + FVector(0, 0, Arch);
		const FVector Ahead = (End - Start).GetSafeNormal() + FVector(0, 0, FMath::Cos(Along * PI) * 0.3f);
		Arrow->SetRelativeLocationAndRotation(Now, Ahead.Rotation());
		Spell->SetRelativeLocation(Now);
		if (Kind == 4)
		{
			Shine(Now, FLinearColor(1.f, 0.72f, 0.32f), 2600.f);
		}
	}
	if (bCrit && T >= BlowLands)
	{
		Sweep->SetMaterial(0, Paint(FColor(255, 214, 90), ESkin::Glow));
	}
}

void ABattleStage::LandEffect(int32 From, int32 To, bool bHit, bool bCrit)
{
	if (!Sweep)
	{
		BuildEffects();
	}
	const int32 Kind = Figures[From].Blow;
	const FVector Start = Figures[From].Home, End = Figures[To].Home;
	const float Towards = (End - Start).Rotation().Yaw;
	if (Kind == 1 || Kind == 6 || Kind == 2)
	{
		Sweep->SetMaterial(0, Paint(bCrit ? FColor(255, 214, 90) : FColor(244, 248, 255), ESkin::Glow));
		// A chop comes down in an arc before the foe. A thrust is the same crescent, drawn out into a streak.
		const bool bThrust = Kind == 2;
		SweepAt = FMath::Lerp(Start, End, bThrust ? 0.62f : 0.52f) + FVector(0, 0, bThrust ? 62.f : 52.f);
		SweepTurn = bThrust ? FRotator(0.f, Towards, 0.f) : FRotator(0.f, Towards + 18.f, 24.f);
		SweepSize = bThrust ? FVector(1.5f, 1.f, 0.10f) : FVector(0.95f, 1.f, 1.05f);
		SweepAge = 0.f;
	}
	if (bHit)
	{
		Shine(End + FVector(-40, 0, 70), Kind == 4 ? FLinearColor(1.f, 0.75f, 0.35f) : bCrit ? FLinearColor(1.f, 0.7f, 0.25f) : FLinearColor(1.f, 0.9f, 0.8f), bCrit ? 9000.f : 4500.f);
	}
}

void ABattleStage::Shine(const FVector& At, FLinearColor Color, float Strength)
{
	if (!Sweep)
	{
		BuildEffects();
	}
	Flash->SetRelativeLocation(At);
	Flash->SetLightColor(Color);
	FlashNow = Strength;
}

void ABattleStage::TickEffects(float DeltaSeconds)
{
	if (!Sweep)
	{
		return;
	}
	if (!bHoldEffects)
	{
		SweepAge += DeltaSeconds;
		FlashNow = FMath::Max(0.f, FlashNow - FMath::Max(FlashNow, 1500.f) * DeltaSeconds / (FlashTime * 0.4f));
	}
	Flash->SetIntensity(FlashNow);
	const float K = SweepAge / SweepTime;
	Sweep->SetVisibility(K < 1.f);
	if (K < 1.f)
	{
		// It grows as it turns down, and closes to a line.
		const float Thin = 1.f - K * K;
		Sweep->SetRelativeTransform(FTransform(SweepTurn + FRotator(SweepSize.Z > 0.5f ? 50.f - 85.f * FMath::Sqrt(K) : 0.f, 0.f, 0.f), SweepAt, SweepSize * FVector(0.8f + 0.35f * K, FMath::Max(0.02f, Thin), (0.8f + 0.35f * K) * (SweepSize.Z > 0.5f ? 1.f : FMath::Max(0.05f, Thin)))));
	}
}
