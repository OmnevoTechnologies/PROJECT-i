#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"

#include "ProjectIGameMode.generated.h"

// Default game mode: spawns the player as an ProjectITestFlightPawn.
// For a pawn with a mesh and input assets assigned, make a Blueprint of ProjectITestFlightPawn and set it
// as Default Pawn Class on a Blueprint of this game mode.
UCLASS()
class PROJECTI_API AProjectIGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AProjectIGameMode();
};
