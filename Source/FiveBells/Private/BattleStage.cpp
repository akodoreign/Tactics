#include "BattleStage.h"

#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

using namespace FiveBells;

namespace
{
	constexpr float TileSize = 100.f;

	FColor HouseColor(const FString& House)
	{
		if (House == TEXT("Arai"))      { return FColor(196, 150, 60); }  // bell bronze
		if (House == TEXT("Ishigane"))  { return FColor(96, 104, 116); }  // iron
		if (House == TEXT("Shiomi"))    { return FColor(38, 112, 140); }  // deep tide
		if (House == TEXT("Kurehana"))  { return FColor(168, 44, 72); }   // safflower red
		if (House == TEXT("Tomoshibi")) { return FColor(232, 186, 92); }  // lantern light
		if (House == TEXT("Nobori"))    { return FColor(92, 140, 66); }   // grassland
		if (House == TEXT("Naruko"))    { return FColor(118, 92, 156); }  // dusk violet
		if (House == TEXT("Travelers")) { return FColor(172, 122, 74); }  // road dust
		if (House == TEXT("Registry"))  { return FColor(52, 50, 58); }    // ink
		if (House == TEXT("Unrested"))  { return FColor(150, 176, 168); } // grave pale
		return FColor(92, 60, 48);                                        // raiders
	}

	float TopOf(ETerrain T)
	{
		switch (T)
		{
		case ETerrain::Hill:      return 34.f;
		case ETerrain::Shallows:  return -12.f;
		case ETerrain::DeepWater: return -12.f;
		case ETerrain::Bridge:    return 6.f;
		case ETerrain::Ice:       return 1.5f;
		case ETerrain::Tower:     return 50.f;
		default:                  return 0.f;
		}
	}
}

