// The moving parts of the stage: the tolling bell, the light it dims, the camera's jolt, and marks that ask to be seen.
#include "BattleFeel.h"
#include "BattleStage.h"

#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace FiveBells;

void ABattleStage::BuildTollBell()
{
	TollBell = NewObject<USceneComponent>(this);
	TollBell->SetupAttachment(RootComponent);
	TollBell->RegisterComponent();
	const FColor Bronze(166, 122, 54), Rim(124, 90, 40), Dark(18, 12, 10);
	// Hung from its beam, so that turning the root swings it.
	Part(TollBell, Cylinder, FColor(190, 70, 44), FVector(0, 0, 0), FVector(20, 20, 250), FRotator(0, 0, 90));
	Part(TollBell, Cylinder, FColor(70, 72, 80), FVector(0, 0, -20), FVector(12, 12, 44));
	Part(TollBell, Sphere, Bronze, FVector(0, 0, -76), FVector(124, 124, 86));
	Part(TollBell, Cylinder, Bronze, FVector(0, 0, -130), FVector(124, 124, 108));
	Part(TollBell, Cylinder, Rim, FVector(0, 0, -180), FVector(138, 138, 12));
	Part(TollBell, Cylinder, Rim, FVector(0, 0, -90), FVector(128, 128, 6));
	Part(TollBell, Cube, Dark, FVector(-62, 13, -168), FVector(6, 6, 40), FRotator(0.f, 0.f, 16.f));
	Part(TollBell, Cube, Dark, FVector(-62, 13, -138), FVector(6, 5, 36), FRotator(0.f, 0.f, -20.f));
	Part(TollBell, Cube, Dark, FVector(-62, 11, -112), FVector(6, 4, 30), FRotator(0.f, 0.f, 14.f));

	TollLight = NewObject<UPointLightComponent>(this);
	TollLight->SetMobility(EComponentMobility::Movable);
	TollLight->SetupAttachment(RootComponent);
	TollLight->SetIntensityUnits(ELightUnits::Unitless);
	TollLight->SetIntensity(0.f);
	TollLight->SetAttenuationRadius(1100.f);
	TollLight->SetLightColor(FLinearColor(1.f, 0.62f, 0.28f));
	TollLight->SetCastShadows(false);
	TollLight->RegisterComponent();

	TollRing = NewObject<UInstancedStaticMeshComponent>(this);
	TollRing->SetStaticMesh(Cube);
	TollRing->SetMaterial(0, Paint(FColor(255, 214, 120), ESkin::Glow));
	TollRing->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TollRing->SetCastShadow(false);
	TollRing->SetupAttachment(RootComponent);
	TollRing->RegisterComponent();
	for (int32 I = 0; I < 96; ++I)
	{
		TollRing->AddInstance(FTransform(FRotator::ZeroRotator, FVector::ZeroVector, FVector(0.001f)));
	}
}

void ABattleStage::BeginToll(const TArray<FIntPoint>& Tiles)
{
	if (!TollBell)
	{
		BuildTollBell();
	}
	TollAt = FVector::ZeroVector;
	for (const FIntPoint& P : Tiles)
	{
		TollAt += FVector(TileTop(P).X, TileTop(P).Y, 0.f) / Tiles.Num();
	}
	if (Tiles.IsEmpty())
	{
		TollAt = FocusGoal; // it touches everyone, so there is nowhere better to look
	}
	else
	{
		FocusGoal = TollAt;
	}
	PoseToll(0.f);
}

void ABattleStage::PoseToll(float T)
{
	TollShown = T >= 1.f ? 0.f : T;
	const float Here = TollPresence(T);
	const FVector Hook = TollAt + FVector(185.f, 0.f, 245.f + 260.f * (1.f - Here));
	TollBell->SetRelativeLocation(Hook);
	TollBell->SetRelativeRotation(FRotator(0.f, 0.f, TollSwing(T)));
	TollBell->SetRelativeScale3D(FVector(FMath::Max(0.01f, 0.75f * Here)));
	TollBell->SetVisibility(Here > 0.f, true);
	TollLight->SetRelativeLocation(Hook + FVector(-190.f, 0.f, -60.f));
	TollLight->SetIntensity(3200.f * Here);

	const float Reach = (T - 0.1f) * 22.f * 100.f;
	const int32 Count = TollRing->GetInstanceCount();
	TArray<FTransform> Beads;
	for (int32 I = 0; I < Count; ++I)
	{
		const FRotator Turn(0.f, I * 360.f / Count, 0.f);
		const FVector At = TollAt + Turn.Vector() * Reach;
		const bool bOnBoard = Reach > 0.f && T < 1.f && Shown.Contains(TileAt(At));
		const float Long = 2.f * PI * Reach / Count * 0.8f;
		Beads.Add(FTransform(Turn, FVector(At.X, At.Y, TileTop(TileAt(At)).Z + 5.f), bOnBoard ? FVector(9.f, Long, 4.f) / 100.f : FVector(0.001f)));
	}
	TollRing->BatchUpdateInstancesTransforms(0, Beads, false, true, true);

	for (FFigure& Figure : Figures)
	{
		if (Figure.bVisible)
		{
			Figure.Root->SetRelativeLocation(Figure.Home + FVector(0, 0, TollHop(T, FVector::Dist2D(Figure.Home, TollAt) / 100.f)));
		}
	}
}

void ABattleStage::Kick(float Strength)
{
	KickNow = FMath::Max(KickNow, Strength);
}

