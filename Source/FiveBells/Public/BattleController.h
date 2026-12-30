#pragma once

#include "BattleStage.h"
#include "Campaign.h"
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
	Finished,  // the result panel
	Title,
	Camp,      // between chapters
	Ending     // the pages after the closing scene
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
	FiveBells::FCampaignData Data;
	FiveBells::FCampaign Campaign;
	TArray<FiveBells::FUnit> Roster; // the company as it stands, for the camp
	FString NextTitle;               // of the chapter after this camp; empty when there is none yet
	FString TitleNote;
	bool bAskNewGame = false; // New game was pressed once and would replace a save
	TArray<FiveBells::FEndingPage> Pages; // of the ending, the one on screen first
	int32 CampRevision = 0;   // changes whenever the camp panel must be drawn again

	const FiveBells::FBattle& Battle() const { return Chapter.Battle; }
	const ABattleStage* GetStage() const { return Stage; }
	bool CanUndo() const { return Screen == EScreen::Selected && MoveUndo.IsSet(); }
	bool CanRewind() const { return RewindsLeft > 0 && History.Num() > 0 && (Screen == EScreen::Choosing || Screen == EScreen::Finished); }
	/** The board shows a battle, not the title or the camp. */
	bool IsBattle() const { return Screen != EScreen::Title && Screen != EScreen::Camp && !bAtCamp && !bAtEnding; }
	bool CanContinue() const { return bHasSave; }
	/** Winning this battle finishes the story. */
	bool IsLastBattle() const { return !Data.Ending.After.IsEmpty() && ChapterName == Data.Ending.After; }
	bool CanEndTurn() const { return Screen == EScreen::Choosing || Screen == EScreen::Selected; }

	// Commands, from keys or HUD buttons
	void Confirm();
	void Cancel();
	void WaitHere();
	void EndTurn();
	void Rewind();
	void ToggleAuto();
	void Retry();
	void ContinueGame();
	void NewGame();
	void QuitGame();
	void GoToTitle();
	/** Banks the won battle, then makes camp, or after the last one rings the bell. */
	void MakeCamp();
	void NextPage();
	void Rest();
	void Train(const FString& Hero);
	void Talk(int32 Index);
	void March();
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
	bool bAtCamp = false;
	bool bAtEnding = false;
	bool bHasSave = false;
	FString ChapterName;
	FString SavePath;
	FString AfterStory; // announced when a camp scene ends
	TArray<FiveBells::FBattle> History; // the state before each hero action
	TOptional<FiveBells::FBattle> MoveUndo;

	// -AutoShot=<folder>: play by itself, save screenshots, then quit
	FString ShotFolder;
	float ShotClock = 0.f;
	int32 ShotStep = -2;

	void Click();
	void RightClick() { Cancel(); }
	void ZoomIn() { Zoom(1.f); }
	void ZoomOut() { Zoom(-1.f); }
	void Zoom(float Steps);
	void Stance1() { PickStance(FiveBells::EStance::Stone); }
	void Stance2() { PickStance(FiveBells::EStance::Wind); }
	void Stance3() { PickStance(FiveBells::EStance::Tide); }

	/** False, with LoadError set and nothing else changed, if the chapter's data is bad. */
	bool StartChapter(const FString& Name);
	void ShowStage();
	/** Shows a small scene of its own instead of a battle. */
	void ShowScene(const TArray<FString>& Map, const TArray<FiveBells::FUnit>& Units);
	void OpenCamp();
	/** The closing scene and the pages after it. Changes nothing in the save, so it can be seen again. */
	void PlayEnding();
	void CampChanged(const FString& What);
	bool Save();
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
