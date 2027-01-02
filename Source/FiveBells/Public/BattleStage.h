#pragma once

#include "Battle.h"
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BattleStage.generated.h"

class UCameraComponent;
class UDirectionalLightComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class UProceduralMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UTexture2D;

/** One painted wooden figure and what it currently shows. Playback changes this, the rules never do. */
USTRUCT()
struct FFigure
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<USceneComponent> Root;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Skin; // of a modelled person; none for a plain piece

	FVector Home = FVector::ZeroVector;
	int32 HP = 0;
	int32 MaxHP = 1;
	FiveBells::EStance Stance = FiveBells::EStance::Stone;
	bool bVisible = true;
	bool bMounted = false;
	int32 Blow = 1; // how they strike, see figure.py
};

enum class EMark : uint8 { Move, Attack, Heal, Goal, Danger, Toll, Cursor, Num };

/** What a surface is made of. */
enum class ESkin : uint8 { Ground, Satin, Metal, Timber, Water, Glow, Mark };

/** Small things that drift or fly for a moment. */
enum class EMote : uint8 { Leaf, Spark, Dust, Mend, Num };

struct FMote
{
	EMote Kind = EMote::Leaf;
	FVector At = FVector::ZeroVector;
	FVector Speed = FVector::ZeroVector;
	FRotator Turn = FRotator::ZeroRotator;
	float Age = 0.f;
	float Life = 1.f;
	float Size = 5.f;
};

/** The diorama: board, scenery, figures, lights and camera. It shows a battle and decides nothing. */
UCLASS()
class ABattleStage : public AActor
{
	GENERATED_BODY()

public:
	ABattleStage();

	void Build(const FiveBells::FBattle& Battle);
	/** Snap everything to the battle's current state, e.g. after a rewind. */
	void Sync(const FiveBells::FBattle& Battle);
	void RebuildTerrain(const FiveBells::FGrid& Grid);
	/** The goal's tiles, beacons and item. */
	void ShowGoal(const FiveBells::FBattle& Battle);
	void SetMarks(EMark Mark, const TArray<FIntPoint>& Tiles);
	void AddFigure(const FiveBells::FUnit& Unit);
	/** Evening light, a fire to sit round, and the camera set beside the panel that covers the right of the screen. */
	void DressCamp(FIntPoint Fire);
	/** The cracked bell in its frame, for the title screen. */
	void DressTitle(FIntPoint Bell, bool bCracked = true);
	void SetSpent(int32 Unit, bool bSpent);
	bool bChoosing = false; // the player is picking a tile, so the borders are drawn clearly

	FVector TileTop(FIntPoint P) const;
	FIntPoint TileAt(const FVector& World) const;
	void PanCamera(FVector2D Direction, float DeltaSeconds);
	void ZoomCamera(float Steps);
	void FocusOn(FIntPoint P);
	/** Turns the view by quarters: 1 is to the right. */
	void TurnCamera(int32 Quarters);
	/** Closer in steps, then far out again, for a pad with one button to spare. */
	void CycleZoom();
	/** Moves in on someone who is speaking. EndCloseUp goes back to where the camera was. */
	void CloseUp(const FVector& At);
	void EndCloseUp();
	/** Hides whoever stands between the camera and this figure while it speaks. INDEX_NONE brings them all back. */
	void ClearView(int32 Speaker);
	TArray<int32> Aside;
	/** Which way a figure looks to face the camera, turned a little aside. */
	float FacingCamera() const { return Yaw + 180.f - 24.f; }
	/** A little closer while blows are struck. */
	/** Further out at once, to fit more people in. */
	void StepBack(float Times) { Zoom = ZoomGoal *= Times; }
	/** Someone on the way, this many tiles along. Amount goes from 0, standing, to 1, in full stride. */
	void SetStride(int32 Unit, float Tiles, float Amount);
	/** Someone in the middle of a blow, from 0 to 1 and landing at BlowLands, or bent back by one. */
	void SetBlow(int32 Unit, float Part, float Hit = 0.f);
	static constexpr float BlowLands = 0.4f;
	/** What flies from one to the other during a blow, T being a part of it as in SetBlow. */
	void ShowBlow(int32 From, int32 To, float T, bool bCrit);
	/** What is seen as it lands: the arc of the blade, and a flash if it hit. */
	void LandEffect(int32 From, int32 To, bool bHit, bool bCrit);
	/** A flash of light that fades at once. */
	void Shine(const FVector& At, FLinearColor Color, float Strength);
	bool bHoldEffects = false; // for a picture
	/** "dawn", "noon", "dusk", "night", or nothing for a late afternoon. Before Build. */
	void SetHour(const FString& Name);
	void Lean(bool bIn) { Closer = bIn ? 0.8f : 1.f; }
	/** Which way on the board a direction on the screen is, as the camera now stands. */
	FIntPoint OnBoard(FIntPoint Direction) const;
	/** An offset towards the camera along the ground. */
	FVector Nearer(float Amount) const;
	/** Throws a handful of motes from a point, in BattleStageMotes.cpp. */
	void Burst(EMote Kind, const FVector& At, int32 Count);

