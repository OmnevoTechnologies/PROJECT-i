#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"

#include "ProjectIHangarGameMode.generated.h"

// Game mode for the hangar: the player is on foot (ProjectIFirstPersonCharacter).
UCLASS()
class PROJECTI_API AProjectIHangarGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AProjectIHangarGameMode();
};
