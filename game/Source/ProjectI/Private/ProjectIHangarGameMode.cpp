#include "ProjectIHangarGameMode.h"

#include "ProjectIFirstPersonCharacter.h"

AProjectIHangarGameMode::AProjectIHangarGameMode()
{
	DefaultPawnClass = AProjectIFirstPersonCharacter::StaticClass();
}
