#include "ProjectIPhysicsTestDrop.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "ProjectIPhysicsAdapter.h"
#include "UObject/ConstructorHelpers.h"

THIRD_PARTY_INCLUDES_START
#include "physics_core/constants.h"
#include "physics_core/rigid_body.h"
THIRD_PARTY_INCLUDES_END

DEFINE_LOG_CATEGORY_STATIC(LogProjectITestDrop, Log, All);

namespace
{
	// The engine's basic cube is 100 cm on each side with its pivot in the middle.
	constexpr double CubeHalfHeightCm = 50.0;
	// Never turn more than this much real time into physics in one frame, so a long hitch
	// (loading, a breakpoint) does not make the game try to catch up all at once.
	constexpr double MaxCatchUpSeconds = 0.25;
	// How long the cube rests on the floor before the next drop.
	constexpr double RestOnFloorSeconds = 3.0;
	constexpr int32 ReadoutKey = 0x5052; // fixed key so the on-screen line updates in place
}

AProjectIPhysicsTestDrop::AProjectIPhysicsTestDrop()
{
	PrimaryActorTick.bCanEverTick = true;

	Cube = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Cube"));
	RootComponent = Cube;
	// Moved only by the physics core: Unreal's own physics and collision stay out of it.
	Cube->SetSimulatePhysics(false);
	Cube->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Cube->SetMobility(EComponentMobility::Movable);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Cube->SetStaticMesh(CubeMesh.Object);
	}
	// Orange, like the build pad, so it stands out against the white walls.
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Orange(TEXT("/Game/Materials/MI_BuildPad.MI_BuildPad"));
	if (Orange.Succeeded())
	{
		Cube->SetMaterial(0, Orange.Object);
	}
}

// Defined here, where physics_core::Simulation is a complete type.
AProjectIPhysicsTestDrop::~AProjectIPhysicsTestDrop() = default;

void AProjectIPhysicsTestDrop::BeginPlay()
{
	Super::BeginPlay();
	StartLocation = GetActorLocation();
	Phase = EPhase::Waiting;
	PhaseTimer = 0.0;
}

void AProjectIPhysicsTestDrop::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Simulation.reset();
	Super::EndPlay(EndPlayReason);
}

void AProjectIPhysicsTestDrop::StartDrop()
{
	// A plain falling body: Earth's gravity from the core's cited constants, no engine. The core
	// has no air yet, so there is no drag.
	physics_core::SimulationConfig Config;
	Config.gravitationalParameter = physics_core::kEarthGravitationalParameter;

	physics_core::RigidBodyState Initial;
	Initial.position = ProjectIPhysics::ToCorePosition(StartLocation);
	Initial.orientation = ProjectIPhysics::ToCoreRotation(GetActorQuat());

	Simulation = std::make_unique<physics_core::Simulation>(Config, Initial);
	SetActorLocation(StartLocation);
	UnsteppedTime = 0.0;
	++DropCount;
	Phase = EPhase::Falling;
	PhaseTimer = 0.0;
	UE_LOG(LogProjectITestDrop, Log, TEXT("Drop %d: released at rest, %.2f m above the floor."),
		DropCount, ProjectIPhysics::CentimetresToMetres(StartLocation.Z - CubeHalfHeightCm - FloorHeightCm));
}

void AProjectIPhysicsTestDrop::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	PhaseTimer += DeltaSeconds;

	switch (Phase)
	{
	case EPhase::Waiting:
		if (PhaseTimer >= WaitBeforeDropSeconds)
		{
			StartDrop();
		}
		break;

	case EPhase::Landed:
		if (PhaseTimer >= RestOnFloorSeconds)
		{
			StartDrop();
		}
		break;

	case EPhase::Falling:
	{
		// The core advances in fixed steps (1/400 s) whatever the frame rate. The game only
		// decides how many steps fit into the time that has passed.
		const double Step = Simulation->config().timeStep;
		UnsteppedTime += FMath::Min(static_cast<double>(DeltaSeconds), MaxCatchUpSeconds);
		while (UnsteppedTime >= Step)
		{
			const physics_core::RigidBodyState Before = Simulation->state();
			Simulation->step(0.0);
			UnsteppedTime -= Step;

			const FVector Where = ProjectIPhysics::FromCorePosition(Simulation->state().position);
			if (Where.Z - CubeHalfHeightCm <= FloorHeightCm)
			{
				// Reached the floor during this step. The core has no ground contact, so the
				// game simply stops here, showing the last position the core gave above the floor.
				SetActorLocation(ProjectIPhysics::FromCorePosition(Before.position));
				Phase = EPhase::Landed;
				PhaseTimer = 0.0;
				UE_LOG(LogProjectITestDrop, Log, TEXT("Drop %d: reached the floor after %.3f s at %.2f m/s."),
					DropCount, Simulation->time(), physics_core::length(Simulation->state().velocity));
				break;
			}
		}
		if (Phase == EPhase::Falling)
		{
			SetActorLocation(ProjectIPhysics::FromCorePosition(Simulation->state().position));
		}
		break;
	}
	}

	ShowReadout();
}

void AProjectIPhysicsTestDrop::ShowReadout() const
{
	if (!GEngine)
	{
		return;
	}

	FString Text;
	if (!Simulation || Phase == EPhase::Waiting)
	{
		Text = FString::Printf(TEXT("Physics core drop test: releasing in %.1f s"),
			FMath::Max(0.0, WaitBeforeDropSeconds - PhaseTimer));
	}
	else
	{
		// Every number comes from the core's state; only the height goes through the adapter.
		const physics_core::RigidBodyState& State = Simulation->state();
		const double HeightM = ProjectIPhysics::CentimetresToMetres(
			ProjectIPhysics::FromCorePosition(State.position).Z - CubeHalfHeightCm - FloorHeightCm);
		const double SpeedMps = physics_core::length(State.velocity);
		Text = FString::Printf(TEXT("Physics core drop test %d: time %.2f s   height %.1f m   speed %.2f m/s%s"),
			DropCount, Simulation->time(), FMath::Max(0.0, HeightM), SpeedMps,
			Phase == EPhase::Landed ? TEXT("   (landed)") : TEXT(""));
	}
	GEngine->AddOnScreenDebugMessage(ReadoutKey, 0.5f, FColor::Orange, Text);
}
