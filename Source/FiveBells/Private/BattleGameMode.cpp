#include "BattleGameMode.h"

#include "BattleController.h"

ABattleGameMode::ABattleGameMode()
{
	PlayerControllerClass = ABattleController::StaticClass();
	DefaultPawnClass = nullptr;
}