	// Implemented in BattleStageFeel.cpp
	/** The great bell swings in over the marked tiles, or over the middle of the view. Then pose it with T from 0 to 1. */
	void BeginToll(const TArray<FIntPoint>& Tiles);
	void PoseToll(float T);
	/** Jolts the camera, in units of distance. */
	void Kick(float Strength);
	/** Moves the camera to the next group of tiles the Toll has marked. Returns the tile, or one off the board if there is none. */
	FIntPoint LookAtNextTollPlace();
	/** The same for what the goal still needs: a beacon, the item, an exit. */
	FIntPoint LookAtNextGoalPlace(const FiveBells::FBattle& Battle);
	float KickScale = 1.f; // 0 keeps the camera still
	float TollShown = 0.f; // above 0 while the bell hangs over the board
	TArray<FIntPoint> TollTiles;

	UPROPERTY()
	TArray<FFigure> Figures;

	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	TObjectPtr<UCameraComponent> Camera;
	UPROPERTY()
	TObjectPtr<UDirectionalLightComponent> Sun;
	UPROPERTY()
	TObjectPtr<UStaticMesh> Cube;
	UPROPERTY()
	TObjectPtr<UStaticMesh> Cone;
	UPROPERTY()
	TObjectPtr<UStaticMesh> Cylinder;
	UPROPERTY()
	TObjectPtr<UStaticMesh> Sphere;
	UPROPERTY()
	TObjectPtr<UStaticMesh> Plane;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> PaintedMaterial;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> GroundMaterial;
	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> Land; // the whole board is one piece of ground
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Water;
	UPROPERTY()
	TObjectPtr<UTexture2D> TileMap;            // the kind of ground of each tile, for the two materials
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> LandSkin;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> FigureMaterial;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> WaterMaterial;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> GlowMaterial;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> PortraitMaterial;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> MarkMaterial;
	UPROPERTY()
	TMap<FName, TObjectPtr<UMaterialInstanceDynamic>> Paints;
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> MoteGroups;
	UPROPERTY()
	TObjectPtr<UPointLightComponent> Flicker; // the camp fire
	UPROPERTY()
	TMap<FName, TObjectPtr<UInstancedStaticMeshComponent>> Pieces;
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Marks;

	UPROPERTY()
	TObjectPtr<USceneComponent> GoalProps;
	UPROPERTY()
	TObjectPtr<USceneComponent> TollBell;
	UPROPERTY()
	TObjectPtr<UPointLightComponent> TollLight;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> TollRing;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> TollPoles;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> TollFlags;

	FVector TollAt = FVector::ZeroVector;
	int32 TollLook = 0;
	int32 GoalLook = 0;
	int32 TollRounds = 3;
	float FeelClock = 0.f;
	float KickNow = 0.f;
	bool bMood = false; // the battle sets the light, not the title or the camp
	float Bright = 3.6f;
	float MoodBright = 3.6f;
	FLinearColor Tint = FLinearColor(1.f, 0.88f, 0.72f);
	FLinearColor MoodTint = Tint;

