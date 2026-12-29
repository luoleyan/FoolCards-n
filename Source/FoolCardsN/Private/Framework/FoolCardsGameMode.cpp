#include "Framework/FoolCardsGameMode.h"
#include "Framework/FoolCardsPlayerController.h"

AFoolCardsGameMode::AFoolCardsGameMode()
{
	PlayerControllerClass = AFoolCardsPlayerController::StaticClass();
	DefaultPawnClass = nullptr;
}
