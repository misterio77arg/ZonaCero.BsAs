#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"

DECLARE_LOG_CATEGORY_EXTERN(LogZonaCero, Log, All);

/** Canal de los golpes y disparos ("Arma" en Project Settings > Collision). Choca con paredes y zombies. */
inline constexpr ECollisionChannel ECC_Weapon = ECC_GameTraceChannel1;

/** Canal de lo que se puede agarrar o revisar ("Interactuar"). Las paredes lo tapan; los zombies, no. */
inline constexpr ECollisionChannel ECC_Interact = ECC_GameTraceChannel2;
