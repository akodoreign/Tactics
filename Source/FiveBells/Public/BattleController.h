#pragma once

#include "BattleStage.h"
#include "Chapter.h"
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "BattleController.generated.h"

class SBattleHud;

/** What the player is doing right now. */
enum class EScreen : uint8
{
	Story,     // reading dialogue
	Choosing,  // no hero selected
	Selected,  // a hero is selected and may still move
	Aiming,    // a target is chosen and the forecast is up
	Watching,  // events are playing, or the enemy is moving
	Finished   // the result panel
};

struct FFloater
{
	FVector At = FVector::ZeroVector;
	FString Text;
	FLinearColor Color = FLinearColor::White;
	float Age = 0.f;
};

/**
 * Turns clicks into battle commands and plays the resulting events back on the stage.
 * The battle is always ahead of what is on screen: commands resolve at once, then get shown.
 */
UCLASS()
class ABattleController : public APlayerController
{
	GENERATED_BODY()

public:
	ABattleController();

	// State the HUD draws
	FiveBells::FChapter Chapter;
	EScreen Screen = EScreen::Story;
	TArray<FiveBells::FLine> Story;
	int32 Selected = INDEX_NONE;
	int32 Target = INDEX_NONE;
	FIntPoint AimTile = FIntPoint::ZeroValue;
	FiveBells::EStance AimStance = FiveBells::EStance::Stone;
	FIntPoint Hovered = FIntPoint(-1, -1);
	int32 RewindsLeft = 3;
	FString Banner;
	float BannerTime = 0.f;
	TArray<FFloater> Floaters;
	FString LoadError;

	const FiveBells::FBattle& Battle() const { return Chapter.Battle; }
	const ABattleStage* GetStage() const { return Stage; }
	bool CanUndo() const { return Screen == EScreen::Selected && MoveUndo.IsSet(); }
	bool CanRewind() const { return RewindsLeft > 0 && History.Num() > 0 && (Screen == EScreen::Choosing || Screen == EScreen::Finished); }
	bool CanEndTurn() const { return Screen == EScreen::Choosing || Screen == EScreen::Selected; }

	// Commands, from keys or HUD buttons
	void Confirm();
	void Cancel();
	void WaitHere();
	void EndTurn();
	void Rewind();
	void ToggleAuto();
	void Restart();
	void PickStance(FiveBells::EStance Stance);
	void NextLine();
	bool IsAuto() const { return bAuto; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaSeconds) override;

private:
	UPROPERTY()
	TObjectPtr<ABattleStage> Stage;
	TSharedPtr<SBattleHud> Hud;

	TArray<FiveBells::FBattleEvent> Queue;
	int32 QueueAt = 0;
	float EventTime = 0.f;
	float EventStep = 0.f; // how far EventTime moved this frame
	bool bEventStarted = false;
	bool bAuto = false;
	bool bResultStoryShown = false;
	TArray<FiveBells::FBattle> History; // the state before each hero action
	TOptional<FiveBells::FBattle> MoveUndo;

	// -AutoShot=<folder>: play by itself, save screenshots, then quit
	FString ShotFolder;
	float ShotClock = 0.f;
	int32 ShotStep = 0;

	void Click();
	void RightClick() { Cancel(); }
	void ZoomIn() { Stage->ZoomCamera(1.f); }
	void ZoomOut() { Stage->ZoomCamera(-1.f); }
	void Stance1() { PickStance(FiveBells::EStance::Stone); }
	void Stance2() { PickStance(FiveBells::EStance::Wind); }
	void Stance3() { PickStance(FiveBells::EStance::Tide); }

	void StartChapter();
	void Select(int32 Unit);
	void Deselect();
	void Aim(int32 Unit);
	void SaveHistory();
	void Play(TArray<FiveBells::FBattleEvent>&& Events);
	/** Shows the current event. Returns true when it has finished. */
	bool ShowEvent(const FiveBells::FBattleEvent& Event, bool bFirst);
	void AfterPlayback();
	void RefreshMarks();
	void Float(int32 Unit, const FString& Text, FLinearColor Color);
	void Announce(const FString& Text);
	/** Hold Shift to fast-forward. */
	float PlaySpeed() const;
	void TakeShots(float DeltaSeconds);
	void Shot(const TCHAR* Name);
};
