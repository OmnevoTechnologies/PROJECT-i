#include "ProjectIGameMode.h"

#include "ProjectITestFlightPawn.h"

AProjectIGameMode::AProjectIGameMode()
{
	DefaultPawnClass = AProjectITestFlightPawn::StaticClass();
}