	/** A modelled person, if there is one: in BattleStageFigures.cpp. False leaves it to the plain wooden piece. */
	bool AddPerson(FFigure& Figure, const FiveBells::FUnit& Unit);
	void AddRing(USceneComponent* Figure, FColor Color);
	/** Finds the buildings among the wall tiles and raises them, in BattleStageHouses.cpp. */
	void BuildHouses(const FiveBells::FGrid& Grid);
	UPROPERTY()
	TArray<TObjectPtr<UProceduralMeshComponent>> Roofs;

	/** In BattleStageEffects.cpp. */
	void BuildEffects();
	void TickEffects(float DeltaSeconds);
	void LightLamps(const FiveBells::FBattle& Battle);
	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> Sweep;
	UPROPERTY()
	TObjectPtr<USceneComponent> Arrow;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Spell;
	UPROPERTY()
	TObjectPtr<UPointLightComponent> Flash;
	UPROPERTY()
	TObjectPtr<class USkyLightComponent> Sky;
	UPROPERTY()
	TObjectPtr<class UExponentialHeightFogComponent> Haze;
	FVector SweepAt = FVector::ZeroVector;
	FRotator SweepTurn = FRotator::ZeroRotator;
	FVector SweepSize = FVector::OneVector;
	float SweepAge = 9.f;
	float FlashNow = 0.f;
	float HourBright = 3.6f;
	FLinearColor HourTint = FLinearColor(1.f, 0.88f, 0.72f);
	bool bLamps = false;
	void BuildTollBell();
	void PlantTollFlags(const TArray<FIntPoint>& Tiles);
	void SetMood(const FiveBells::FBattle& Battle);
	void AddBow(USceneComponent* Figure, const FVector& Hand, float Seat);
	/** Glaives, the chime blade and Uzen's brush and seal, in BattleStageWeapons.cpp. False for everyone else. */
	bool AddOwnWeapon(USceneComponent* Figure, const FiveBells::FUnit& Unit, const FVector& Hand);
	/** Returns how far the camera is jolted this frame. */
	FVector TickFeel(float DeltaSeconds);

	/** Shapes the ground and water, in BattleStageLand.cpp. */
	void BuildLand(const FiveBells::FGrid& Grid);
	float Lines = 0.f; // how clearly the tile borders are drawn

	FiveBells::FGrid Shown;
	FVector Focus = FVector::ZeroVector;
	FVector FocusGoal = FVector::ZeroVector;
	float Zoom = 1750.f;
	float ZoomGoal = 1750.f;
	float Closer = 1.f;
	float Lower = 0.f; // degrees the camera has come down for a close-up
	struct FView { FVector Focus; float Zoom; };
	TOptional<FView> Before; // the close-up
	float Yaw = 0.f;
	float YawGoal = 0.f;
	TArray<FMote> Motes;
	TOptional<FVector> FireAt; // sparks rise from here
	float SparkDue = 0.f;
	FRandomStream MoteDice = FRandomStream(41);
	void TickMotes(float DeltaSeconds);
	float Pitch = -52.f;

	UPointLightComponent* Glow(const FVector& At, float Strength, float Reach);
	void LookAt(const FVector& At, float Distance, float Tilt);
	static ESkin SkinOf(FColor Color, ESkin Otherwise);
	UMaterialInstanceDynamic* Paint(FColor Color, ESkin Skin);
	void BuildTile(const FiveBells::FGrid& Grid, FIntPoint P);
	/** Adds one scenery piece. Pieces that share a shape and colour are drawn together. */
	void Piece(UStaticMesh* Mesh, FColor Color, const FVector& Centre, const FVector& Size, const FRotator& Rotation = FRotator::ZeroRotator, ESkin Skin = ESkin::Ground);
	void Part(USceneComponent* Parent, UStaticMesh* Mesh, FColor Color, const FVector& Centre, const FVector& Size, const FRotator& Rotation = FRotator::ZeroRotator);
};
