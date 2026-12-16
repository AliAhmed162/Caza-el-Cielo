#include "MercenaryGameMode.h"
#include "MercenaryCharacter.h"
#include "MercenaryHUD.h"

AMercenaryGameMode::AMercenaryGameMode()
{
	DefaultPawnClass = AMercenaryCharacter::StaticClass();
	HUDClass = AMercenaryHUD::StaticClass();
}