ABattleStage::ABattleStage()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeAsset(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderAsset(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereAsset(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneAsset(TEXT("/Engine/BasicShapes/Plane.Plane"));
	// Our own materials, built by Scripts\MakeMaterials.py.
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> PaintedAsset(TEXT("/Game/Art/M_Painted.M_Painted"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GroundAsset(TEXT("/Game/Art/M_Ground.M_Ground"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FigureAsset(TEXT("/Game/Art/M_Figure.M_Figure"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> WaterAsset(TEXT("/Game/Art/M_Water.M_Water"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GlowAsset(TEXT("/Game/Art/M_Glow.M_Glow"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> PortraitAsset(TEXT("/Game/Art/M_Portrait.M_Portrait"));
	PortraitMaterial = PortraitAsset.Object; // not for the board. Held here so that it is packaged, and there for Portraits.cpp
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MarkAsset(TEXT("/Game/Art/M_Mark.M_Mark"));
	Cube = CubeAsset.Object;
	Cone = ConeAsset.Object;
	Cylinder = CylinderAsset.Object;
	Sphere = SphereAsset.Object;
	Plane = PlaneAsset.Object;
	PaintedMaterial = PaintedAsset.Object;
	GroundMaterial = GroundAsset.Object;
	FigureMaterial = FigureAsset.Object;
	WaterMaterial = WaterAsset.Object;
	GlowMaterial = GlowAsset.Object;
	MarkMaterial = MarkAsset.Object;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(RootComponent);
	Camera->SetFieldOfView(38.f);
	Camera->PostProcessSettings.bOverride_AutoExposureMethod = true;
	Camera->PostProcessSettings.AutoExposureMethod = AEM_Manual;
	Camera->PostProcessSettings.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	Camera->PostProcessSettings.AutoExposureApplyPhysicalCameraExposure = false;
	Camera->PostProcessSettings.bOverride_AutoExposureBias = true;
	Camera->PostProcessSettings.AutoExposureBias = 0.f;
	Camera->PostProcessSettings.bOverride_VignetteIntensity = true;
	Camera->PostProcessSettings.VignetteIntensity = 0.45f;
	Camera->PostProcessSettings.bOverride_BloomIntensity = true;
	Camera->PostProcessSettings.BloomIntensity = 0.7f;
	Camera->PostProcessSettings.bOverride_ColorSaturation = true;
	Camera->PostProcessSettings.ColorSaturation = FVector4(0.94f, 0.94f, 0.94f, 1.f);
	Camera->PostProcessSettings.bOverride_ColorContrast = true;
	Camera->PostProcessSettings.ColorContrast = FVector4(1.02f, 1.02f, 1.02f, 1.f);
	// A long lens close to a small thing: the far edge of the table goes soft, as in a photograph of a model.
	Camera->PostProcessSettings.bOverride_DepthOfFieldFstop = true;
	Camera->PostProcessSettings.DepthOfFieldFstop = 2.2f;
	Camera->PostProcessSettings.bOverride_DepthOfFieldSensorWidth = true;
	Camera->PostProcessSettings.DepthOfFieldSensorWidth = 180.f;
	Camera->PostProcessSettings.bOverride_DepthOfFieldFocalDistance = true;

	// Late afternoon sun from behind the player's left shoulder.
	Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	Sun->SetupAttachment(RootComponent);
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->SetRelativeRotation(FRotator(-42.f, 48.f, 0.f));
	Sun->SetIntensity(3.6f);
	Sun->SetLightColor(FLinearColor(1.f, 0.88f, 0.72f));

	Sky = CreateDefaultSubobject<USkyLightComponent>(TEXT("Sky"));
	Sky->SetupAttachment(RootComponent);
	Sky->SetMobility(EComponentMobility::Movable);
	Sky->bRealTimeCapture = true;
	Sky->SetIntensity(2.6f);

	USkyAtmosphereComponent* Air = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Air"));
	Air->SetupAttachment(RootComponent);

	Haze = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Haze"));
	Haze->SetupAttachment(RootComponent);
	Haze->SetFogDensity(0.012f);
	Haze->SetStartDistance(2200.f);
	Haze->SetFogInscatteringColor(FLinearColor(0.34f, 0.2f, 0.13f));
}

/** The palette decides the surface: lamplight glows, steel and brass shine, and everything else is paint. */
ESkin ABattleStage::SkinOf(FColor Color, ESkin Otherwise)
{
	static const TSet<FColor> Lights = { FColor(255, 206, 110), FColor(255, 214, 130), FColor(255, 214, 120), FColor(255, 120, 30), FColor(255, 214, 90) };
	static const TSet<FColor> Metals = { FColor(188, 194, 204), FColor(214, 170, 70), FColor(150, 112, 52), FColor(120, 88, 40), FColor(166, 122, 54), FColor(124, 90, 40), FColor(70, 72, 80) };
	return Lights.Contains(Color) ? ESkin::Glow : Metals.Contains(Color) ? ESkin::Metal : Otherwise;
}

UMaterialInstanceDynamic* ABattleStage::Paint(FColor Color, ESkin Skin)
{
	const FName Key(*FString::Printf(TEXT("%s_%d"), *Color.ToHex(), static_cast<int32>(Skin)));
	TObjectPtr<UMaterialInstanceDynamic>& Found = Paints.FindOrAdd(Key);
	if (!Found)
	{
		UMaterialInterface* Base = Skin == ESkin::Water ? WaterMaterial : Skin == ESkin::Glow ? GlowMaterial : Skin == ESkin::Mark ? MarkMaterial : PaintedMaterial;
		Found = UMaterialInstanceDynamic::Create(Base, this);
		Found->SetVectorParameterValue(TEXT("Color"), FLinearColor(Color));
		if (Skin == ESkin::Satin || Skin == ESkin::Metal)
		{
			// Figures move, and the grain is fixed in the world, so theirs is left out.
			Found->SetScalarParameterValue(TEXT("Grain"), 0.f);
			Found->SetScalarParameterValue(TEXT("Roughness"), Skin == ESkin::Metal ? 0.34f : 0.46f);
			Found->SetScalarParameterValue(TEXT("Metallic"), Skin == ESkin::Metal ? 0.75f : 0.f);
		}
		else if (Skin == ESkin::Glow)
		{
			Found->SetScalarParameterValue(TEXT("Strength"), 1.25f); // enough to bloom, not so much that the colour is lost
		}
		else if (Skin == ESkin::Timber)
		{
			Found->SetVectorParameterValue(TEXT("Stretch"), FLinearColor(2.6f, 0.16f, 1.f));
			Found->SetScalarParameterValue(TEXT("Grain"), 1.1f);
			Found->SetScalarParameterValue(TEXT("Roughness"), 0.5f);
		}
	}
	return Found;
}

void ABattleStage::Piece(UStaticMesh* Mesh, FColor Color, const FVector& Centre, const FVector& Size, const FRotator& Rotation, ESkin Skin)
{
	Skin = SkinOf(Color, Skin);
	// Blades and pebbles are too small for their shadows to be missed, and there are a great many of them.
	const bool bShadow = Skin != ESkin::Glow && Skin != ESkin::Water && Skin != ESkin::Timber && FMath::Max(FMath::Min(Size.X, Size.Y), Size.Z * 0.3f) > 5.5f;
	const FName Key(*FString::Printf(TEXT("%s_%s_%d_%d"), *Mesh->GetName(), *Color.ToHex(), static_cast<int32>(Skin), bShadow));
	TObjectPtr<UInstancedStaticMeshComponent>& Group = Pieces.FindOrAdd(Key);
	if (!Group)
	{
		Group = NewObject<UInstancedStaticMeshComponent>(this);
		Group->SetStaticMesh(Mesh);
		Group->SetMaterial(0, Paint(Color, Skin));
		Group->SetCastShadow(bShadow);
		Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Group->SetupAttachment(RootComponent);
		Group->RegisterComponent();
	}
	// Engine shapes are 100 units across.
	Group->AddInstance(FTransform(Rotation, Centre, Size / 100.f));
}

void ABattleStage::Part(USceneComponent* Parent, UStaticMesh* Mesh, FColor Color, const FVector& Centre, const FVector& Size, const FRotator& Rotation)
{
	UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(this);
	Component->SetStaticMesh(Mesh);
	const ESkin Skin = SkinOf(Color, ESkin::Satin);
	Component->SetMaterial(0, Paint(Color, Skin));
	Component->SetCastShadow(Skin != ESkin::Glow);
	Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Component->SetupAttachment(Parent);
	Component->SetRelativeTransform(FTransform(Rotation, Centre, Size / 100.f));
	Component->RegisterComponent();
}

FVector ABattleStage::TileTop(FIntPoint P) const
{
	// Map rows run north to south, and the camera looks north along +X.
	return FVector(-P.Y * TileSize, P.X * TileSize, Shown.Contains(P) ? TopOf(Shown.At(P)) : 0.f);
}

FIntPoint ABattleStage::TileAt(const FVector& World) const
{
	return FIntPoint(FMath::RoundToInt32(World.Y / TileSize), FMath::RoundToInt32(-World.X / TileSize));
}

void ABattleStage::Build(const FBattle& Battle)
{
	const FColor MarkColors[] = { FColor(70, 130, 220), FColor(214, 60, 50), FColor(80, 190, 110), FColor(255, 140, 20), FColor(226, 60, 104), FColor(140, 80, 190), FColor(250, 220, 120) };
	for (int32 I = 0; I < static_cast<int32>(EMark::Num); ++I)
	{
		UInstancedStaticMeshComponent* Mark = NewObject<UInstancedStaticMeshComponent>(this);
		Mark->SetStaticMesh(Plane);
		UMaterialInstanceDynamic* Skin = Paint(MarkColors[I], ESkin::Mark);
		Skin->SetScalarParameterValue(TEXT("Fill"), I == static_cast<int32>(EMark::Danger) ? 0.16f : I == static_cast<int32>(EMark::Attack) ? 0.62f : I == static_cast<int32>(EMark::Cursor) ? 0.1f : 0.42f);
		Mark->SetMaterial(0, Skin);
		Mark->SetTranslucentSortPriority(I);
		Mark->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mark->SetCastShadow(false);
		Mark->SetupAttachment(RootComponent);
		Mark->RegisterComponent();
		Marks.Add(Mark);
	}

	RebuildTerrain(Battle.Grid);
	for (const FUnit& Unit : Battle.Units)
	{
		AddFigure(Unit);
		if (!Unit.IsActive())
		{
			// Not here yet: the figure waits out of sight until its stage begins.
			Figures.Last().bVisible = false;
			Figures.Last().Root->SetVisibility(false, true);
		}
	}
	ShowGoal(Battle);
	LightLamps(Battle);
	const FUnit* Lead = Battle.Units.FindByPredicate([](const FUnit& U) { return U.Team == ETeam::Player && U.bLeader; });
	Lead = Lead || Battle.Units.IsEmpty() ? Lead : &Battle.Units[0]; // somebody else leads on some side roads
	if (Lead)
	{
		FocusOn(Lead->Pos + FIntPoint(3, 0));
		Focus = FocusGoal;
	}
	Tick(0.f);
}

void ABattleStage::AddFigure(const FUnit& Unit)
{
	FFigure& Figure = Figures.AddDefaulted_GetRef();
	Figure.Root = NewObject<USceneComponent>(this);
	Figure.Root->SetupAttachment(RootComponent);
	Figure.Root->RegisterComponent();
	Figure.Home = TileTop(Unit.Pos);
	Figure.HP = Unit.HP;
	Figure.MaxHP = Unit.Stats.MaxHP;
	Figure.Stance = Unit.Stance;
	Figure.Root->SetRelativeLocation(Figure.Home);
	// Heroes face east, everyone else faces west, and all a little towards the camera. Figures are modelled looking along +X.
	Figure.Root->SetRelativeRotation(FRotator(0.f, Unit.Team == ETeam::Player ? 128.f : -128.f, 0.f));

	USceneComponent* R = Figure.Root;
	const FColor House = HouseColor(Unit.House);
	const FColor Dark(uint8(House.R * 0.55f), uint8(House.G * 0.55f), uint8(House.B * 0.55f));
	const FColor Wood(222, 184, 140);
	const FColor Steel(188, 194, 204);
	const FColor Pole(110, 76, 48);
	const FColor Team = Unit.bAlly ? FColor(60, 180, 160) : Unit.Team == ETeam::Player ? FColor(70, 120, 210) : Unit.Team == ETeam::Enemy ? FColor(190, 50, 44) : FColor(130, 80, 180);
	const FColor Skin = Unit.Team == ETeam::Unrested ? FColor(190, 210, 200) : Wood;

	if (AddPerson(Figure, Unit))
	{
		// A ring on the ground says whose side they are on.
		AddRing(R, Team);
		return;
	}
	Part(R, Cylinder, FColor(40, 28, 24), FVector(0, 0, 2), FVector(72, 72, 4)); // a turned base
	Part(R, Cylinder, Team, FVector(0, 0, 5), FVector(66, 66, 6));
	if (Unit.Role == TEXT("Soup pot"))
	{
		// An iron pot over a fire, on three legs.
		const FColor Iron(70, 72, 80);
		for (int32 I = 0; I < 3; ++I)
		{
			const FVector Out = FRotator(0.f, I * 120.f, 0.f).Vector();
			Part(R, Cylinder, Pole, Out * 24.f + FVector(0, 0, 52), FVector(5, 5, 104), FRotationMatrix::MakeFromZ(FVector(0, 0, 100) - Out * 46.f).Rotator());
		}
		Part(R, Cone, FColor(255, 120, 30), FVector(0, 0, 20), FVector(26, 26, 26));
		Part(R, Sphere, Iron, FVector(0, 0, 50), FVector(54, 54, 44));
		Part(R, Cylinder, Iron, FVector(0, 0, 64), FVector(56, 56, 8));
		Part(R, Cylinder, FColor(206, 150, 84), FVector(0, 0, 67), FVector(46, 46, 4));
		return;
	}
	if (Unit.Role == TEXT("Cart"))
	{
		// Two tall wheels, a bed of planks, and straw sacks tied down with the giver's colour.
		const FColor Sack(206, 176, 120), Iron(70, 72, 80);
		Part(R, Cube, Wood, FVector(-4, 0, 32), FVector(70, 40, 6));
		for (const float Side : { -1.f, 1.f })
		{
			Part(R, Cylinder, Pole, FVector(-6, Side * 25, 25), FVector(50, 50, 5), FRotator(0, 0, 90));
			Part(R, Cylinder, Iron, FVector(-6, Side * 28, 25), FVector(13, 13, 5), FRotator(0, 0, 90));
			Part(R, Cube, Pole, FVector(44, Side * 15, 36), FVector(50, 5, 5), FRotator(8, 0, 0));
			Part(R, Cylinder, Sack, FVector(-4, Side * 11, 46), FVector(22, 22, 58), FRotator(90, 0, 0));
		}
		Part(R, Cylinder, Sack, FVector(-4, 0, 63), FVector(22, 22, 58), FRotator(90, 0, 0));
		for (const float End : { -20.f, 12.f })
		{
			Part(R, Cube, House, FVector(End, 0, 54), FVector(5, 47, 42));
		}
		return;
	}
	if (Unit.Role == TEXT("Palanquin"))
	{
		// A box of dark lacquer with a paper window, set down on its feet, under the pole that carries it.
		const FColor Lacquer(62, 30, 32), Gold(214, 170, 70);
		Part(R, Cube, Lacquer, FVector(0, 0, 40), FVector(62, 42, 48));
		Part(R, Cube, FColor(236, 222, 190), FVector(0, 0, 46), FVector(34, 43.5f, 24));
		for (const float Side : { -1.f, 1.f })
		{
			Part(R, Cube, Lacquer, FVector(Side * 8, 0, 46), FVector(2, 44.5f, 24));
			Part(R, Cube, Lacquer, FVector(Side * 26, 0, 11), FVector(7, 40, 12));
			Part(R, Cube, House, FVector(Side * 17, 0, 70), FVector(40, 50, 4), FRotator(-Side * 14, 0, 0));
			Part(R, Sphere, Gold, FVector(Side * 60, 0, 84), FVector(9, 9, 9));
		}
		Part(R, Cylinder, Pole, FVector(0, 0, 84), FVector(7, 7, 120), FRotator(90, 0, 0));
		return;
	}
	if (Unit.Move == 0)
	{
		// Rooted: a tall stone lantern with a lit window, under a wide cap.
		const FColor Stone(150, 146, 138);
		Part(R, Cylinder, Stone, FVector(0, 0, 13), FVector(48, 48, 10));
		Part(R, Cylinder, Stone, FVector(0, 0, 42), FVector(20, 20, 52));
		Part(R, Cube, Stone, FVector(0, 0, 71), FVector(42, 42, 7));
		Part(R, Cube, FColor(255, 206, 110), FVector(0, 0, 91), FVector(38, 38, 34));
		Part(R, Cone, Stone, FVector(0, 0, 118), FVector(48, 48, 20));
		Part(R, Sphere, House, FVector(0, 0, 127), FVector(11, 11, 13));
		return;
	}
	if (Unit.Role == TEXT("Boat"))
	{
		// A flat ferry: raised ends, a cabin, a hauling pole and the house pennant.
		Part(R, Cube, Pole, FVector(0, 0, 17), FVector(72, 38, 16));
		Part(R, Cube, House, FVector(0, 0, 27), FVector(76, 42, 5));
		for (const float End : { -1.f, 1.f })
		{
			Part(R, Cube, Pole, FVector(End * 43, 0, 25), FVector(26, 36, 8), FRotator(End * 28, 0, 0));
		}
		Part(R, Cube, FColor(206, 190, 158), FVector(-8, 0, 40), FVector(32, 28, 22));
		Part(R, Cube, Dark, FVector(-8, 0, 53), FVector(42, 38, 5));
		Part(R, Cylinder, Pole, FVector(22, 0, 62), FVector(4, 4, 72));
		Part(R, Cube, House, FVector(22, -12, 86), FVector(2, 22, 20));
		Part(R, Sphere, FColor(214, 170, 70), FVector(22, 0, 100), FVector(8, 8, 8)); // the charm
		return;
	}
	float Seat = 8.f;
	if (Unit.bMounted)
	{
		const FColor Coat = Unit.Team == ETeam::Player ? FColor(150, 104, 66) : FColor(70, 56, 52);
		Part(R, Sphere, Coat, FVector(0, 0, 36), FVector(72, 30, 32));
		Part(R, Cylinder, Coat, FVector(32, 0, 54), FVector(16, 14, 34), FRotator(-35, 0, 0));
		Part(R, Sphere, Coat, FVector(44, 0, 70), FVector(30, 15, 17), FRotator(-25, 0, 0));
		for (const float X : { -22.f, 22.f })
		{
			for (const float Y : { -9.f, 9.f })
			{
				Part(R, Cylinder, Coat, FVector(X, Y, 18), FVector(7, 7, 24));
			}
		}
		Seat = 42.f;
	}

	// A turned wooden body: robe, sash, head.
	const float Bulk = Unit.Stats.Guard >= 6 ? 1.25f : 1.f;
	// Enemy archers wear undyed cloth and a hood, and carry a quiver where the others have a banner.
	const bool bBow = Unit.Weapon.MinRange > 1; // whatever also reaches the next tile is not a bow
	const bool bPlainArcher = bBow && Unit.Team == ETeam::Enemy && !Unit.bLeader;
	Part(R, Cone, bPlainArcher ? FColor(196, 176, 128) : House, FVector(0, 0, Seat + 30), FVector(46 * Bulk, 46 * Bulk, 62));
	Part(R, Cylinder, Dark, FVector(0, 0, Seat + 22), FVector(37 * Bulk, 37 * Bulk, 7));
	Part(R, Cylinder, FColor(244, 236, 216), FVector(0, 0, Seat + 49), FVector(19, 19, 4)); // collar
	Part(R, Sphere, Skin, FVector(0, 0, Seat + 62), FVector(27, 27, 27));
	for (const float Side : { -1.f, 1.f })
	{
		Part(R, Sphere, Unit.Team == ETeam::Unrested ? FColor(255, 214, 120) : FColor(30, 22, 24), FVector(12.6f, Side * 4.8f, Seat + 62), FVector(3, 3, 4.4f)); // eyes
	}
	// Sleeves, from the shoulder to whatever the hands are holding.
	const FColor Sleeve = bPlainArcher ? FColor(170, 150, 104) : FColor(uint8(House.R * 0.8f), uint8(House.G * 0.8f), uint8(House.B * 0.8f));
	for (const float Side : { -1.f, 1.f })
	{
		const FVector Shoulder(1, Side * 9 * Bulk, Seat + 46);
		const FVector Wrist = Side > 0.f ? FVector(10, 21 * Bulk, Seat + 32) : FVector(13, -16 * Bulk, Seat + 33);
		Part(R, Cylinder, Sleeve, (Shoulder + Wrist) / 2, FVector(10, 10, (Wrist - Shoulder).Size() + 4), FRotationMatrix::MakeFromZ(Wrist - Shoulder).Rotator());
		Part(R, Sphere, Skin, Wrist, FVector(9, 9, 9));
	}
	if (Unit.Role == TEXT("Lantern-keeper"))
	{
		Part(R, Sphere, FColor(244, 240, 230), FVector(-3, 0, Seat + 66), FVector(29, 31, 27)); // hood
	}
	else if (Unit.bLeader && Unit.Team == ETeam::Player)
	{
		Part(R, Sphere, FColor(40, 30, 34), FVector(-3, 0, Seat + 67), FVector(28, 29, 24)); // hair, tied high
		Part(R, Sphere, FColor(40, 30, 34), FVector(-15, 0, Seat + 76), FVector(12, 12, 16));
	}
	else if (bPlainArcher)
	{
		Part(R, Sphere, FColor(150, 126, 84), FVector(-4, 0, Seat + 65), FVector(31, 33, 31)); // hood
	}
	else if (Unit.Team != ETeam::Unrested)
	{
		Part(R, Cone, Unit.bLeader ? FColor(200, 160, 60) : Dark, FVector(0, 0, Seat + 77), FVector(42, 42, 16)); // travelling hat
	}

	// Weapon on the right-hand side.
	const FVector Hand(12, 24 * Bulk, Seat + 32);
	if (Unit.Weapon.MaxRange == 0)
	{
		// Unarmed: nothing in hand.
	}
	else if (AddOwnWeapon(R, Unit, Hand))
	{
		// One of the few with a weapon of their own.
	}
	else if (Unit.Weapon.bHeals)
	{
		Part(R, Cylinder, Pole, Hand + FVector(0, 0, 16), FVector(4, 4, 74));
		Part(R, Sphere, FColor(255, 206, 110), Hand + FVector(12, 0, 40), FVector(20, 20, 25));
	}
	else if (Unit.Weapon.bRitual)
	{
		// A short staff hung with paper slips.
		Part(R, Cylinder, Pole, Hand + FVector(0, 0, 10), FVector(4, 4, 60));
		for (const float Drop : { 0.f, 13.f, 26.f })
		{
			Part(R, Cube, FColor(244, 240, 230), Hand + FVector(6, 0, 34 - Drop), FVector(2, 13, 10), FRotator(0, 0, Drop - 13));
		}
	}
	else if (bBow)
	{
		AddBow(R, Hand, Seat);
	}
	else if (Unit.bMounted)
	{
		Part(R, Cylinder, Pole, Hand + FVector(16, 0, 4), FVector(5, 5, 104), FRotator(-62, 0, 0));
		Part(R, Cone, Steel, Hand + FVector(66, 0, 31), FVector(9, 9, 20), FRotator(-62, 0, 0));
	}
	else if (Unit.Role == TEXT("Spear") || Unit.Role == TEXT("Harpooner"))
	{
		Part(R, Cylinder, Pole, Hand + FVector(0, 0, 14), FVector(4, 4, 96));
		Part(R, Cone, Steel, Hand + FVector(0, 0, 70), FVector(9, 9, 20));
	}
	else if (Unit.Role == TEXT("Guard") || Unit.Role == TEXT("Maul"))
	{
		Part(R, Cylinder, Pole, Hand + FVector(0, 0, 8), FVector(6, 6, 52));
		Part(R, Cylinder, FColor(70, 72, 80), Hand + FVector(0, 0, 42), FVector(17, 17, 34));
	}
	else if (Unit.Role == TEXT("Shieldbearer"))
	{
		// A mine door with iron bands, carried in front.
		Part(R, Cube, Pole, FVector(32, 6, Seat + 30), FVector(6, 46, 60));
		for (const float Band : { 14.f, 46.f })
		{
			Part(R, Cube, FColor(70, 72, 80), FVector(33, 6, Seat + Band), FVector(8, 48, 6));
		}
	}
	else if (Unit.Team != ETeam::Unrested)
	{
		Part(R, Cube, Steel, Hand + FVector(16, 0, 12), FVector(4, 3, 52), FRotator(-40, 0, 0));
		if (Unit.Role == TEXT("Twin-blade"))
		{
			Part(R, Cube, Steel, FVector(28, -Hand.Y, Hand.Z + 12), FVector(4, 3, 52), FRotator(-40, 0, 0));
		}
	}

	if (Unit.Team != ETeam::Unrested && !bPlainArcher)
	{
		// Back banner in the house colour, with the brass charm hanging from it.
		Part(R, Cylinder, Pole, FVector(-20, 0, Seat + 62), FVector(3, 3, 84));
		Part(R, Cube, House, FVector(-20, -11, Seat + 82), FVector(2, 22, 42));
		Part(R, Cube, FColor(244, 236, 216), FVector(-20, -11, Seat + 88), FVector(3, 10, 10), FRotator(0, 0, 45));
		Part(R, Sphere, FColor(214, 170, 70), FVector(-20, 2, Seat + 106), FVector(7, 7, 7));
	}
}

UPointLightComponent* ABattleStage::Glow(const FVector& At, float Strength, float Reach)
{
	UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetupAttachment(RootComponent);
	Light->SetRelativeLocation(At);
	Light->SetIntensityUnits(ELightUnits::Unitless);
	Light->SetIntensity(Strength);
	Light->SetAttenuationRadius(Reach);
	Light->SetLightColor(FLinearColor(1.f, 0.56f, 0.22f));
	Light->RegisterComponent();
	return Light;
}

void ABattleStage::LookAt(const FVector& At, float Distance, float Tilt)
{
	Focus = FocusGoal = At;
	Zoom = ZoomGoal = Distance;
	Pitch = Tilt;
	Tick(0.f);
}

void ABattleStage::DressCamp(FIntPoint Fire)
{
	const FVector At = TileTop(Fire);
	for (int32 I = 0; I < 8; ++I)
	{
		const FRotator Turn(0.f, I * 45.f, 0.f);
		Piece(Sphere, FColor(120, 116, 110), At + Turn.Vector() * 30.f + FVector(0, 0, 4), FVector(16, 16, 12));
	}
	for (int32 I = 0; I < 3; ++I)
	{
		Piece(Cylinder, FColor(84, 56, 36), At + FVector(0, 0, 12), FVector(8, 8, 46), FRotator(62.f, I * 120.f, 0.f));
	}
	Piece(Cone, FColor(255, 120, 30), At + FVector(0, 0, 30), FVector(26, 26, 46));
	Piece(Cone, FColor(255, 214, 90), At + FVector(-4, 2, 24), FVector(15, 15, 32));
	Flicker = Glow(At + FVector(-20, 0, 80), 6000.f, 900.f);
	FireAt = At + FVector(0, 0, 40);

	// Two tents at the back of the clearing.
	for (const int32 Side : { -1, 1 })
	{
		const FVector Tent = TileTop(Fire + FIntPoint(Side * 3, -3));
		for (const float Lean : { -1.f, 1.f })
		{
			Piece(Cube, FColor(206, 190, 158), Tent + FVector(0, Lean * 24.f, 34), FVector(120, 5, 92), FRotator(0.f, 0.f, Lean * -34.f));
		}
		Piece(Cylinder, FColor(110, 76, 48), Tent + FVector(-52, 0, 38), FVector(5, 5, 80));
	}

	for (FFigure& Figure : Figures)
	{
		Figure.Root->SetRelativeRotation(FRotator(0.f, (At - Figure.Home).Rotation().Yaw, 0.f));
	}
	Sun->SetIntensity(1.5f);
	Sun->SetLightColor(FLinearColor(0.72f, 0.7f, 1.f));
	LookAt(At + FVector(0, 130, 0), 1500.f, -46.f);
}

void ABattleStage::DressTitle(FIntPoint Bell, bool bCracked)
{
	const FVector At = TileTop(Bell);
	const FColor Bronze(150, 112, 52);
	const FColor Beam(190, 70, 44);
	for (const float Side : { -120.f, 120.f })
	{
		Piece(Cylinder, Beam, At + FVector(0, Side, 130), FVector(22, 22, 260));
	}
	Piece(Cube, Beam, At + FVector(0, 0, 268), FVector(26, 330, 20));
	Piece(Cube, FColor(66, 70, 82), At + FVector(0, 0, 288), FVector(70, 360, 14));
	Piece(Cylinder, FColor(70, 72, 80), At + FVector(0, 0, 246), FVector(12, 12, 40));
	Piece(Sphere, Bronze, At + FVector(0, 0, 190), FVector(130, 130, 90));
	Piece(Cylinder, Bronze, At + FVector(0, 0, 134), FVector(130, 130, 114));
	Piece(Cylinder, FColor(120, 88, 40), At + FVector(0, 0, 82), FVector(142, 142, 12));
	Piece(Cylinder, FColor(120, 88, 40), At + FVector(0, 0, 176), FVector(134, 134, 6));
	// The crack: three thin dark slivers down the face the camera sees.
	const FColor Dark(18, 12, 10);
	if (bCracked)
	{
		Piece(Cube, Dark, At + FVector(-65, 14, 92), FVector(6, 6, 40), FRotator(0.f, 0.f, 16.f));
		Piece(Cube, Dark, At + FVector(-65, 14, 124), FVector(6, 5, 36), FRotator(0.f, 0.f, -20.f));
		Piece(Cube, Dark, At + FVector(-65, 12, 152), FVector(6, 4, 30), FRotator(0.f, 0.f, 14.f));
	}
	Glow(At + FVector(-190, -110, 60), 2500.f, 700.f);

	// A packaged game draws a surface only once the driver has it ready. The title has no water and no marked tiles,
	// so one of each waits under the table, and the first battle does not open on a dry river.
	const FVector Hidden = At - FVector(0, 0, 400);
	Piece(Cube, FColor(20, 62, 96), Hidden, FVector(10, 10, 10), FRotator::ZeroRotator, ESkin::Water);
	Piece(Plane, FColor(70, 130, 220), Hidden, FVector(10, 10, 100), FRotator::ZeroRotator, ESkin::Mark);
	for (FFigure& Figure : Figures)
	{
		Figure.Root->SetRelativeRotation(FRotator(0.f, (At - Figure.Home).Rotation().Yaw, 0.f));
	}
	Sun->SetIntensity(2.2f);
	Sun->SetLightColor(FLinearColor(1.f, 0.7f, 0.5f));
	if (bCracked)
	{
		LookAt(At + FVector(0, -200, 130), 1150.f, -20.f);
	}
	else
	{
		LookAt(At + FVector(-60, -190, 90), 1600.f, -26.f); // far enough back for the whole company
	}
}

void ABattleStage::Sync(const FBattle& Battle)
{
	while (Figures.Num() > Battle.Units.Num())
	{
		// A rewind can undo the dead rising.
		USceneComponent* Root = Figures.Last().Root;
		TArray<USceneComponent*> Parts;
		Root->GetChildrenComponents(true, Parts);
		for (USceneComponent* Child : Parts)
		{
			Child->DestroyComponent();
		}
		Root->DestroyComponent();
		Figures.Pop();
	}
	SetMood(Battle);
	RebuildTerrain(Battle.Grid);
	ShowGoal(Battle);
	for (const FUnit& Unit : Battle.Units)
	{
		if (!Figures.IsValidIndex(Unit.Id))
		{
			AddFigure(Unit);
		}
		FFigure& Figure = Figures[Unit.Id];
		Figure.Home = TileTop(Unit.Pos);
		Figure.HP = Unit.HP;
		Figure.MaxHP = Unit.Stats.MaxHP;
		Figure.Stance = Unit.Stance;
		Figure.bVisible = Unit.IsActive();
		Figure.Root->SetRelativeLocation(Figure.Home);
		Figure.Root->SetVisibility(Figure.bVisible, true);
		SetStride(Unit.Id, 0.f, 0.f);
		SetBlow(Unit.Id, 0.f);
		SetSpent(Unit.Id, Unit.bActed && Unit.Team == ETeam::Player && Battle.Phase == ETeam::Player);
	}
}

void ABattleStage::SetSpent(int32 Unit, bool bSpent)
{
	// Someone who has acted stands in the shade. A plain piece sits lower, as if pressed into its slot.
	if (Figures[Unit].Skin)
	{
		Figures[Unit].Skin->SetScalarParameterValue(TEXT("Shade"), bSpent ? 0.5f : 1.35f);
		return;
	}
	Figures[Unit].Root->SetRelativeScale3D(bSpent ? FVector(1.f, 1.f, 0.82f) : FVector::OneVector);
}

void ABattleStage::ShowGoal(const FBattle& Battle)
{
	if (GoalProps)
	{
		TArray<USceneComponent*> Old;
		GoalProps->GetChildrenComponents(true, Old);
		for (USceneComponent* Child : Old)
		{
			Child->DestroyComponent();
		}
	}
	else
	{
		GoalProps = NewObject<USceneComponent>(this);
		GoalProps->SetupAttachment(RootComponent);
		GoalProps->RegisterComponent();
	}

	TArray<FIntPoint> Open;
	for (const FGoalMark& Mark : Battle.GoalMarks())
	{
		if (!Mark.bDone)
		{
			Open.Add(Mark.Tile);
		}
		if (Battle.Goal.Type == EGoal::Beacons)
		{
			// An iron basket on a tall post at the back of the tile, leaving room to stand.
			const FVector At = TileTop(Mark.Tile) + FVector(34, 0, 0);
			Part(GoalProps, Cylinder, FColor(96, 66, 42), At + FVector(0, 0, 45), FVector(10, 10, 90));
			Part(GoalProps, Cylinder, FColor(70, 72, 80), At + FVector(0, 0, 96), FVector(36, 36, 14));
			if (Mark.bDone)
			{
				Part(GoalProps, Cone, FColor(255, 120, 30), At + FVector(0, 0, 130), FVector(34, 34, 60));
				Part(GoalProps, Cone, FColor(255, 214, 90), At + FVector(-6, 0, 122), FVector(20, 20, 42));
				Glow(At + FVector(-20, 0, 150), 3000.f, 600.f)->AttachToComponent(GoalProps, FAttachmentTransformRules::KeepWorldTransform);
			}
		}
	}
	for (const FGoalMark& Mark : Battle.Goal.Type == EGoal::Seize ? Battle.GoalMarks() : TArray<FGoalMark>())
	{
		if (Battle.Goal.Clues.Num() > 0)
		{
			// A chest at the back of the tile, its lid thrown open once somebody has looked.
			const FVector Chest = TileTop(Mark.Tile) + FVector(34, 0, 0);
			Part(GoalProps, Cube, FColor(122, 82, 48), Chest + FVector(0, 0, 15), FVector(28, 50, 30));
			Part(GoalProps, Cube, FColor(96, 62, 38), Chest + (Mark.bDone ? FVector(15, 0, 44) : FVector(0, 0, 33)), FVector(32, 54, 8), FRotator(Mark.bDone ? 78 : 0, 0, 0));
			for (const float Side : { -17.f, 17.f })
			{
				Part(GoalProps, Cube, FColor(166, 122, 54), Chest + FVector(-0.5f, Side, 15), FVector(29, 5, 31));
			}
			if (Mark.bDone)
			{
				Part(GoalProps, Cube, FColor(244, 236, 216), Chest + FVector(-2, 4, 33), FVector(18, 24, 5), FRotator(8, 20, 0));
			}
			continue;
		}
		// A sluice at the back of the tile: two posts, a beam, and a red board that stands high once the gate is open.
		const FVector At = TileTop(Mark.Tile) + FVector(36, 0, 0);
		for (const float Side : { -34.f, 34.f })
		{
			Part(GoalProps, Cylinder, FColor(96, 66, 42), At + FVector(0, Side, 55), FVector(10, 10, 110));
		}
		Part(GoalProps, Cylinder, FColor(70, 72, 80), At + FVector(0, 0, 108), FVector(12, 12, 84), FRotator(0, 0, 90));
		Part(GoalProps, Cube, FColor(190, 70, 44), At + FVector(0, 0, Mark.bDone ? 82 : 28), FVector(7, 58, 50));
	}
	if (Battle.Goal.Type == EGoal::TakeAndEscape && Battle.Holder == INDEX_NONE)
	{
		// A thick ledger tied with red cord.
		const FVector At = TileTop(Battle.ItemAt);
		Part(GoalProps, Cube, FColor(96, 66, 42), At + FVector(0, 0, 14), FVector(46, 46, 28));
		Part(GoalProps, Cube, FColor(244, 236, 216), At + FVector(0, 0, 35), FVector(44, 34, 14));
		Part(GoalProps, Cube, FColor(190, 70, 44), At + FVector(0, 0, 36), FVector(6, 36, 15));
	}
	SetMarks(EMark::Goal, Open);
}

void ABattleStage::SetMarks(EMark Mark, const TArray<FIntPoint>& Tiles)
{
	UInstancedStaticMeshComponent* Group = Marks[static_cast<int32>(Mark)];
	Group->ClearInstances();
	const float Size = Mark == EMark::Move || Mark == EMark::Attack || Mark == EMark::Heal ? 90.f : 97.f;
	const float Lift = 0.8f + 0.25f * static_cast<int32>(Mark);
	for (const FIntPoint& P : Tiles)
	{
		Group->AddInstance(FTransform(FRotator::ZeroRotator, TileTop(P) + FVector(0, 0, Lift), FVector(Size, Size, 100.f) / 100.f));
	}
	if (Mark == EMark::Toll)
	{
		PlantTollFlags(Tiles);
	}
}

void ABattleStage::PanCamera(FVector2D Direction, float DeltaSeconds)
{
	FocusGoal += FRotator(0.f, YawGoal, 0.f).RotateVector(FVector(Direction.Y, Direction.X, 0.f)) * Zoom * 0.7f * DeltaSeconds;
	FocusGoal.X = FMath::Clamp(FocusGoal.X, -Shown.Height * TileSize, 0.f);
	FocusGoal.Y = FMath::Clamp(FocusGoal.Y, 0.f, Shown.Width * TileSize);
}

void ABattleStage::ZoomCamera(float Steps)
{
	ZoomGoal = FMath::Clamp(ZoomGoal - Steps * 150.f, 800.f, 2600.f);
}

void ABattleStage::CycleZoom()
{
	ZoomGoal = ZoomGoal <= 1000.f ? 2300.f : ZoomGoal - 450.f;
}

void ABattleStage::CloseUp(const FVector& At)
{
	if (!Before.IsSet())
	{
		Before = FView{ FocusGoal, ZoomGoal };
	}
	FocusGoal = At + FVector(0, 0, 18.f); // the middle of the figure, above the words
	ZoomGoal = 920.f;
}

void ABattleStage::ClearView(int32 Speaker)
{
	for (const int32 I : Aside)
	{
		if (Figures.IsValidIndex(I))
		{
			Figures[I].Root->SetVisibility(Figures[I].bVisible, true);
		}
	}
	Aside.Reset();
	if (!Figures.IsValidIndex(Speaker))
	{
		return;
	}
	const FVector Near = Nearer(100.f).GetSafeNormal2D();
	for (int32 I = 0; I < Figures.Num(); ++I)
	{
		const FVector Off = Figures[I].Home - Figures[Speaker].Home;
		const float Ahead = FVector::DotProduct(Off, Near);
		if (I != Speaker && Figures[I].bVisible && Ahead > 30.f && Ahead < 340.f && (Off - Near * Ahead).Size2D() < 80.f)
		{
			Figures[I].Root->SetVisibility(false, true);
			Aside.Add(I);
		}
	}
}

void ABattleStage::EndCloseUp()
{
	ClearView(INDEX_NONE);
	if (Before.IsSet())
	{
		FocusGoal = Before->Focus;
		ZoomGoal = Before->Zoom;
		Before.Reset();
	}
}

void ABattleStage::TurnCamera(int32 Quarters)
{
	YawGoal += 90.f * Quarters;
	// Whatever stands in a tile goes round to the far side of it.
	const FGrid Now = Shown;
	Shown.Tiles.Reset();
	RebuildTerrain(Now);
}

FIntPoint ABattleStage::OnBoard(FIntPoint Direction) const
{
	const int32 Quarters = ((FMath::RoundToInt32(YawGoal / 90.f) % 4) + 4) % 4;
	for (int32 I = 0; I < Quarters; ++I)
	{
		Direction = FIntPoint(-Direction.Y, Direction.X);
	}
	return Direction;
}

FVector ABattleStage::Nearer(float Amount) const
{
	return FRotator(0.f, Yaw, 0.f).RotateVector(FVector(-Amount, 0.f, 0.f));
}

void ABattleStage::FocusOn(FIntPoint P)
{
	// Stay a little way inside the board, or at its edge half the screen would be table.
	const float Depth = (Shown.Height - 1) * TileSize;
	const float Width = (Shown.Width - 1) * TileSize;
	const float InX = FMath::Min(2.5f * TileSize, Depth / 2);
	const float InY = FMath::Min(2.5f * TileSize, Width / 2);
	FocusGoal = FVector(FMath::Clamp(TileTop(P).X, -Depth + InX, -InX * 0.4f), FMath::Clamp(TileTop(P).Y, InY, Width - InY), 0.f);
}

void ABattleStage::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Focus = FMath::VInterpTo(Focus, FocusGoal, DeltaSeconds, 6.f);
	Yaw = FMath::FInterpTo(Yaw, YawGoal, DeltaSeconds, 7.f);
	Zoom = FMath::FInterpTo(Zoom, ZoomGoal * Closer, DeltaSeconds, Before.IsSet() || Closer < 1.f ? 4.f : 6.f);
	Lower = FMath::FInterpTo(Lower, Before.IsSet() ? 19.f : 0.f, DeltaSeconds, 4.f);
	Lines = FMath::FInterpTo(Lines, bChoosing ? 0.5f : 0.13f, DeltaSeconds, 6.f);
	if (LandSkin)
	{
		LandSkin->SetScalarParameterValue(TEXT("Lines"), Lines);
	}
	const FRotator Look(Pitch + Lower, Yaw, 0.f);
	Camera->PostProcessSettings.DepthOfFieldFocalDistance = Zoom;
	Camera->SetWorldLocationAndRotation(Focus - Look.Vector() * Zoom + TickFeel(DeltaSeconds), Look);
	TickMotes(DeltaSeconds);
}
