#pragma once

// B3 test object: a 1 m cube moved ONLY by the physics core. It proves the core and the adapter
// work inside the game. See docs/b3-physics-adapter.md, stage 4.
//
// Place it in a level at the height to drop from. When Play starts it waits a moment, then the
// core lets it fall under Earth's gravity; the game just shows where the core says it is. At the
// floor it stops (the core has no ground contact yet), waits, and drops again.
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include <memory>

THIRD_PARTY_INCLUDES_START
#include "physics_core/rigid_body.h"
THIRD_PARTY_INCLUDES_END

#include "ProjectIPhysicsTestDrop.generated.h"

class UStaticMeshComponent;

UCLASS()
class PROJECTIPHYSICS_API AProjectIPhysicsTestDrop : public AActor
{
	GENERATED_BODY()

public:
	AProjectIPhysicsTestDrop();
	virtual ~AProjectIPhysicsTestDrop() override;

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, Category = "Test Drop")
	TObjectPtr<UStaticMeshComponent> Cube;

	// Seconds to wait before each drop, so the player has time to look up.
	UPROPERTY(EditAnywhere, Category = "Test Drop", meta = (ClampMin = "0"))
	float WaitBeforeDropSeconds = 3.0f;

	// Height of the hangar floor, Unreal units (cm). The cube stops when its bottom reaches it.
	UPROPERTY(EditAnywhere, Category = "Test Drop")
	float FloorHeightCm = 0.0f;

private:
	enum class EPhase { Waiting, Falling, Landed };

	void StartDrop();
	void ShowReadout() const;

	FVector StartLocation = FVector::ZeroVector;
	std::unique_ptr<physics_core::Simulation> Simulation;
	EPhase Phase = EPhase::Waiting;
	double PhaseTimer = 0.0;       // s, real time in the current phase
	double UnsteppedTime = 0.0;    // s of real time not yet turned into fixed physics steps
	int32 DropCount = 0;
};
