#pragma once

#include "BattleStage.h"
#include "BattleSave.h"
#include "Campaign.h"
#include "Guide.h"
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Settings.h"
#include "Synth.h"
#include "BattleController.generated.h"

class SBattleHud;
class UInputComponent;

DECLARE_LOG_CATEGORY_EXTERN(LogFiveBells, Log, All);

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
	friend class UReleaseCheck; // opens every battle in turn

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
	TMap<int32, FString> SideTitles; // of the side roads open from this camp, by their place in Data.Sides
	TMap<int32, FString> SideOdds;   // how strong the foes there are, beside those who would go
	FString NextTitle;               // of the chapter after this camp; empty when there is none yet
	FString TitleNote;
	bool bAskNewGame = false; // New game was pressed and the difficulty is being chosen
	TArray<FiveBells::FEndingPage> Pages; // of the ending, the one on screen first
	bool bSmallMap = true;    // the board in the corner
	bool bEyesShut = false;   // for a picture of a blink
	int32 CampTab = 0;        // which page of the camp panel is open: the company, talks, what they carry, side roads
	void ShowCampTab(int32 Tab) { CampTab = Tab; ++CampRevision; }
	int32 CampRevision = 0;   // changes whenever the camp panel must be drawn again
	FiveBells::FSettings Settings;
	bool bSettingsOpen = false; // over whatever screen is showing, which waits
	bool bGuideOpen = false;    // the rules are shown in place of the settings
	bool bGuideAlone = false;   // and were asked for from the game
	int32 GuidePage = 0;
	TArray<FiveBells::FGuidePage> Guide;
	int32 SettingsRow = 0;      // an ESetting, or one past the last for Done
	FString SettingsNote;
	bool bDanger = false;     // every tile the foes could strike next is marked
	bool bAskEndTurn = false; // End turn was pressed while heroes could still act
	bool bAskLeave = false;   // Leave battle was pressed once, and the battle could not be saved
	bool bArtAim = false;     // choosing whom the selected hero's art is for
	bool bPadBar = false; // in battle, the pad is on the row of buttons and not the board

	const FiveBells::FBattle& Battle() const { return Chapter.Battle; }
	const ABattleStage* GetStage() const { return Stage; }
	bool CanUndo() const { return Screen == EScreen::Selected && MoveUndo.IsSet(); }
	bool CanRewind() const { return RewindsLeft > 0 && History.Num() > 0 && (Screen == EScreen::Choosing || Screen == EScreen::Finished); }
	/** The board shows a battle, not the title or the camp. */
	bool IsBattle() const { return Screen != EScreen::Title && Screen != EScreen::Camp && !bAtCamp && !bAtEnding; }
	bool CanContinue() const { return bHasSave; }
	/** The two in a camp talk, or nobody. */
	FString Talker(bool bSecond) const { return bAtCamp && Talkers.Num() == 2 ? Talkers[bSecond ? 1 : 0] : FString(); }
	/** Continue goes back into a battle that was left. */
	bool HasBattle() const { return bHasSave && !LeftBattle.Chapter.IsEmpty(); }
	/** Winning this battle finishes the story. */
	bool IsPartOnly() const { return bPartOnly; }
	bool IsLastBattle() const { return !Data.Ending.After.IsEmpty() && ChapterName == Data.Ending.After; }
	/** Heroes who could still do something this turn. */
	int32 HeroesReady() const;
	/** What a new player should know right now, or nothing. In Lessons.cpp. */
	FString Lesson() const;
	bool CanEndTurn() const { return Screen == EScreen::Choosing || Screen == EScreen::Selected; }

	// Commands, from keys or HUD buttons
	void Confirm();
	void Cancel();
	void WaitHere();
	/** Ends the turn, but asks first if heroes could still act. */
	void AskEndTurn();
	void EndTurn();
	void LookAtTile(FIntPoint P);
	/** How hard it blows here, in metres a second: more among hills and when a Toll is near, little between walls and in fog. */
	double Wind() const;
	void ToggleSmallMap() { bSmallMap = !bSmallMap; }
	void ToggleDanger();
	bool CanUseArt() const { return Screen == EScreen::Selected && Battle().CanUseArt(Selected); }
	/** Uses the selected hero's art, or first asks whom it is for. */
	void UseArt();
	void TurnLeft() { Turn(-1); }
	void TurnRight() { Turn(1); }
	/** Back to the title. The battle waits there; if it could not be saved, this asks once first. */
	void LeaveBattle();
	void Rewind();
	void ToggleAuto();
	void Retry();
	void ContinueGame();
	/** From the title: forgets the battle that was left and begins its chapter again. */
	void StartOver();
	/** Asks how hard the campaign should be. */
	void NewGame();
	void StartNewGame(FiveBells::EDifficulty Difficulty);
	void QuitGame();
	void GoToTitle();
	/** Banks the won battle, then makes camp, or after the last one rings the bell. */
	void MakeCamp();
	void NextPage();
	void Rest();
	void Train(const FString& Hero);
	void Talk(int32 Index);
	void March();
	/** Leaves camp for a side road, and comes back to the same camp if it is given up. */
	void TakeSide(int32 Index);
	void GiveUpSide();
	/** Hands a scroll to the next hero in line, and after the last to nobody. */
	/** Asks the next Traveler along, and after the last nobody. */
	void PassCompanion();
	void PassScroll(FiveBells::EScroll Kind);
	void PickStance(FiveBells::EStance Stance);
	void NextLine();
	/** Moves the camera to the tiles the next Toll has marked. */
	void LookAtToll();
	/** Moves the camera to the next thing the goal needs. */
	void LookAtGoal();
	bool IsAuto() const { return bAuto; }
	void OpenSettings();
	void CloseSettings();
	/** Puts the graphics and text settings into effect. */
	void ApplyLooks();
	/** The rules, over the settings screen and by its keys. Straight from the game it also closes straight back to it. */
	void OpenGuide();
	void ShowGuidePage(int32 Page);
	void StepSetting(FiveBells::ESetting Which, int32 Direction);

	/** A gamepad was used last, not the mouse or keyboard. */
	bool IsPad() const { return bPad; }
	/** The pad is moving between buttons, not over the board. */
	bool IsPadMenu() const;
	/** Swaps the key named at the end of a button's text for the pad's. */
	FString Hint(const FString& Text) const;
	virtual bool InputKey(const FInputKeyEventArgs& Params) override;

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
	float HoldTime = 0.f;  // the board holds still this long after a blow
	bool bEventStarted = false;
	bool bAuto = false;
	bool bResultStoryShown = false;
	int32 StageShown = 1; // the last stage of the goal whose words have been read
	bool bAtCamp = false;
	bool bAtEnding = false;
	bool bPartOnly = false; // the scene closes a part, and camp comes after it
	int32 BellRings = 0; // of the new bell, in this telling of the ending
	bool bHasSave = false;
	FString ChapterName;
	TArray<FString> Talkers; // in the order they speak
	FString SavePath;
	FString BattlePath;
	FiveBells::FBattleSave LeftBattle; // what Continue goes back to, if it names a chapter
	bool bBattleSaved = true;
	FString AfterStory; // announced when a camp scene ends
	TArray<FiveBells::FBattle> History; // the state before each hero action
	TOptional<FiveBells::FBattle> MoveUndo;

	// Settings, in SettingsScreen.cpp
	UPROPERTY()
	TObjectPtr<UInputComponent> SettingsInput;
	FString SettingsPath;
	FIntPoint WindowSize = FIntPoint(1600, 900); // to go back to from full screen
	void LoadSettings();
	void SettingsChanged();
	void ApplyWindow();
	void MoveSettingsRow(int32 Step);
	void PressSetting();
	void SettingUp() { MoveSettingsRow(-1); }
	void SettingDown() { MoveSettingsRow(1); }
	void SettingLess() { bGuideOpen ? ShowGuidePage(GuidePage - 1) : StepSetting(static_cast<FiveBells::ESetting>(SettingsRow), -1); }
	void SettingMore() { bGuideOpen ? ShowGuidePage(GuidePage + 1) : StepSetting(static_cast<FiveBells::ESetting>(SettingsRow), 1); }

	// Gamepad, in PadControls.cpp
	bool bPad = false;
	FVector2D MouseAt = FVector2D::ZeroVector; // when the pad took over
	void BindPad();
	void UsePad(bool bUse);
	void PadTick(float DeltaSeconds);
	void PadMove(FIntPoint Direction);
	void PadTo(FIntPoint Tile);
	FIntPoint PadStart() const;
	void PadHero(int32 Direction);
	void PadPress();
	void PadBack();
	void PadBar();
	void PadUp() { PadMove(FIntPoint(0, -1)); }
	void PadDown() { PadMove(FIntPoint(0, 1)); }
	void PadLeft() { PadMove(FIntPoint(-1, 0)); }
	void PadRight() { PadMove(FIntPoint(1, 0)); }
	void PadNextHero() { PadHero(1); }
	void PadLastHero() { PadHero(-1); }

	// The gamepad's part of the tour below, in PadTour.cpp. Each returns true when it is over.
	int32 TourAt = 0;
	int32 TourActions = 0;
	int32 TourPlace = 0;
	FString TourSave;
	FiveBells::EStance TourStance = FiveBells::EStance::Stone;
	bool bTouredToll = false;
	bool bTouredLook = false;
	bool TourLook();
	bool bTouredArt = false;
	bool TourArt();
	FiveBells::FBattle TourKept;
	double FrameSum = 0.0;
	double FrameWorst = 0.0;
	int32 FrameCount = 0;
	bool bTouredBattle = false;
	bool bTouredAim = false;
	bool bTouredBust = false;
	bool bTouredLeave = false;
	int32 TouredSides = 0;
	TArray<uint8> TourLeft;
	bool TourTitle();
	bool TourToll(); // in BattleControllerFeel.cpp
	bool TourGoal(); // there too
	void LookedAt(FIntPoint Tile); // and there
	bool TourBattle();
	bool TourAim();
	bool TourCamp();
	bool TourRing();
	bool TourStageWords();
	FString TouredStage;
	bool TourEnding();
	bool RunTour(const TArray<TFunction<void()>>& Steps);
	void TourPress(const FKey& Key);
	void TourPutDownPad();
	void TourCheck(const TCHAR* What, bool bOk) const;

	// -AutoShot=<folder>: play by itself, save screenshots, then quit
	FString ShotFolder;
	float ShotClock = 0.f;
	int32 ShotStep = -2;
	int32 ShotTries = 0; // battles of the current chapter the tour has lost

	void Click();
	void RightClick() { Cancel(); }
	/** Back, or settings when there is nothing to go back from. */
	void Escape();
	void ZoomIn() { Zoom(1.f); }
	void ZoomOut() { Zoom(-1.f); }
	void Zoom(float Steps);
	void Turn(int32 Quarters);
	void CycleZoom();
	void ApplyArt(int32 Unit);
	int32 Lively = INDEX_NONE; // the figure that bobs: the one speaking, or the one selected
	float LivelyYaw = 0.f;     // where it looked before it turned to speak
	FString Spoken;            // the line the camera has already turned to
	/** The speaker comes closer, and whoever has the turn does not stand still. */
	void TickLife();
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
	/** The closing scene of the story, or of a part of it. */
	void PlayEnding(const FiveBells::FEnding& Ending);
	/** Once, when the first line of the closing scene has been read. */
	void RingNewBell();
	void GatherEveryone();
	void CampChanged(const FString& What);
	bool Save();
	void Select(int32 Unit);
	void Deselect();
	void Aim(int32 Unit);
	void SaveHistory();
	/** Writes the battle down as it stands, so that it can be left at any moment. */
	void SaveBattle();
	FiveBells::FBattleSave BattleNow() const;
	void ResumeBattle();
	void Play(TArray<FiveBells::FBattleEvent>&& Events);
	/** Shows the current event. Returns true when it has finished. */
	bool ShowEvent(const FiveBells::FBattleEvent& Event, bool bFirst);
	// Implemented in BattleControllerFeel.cpp
	bool ShowRetreat(const FiveBells::FBattleEvent& Event, bool bFirst);
	bool ShowToll(const FiveBells::FBattleEvent& Event, bool bFirst);
	void LandBlow(const FiveBells::FBattleEvent& Blow);
	bool IsShot(const FiveBells::FBattleEvent& Blow) const;
	void StartEventSound(const FiveBells::FBattleEvent& Event);
	void StepSound(int32 Leg);
	void TickSound();
	FiveBells::EAir AirNow() const;
	FiveBells::EMusic WarPiece() const;
	/** The music that belongs to this screen. */
	FiveBells::EMusic PieceNow() const;
	void SetVolumes();
	/** A sample of the effects at their new volume. The music needs none: it is playing. */
	void HearSetting(FiveBells::ESetting Which);
	void StepPlayback(float DeltaSeconds);
	void AfterPlayback();
	void RefreshMarks();
	void Float(int32 Unit, const FString& Text, FLinearColor Color);
	void Announce(const FString& Text);
	/** Hold Shift to fast-forward. */
	float PlaySpeed() const;
	void TakeShots(float DeltaSeconds);
	void Shot(const TCHAR* Name);
};
