#include "Modules/ModuleManager.h"

THIRD_PARTY_INCLUDES_START
#include "physics_core/version.h"
THIRD_PARTY_INCLUDES_END

DEFINE_LOG_CATEGORY_STATIC(LogProjectIPhysics, Log, All);

// Loads with the game. On start-up it asks the physics core for its version, which proves the
// library is linked in and callable.
class FProjectIPhysicsModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		UE_LOG(LogProjectIPhysics, Log, TEXT("Physics core %hs linked (physics rate %d Hz)."),
			physics_core::version(), physics_core::kDefaultPhysicsRateHz);
	}
};

IMPLEMENT_MODULE(FProjectIPhysicsModule, ProjectIPhysics);
