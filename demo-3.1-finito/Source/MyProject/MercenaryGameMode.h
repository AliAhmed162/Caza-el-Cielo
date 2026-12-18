// ============================================================================
// MercenaryGameMode.h — Core Game Mode Ruleset
// Project: Caza el Cielo ("Hunt the Sky")
//
// Defines the default player character (AMercenaryCharacter) and tactical HUD
// renderer (AMercenaryHUD) spawned automatically when the level loads.
// ============================================================================
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MercenaryGameMode.generated.h"

UCLASS()
class MYPROJECT_API AMercenaryGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMercenaryGameMode();
};
