// ============================================================================
// MercenaryGameMode.cpp — Assigns Default Pawn and HUD Classes
// ============================================================================
#include "MercenaryGameMode.h"
#include "MercenaryCharacter.h"
#include "MercenaryHUD.h"

AMercenaryGameMode::AMercenaryGameMode()
{
	// Spawn the Military Mercenary Bandit character as the player pawn
	DefaultPawnClass = AMercenaryCharacter::StaticClass();

	// Attach the custom Canvas tactical HUD renderer to the player viewport
	HUDClass = AMercenaryHUD::StaticClass();
}