void ABattleStage::SetMood(const FBattle& Battle)
{
	bMood = true;
	MoodBright = HourBright * (Battle.IsFoggy() ? 0.6f : Battle.IsDeepRing() ? 0.7f : 1.f);
	MoodTint = Battle.IsFoggy() ? FLinearColor(0.72f, 0.9f, 0.86f) : Battle.IsDeepRing() ? FLinearColor(0.86f, 0.72f, 1.f) : HourTint;
	const FTollEvent* Next = Battle.NextToll();
	TollRounds = Next ? Next->Round - Battle.Round : 0;
}

void ABattleStage::PlantTollFlags(const TArray<FIntPoint>& Tiles)
{
	TollTiles = Tiles;
	if (!TollPoles)
	{
		const auto Make = [this](UStaticMesh* Mesh, FColor Color)
		{
			UInstancedStaticMeshComponent* Group = NewObject<UInstancedStaticMeshComponent>(this);
			Group->SetStaticMesh(Mesh);
			Group->SetMaterial(0, Paint(Color, ESkin::Satin));
			Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Group->SetupAttachment(RootComponent);
			Group->RegisterComponent();
			return Group;
		};
		TollPoles = Make(Cylinder, FColor(60, 38, 70));
		TollFlags = Make(Cube, FColor(176, 96, 235));
	}
	TollPoles->ClearInstances();
	TollFlags->ClearInstances();
	for (const FIntPoint& P : Tiles)
	{
		// In the tile's far corner, clear of whoever stands there.
		const FVector Foot = TileTop(P) + FVector(40.f, 40.f, 0.f);
		TollPoles->AddInstance(FTransform(FRotator::ZeroRotator, Foot + FVector(0, 0, 55), FVector(5, 5, 110) / 100.f));
		TollFlags->AddInstance(FTransform(FRotator::ZeroRotator, Foot + FVector(0, -19, 95), FVector(3, 36, 26) / 100.f));
	}
}

FIntPoint ABattleStage::LookAtNextTollPlace()
{
	const TArray<TArray<FIntPoint>> Places = TollPlaces(TollTiles);
	if (Places.Num() > 0)
	{
		const TArray<FIntPoint>& Place = Places[TollLook++ % Places.Num()];
		FocusOn(Place[Place.Num() / 2]);
		return Place[Place.Num() / 2];
	}
	return FIntPoint(-1, -1);
}

FIntPoint ABattleStage::LookAtNextGoalPlace(const FBattle& Battle)
{
	const TArray<FGoalPlace> Places = GoalPlaces(Battle.GoalMarks());
	if (Places.Num() > 0)
	{
		const TArray<FIntPoint>& Place = Places[GoalLook++ % Places.Num()].Tiles;
		FocusOn(Place[Place.Num() / 2]);
		return Place[Place.Num() / 2];
	}
	return FIntPoint(-1, -1);
}

FVector ABattleStage::TickFeel(float DeltaSeconds)
{
	FeelClock += DeltaSeconds;
	TickEffects(DeltaSeconds);
	if (bMood)
	{
		Bright = FMath::FInterpTo(Bright, MoodBright, DeltaSeconds, 1.5f);
		Tint = FMath::CInterpTo(Tint, MoodTint, DeltaSeconds, 1.5f);
		Sun->SetIntensity(Bright * (1.f - 0.6f * TollPresence(TollShown)));
		Sun->SetLightColor(Tint);
	}
	if (Marks.Num() > 0 && TollTiles.Num() > 0)
	{
		// The marked tiles breathe, faster in the last round before the bell.
		const float Beat = 0.5f + 0.5f * FMath::Sin(FeelClock * (TollRounds <= 1 ? 6.f : 2.6f));
		if (UMaterialInstanceDynamic* Skin = Cast<UMaterialInstanceDynamic>(Marks[static_cast<int32>(EMark::Toll)]->GetMaterial(0)))
		{
			Skin->SetVectorParameterValue(TEXT("Color"), FMath::Lerp(FLinearColor(FColor(112, 58, 160)), FLinearColor(FColor(206, 128, 255)), Beat));
		}
	}
	KickNow = FMath::FInterpTo(KickNow, 0.f, DeltaSeconds, 11.f);
	return (Camera->GetUpVector() * FMath::Sin(FeelClock * 71.f) + Camera->GetRightVector() * FMath::Sin(FeelClock * 53.f) * 0.6f) * KickNow * KickScale;
}

void ABattleStage::AddBow(USceneComponent* Figure, const FVector& Hand, float Seat)
{
	// Taller than the archer, held out to the side, so the curve reads from across the board.
	const FColor Lacquer(60, 30, 26), Grip(214, 170, 70), Pale(244, 236, 216);
	const FVector Middle = Hand + FVector(10, 6, 10);
	for (const float End : { -1.f, 1.f })
	{
		Part(Figure, Cylinder, Lacquer, Middle + FVector(9, 0, End * 15), FVector(6, 6, 32), FRotator(End * 14.f, 0, 0));
		Part(Figure, Cylinder, Lacquer, Middle + FVector(-3, 0, End * 42), FVector(5, 5, 30), FRotator(End * 38.f, 0, 0));
	}
	Part(Figure, Cylinder, Grip, Middle + FVector(12, 0, 0), FVector(8, 8, 10));
	Part(Figure, Cylinder, Pale, Middle + FVector(-12, 0, 0), FVector(2, 2, 106));
	// A quiver across the back with white flights.
	Part(Figure, Cylinder, Lacquer, FVector(-19, 6, Seat + 44), FVector(15, 15, 46), FRotator(0, 0, 28));
	for (int32 I = 0; I < 3; ++I)
	{
		Part(Figure, Cube, Pale, FVector(-22 + I * 4, -11 + I * 5, Seat + 77 + I * 2), FVector(4, 9, 17), FRotator(0, 0, 28));
	}
}
