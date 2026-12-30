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
class UStaticMesh;

/** One painted wooden figure and what it currently shows. Playback changes this, the rules never do. */
USTRUCT()
struct FFigure
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<USceneComponent> Root;

	FVector Home = FVector::ZeroVector;
	int32 HP = 0;
	int32 MaxHP = 1;
	FiveBells::EStance Stance = FiveBells::EStance::Stone;
	bool bVisible = true;
};

enum class EMark : uint8 { Move, Attack, Heal, Goal, Toll, Cursor, Num };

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
	void DressTitle(FIntPoint Bell);
	void SetSpent(int32 Unit, bool bSpent);

	FVector TileTop(FIntPoint P) const;
	FIntPoint TileAt(const FVector& World) const;
	void PanCamera(FVector2D Direction, float DeltaSeconds);
	void ZoomCamera(float Steps);
	void FocusOn(FIntPoint P);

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
	TObjectPtr<UMaterialInterface> BaseMaterial;
	UPROPERTY()
	TMap<FColor, TObjectPtr<UMaterialInstanceDynamic>> Paints;
	UPROPERTY()
	TMap<FName, TObjectPtr<UInstancedStaticMeshComponent>> Pieces;
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Marks;

	UPROPERTY()
	TObjectPtr<USceneComponent> GoalProps;

	FiveBells::FGrid Shown;
	FVector Focus = FVector::ZeroVector;
	FVector FocusGoal = FVector::ZeroVector;
	float Zoom = 1750.f;
	float Pitch = -52.f;

	UPointLightComponent* Glow(const FVector& At, float Strength, float Reach);
	void LookAt(const FVector& At, float Distance, float Tilt);
	UMaterialInstanceDynamic* Paint(FColor Color);
	/** Adds one scenery piece. Pieces that share a shape and colour are drawn together. */
	void Piece(UStaticMesh* Mesh, FColor Color, const FVector& Centre, const FVector& Size, const FRotator& Rotation = FRotator::ZeroRotator);
	void Part(USceneComponent* Parent, UStaticMesh* Mesh, FColor Color, const FVector& Centre, const FVector& Size, const FRotator& Rotation = FRotator::ZeroRotator);
};
