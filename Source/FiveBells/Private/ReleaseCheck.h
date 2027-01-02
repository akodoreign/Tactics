#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ReleaseCheck.generated.h"

class ABattleController;
class FPeakListener;

/**
 * Lets a packaged game check itself, since a shipping build has no log and no tests. It exists only when the game is
 * started with -ReleaseCheck=<file>, and writes "ok" or "FAILED" lines there. Scripts\Package.ps1 starts it twice, the
 * second time to see that the save is still there. It plays with the real save path, so it refuses to run without
 * -UserDir, which keeps it away from the player's own saves.
 */
UCLASS()
class UReleaseCheck : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UReleaseCheck, STATGROUP_Tickables); }

private:
	int32 Step = 0;
	int32 Tries = 0;
	bool bBattleSeen = false;
	TArray<FString> Ways; // every battle, for -EveryBattle
	int32 Way = 0;
	bool bBattleShot = false;
	double BattleSince = 0.0;
	double Since = 0.0;
	FString File;
	TSharedPtr<FPeakListener, ESPMode::ThreadSafe> Listener;

	void Check(const FString& What, bool bOk) const;
	void Next();
	void CheckData(const ABattleController& Game);
	void Shot(const TCHAR* Name) const;
};
