#pragma once

// Design stats: the numbers a ship designer shows while a ship is being built. Computed from the
// part list alone; nothing here flies the ship.
#include "physics_core/constants.h"
#include "physics_core/math.h"
#include "physics_core/ship.h"

#include <vector>

namespace physics_core
{
	// Mass, balance point and resistance to turning of a set of parts.
	struct MassSummary
	{
		double mass = 0.0;    // kg
		Vec3 centreOfMass;    // m, ship frame
		Mat3 inertia;         // kg m^2, about the centre of mass, along the ship's axes
	};

	struct StageStats
	{
		int stage = 0;
		double startMass = 0.0;       // kg: this stage full, plus every later stage
		double endMass = 0.0;         // kg: the same with this stage's tanks empty
		double propellantMass = 0.0;  // kg in this stage's tanks
		double thrust = 0.0;          // N, all of this stage's engines at full throttle
		double specificImpulse = 0.0; // s, combined figure for this stage's engines
		double burnTime = 0.0;        // s at full throttle
		double deltaV = 0.0;          // m/s, rocket equation, no gravity or drag losses
		double thrustToWeight = 0.0;  // at ignition, against the reference gravity
	};

	struct ShipStats
	{
		double totalMass = 0.0;      // kg, fully loaded
		double dryMass = 0.0;        // kg, everything except propellant (payload included)
		double propellantMass = 0.0; // kg
		double payloadMass = 0.0;    // kg
		double thrustToWeight = 0.0; // of the first stage to fire, at lift-off
		double totalDeltaV = 0.0;    // m/s, all stages added together
		MassSummary loaded;          // whole ship, tanks full
		MassSummary empty;           // whole ship, tanks empty
		std::vector<StageStats> stages; // in firing order
	};

	// Mass summary of the parts in `ship` with stage >= fromStage. Each tank holds
	// `propellantFraction` of its full load (1 = full, 0 = empty).
	MassSummary computeMassSummary(const Ship& ship, int fromStage = 1, double propellantFraction = 1.0);

	// Mass summary of a ship in flight while stage `firingStage` burns: earlier stages are gone,
	// the firing stage's tanks hold `propellantFraction` of their load, later stages are full.
	MassSummary computeFlightMassSummary(const Ship& ship, int firingStage, double propellantFraction);

	// `referenceGravity` (m/s^2) is what thrust-to-weight is measured against: by default Earth's
	// standard gravity. Pass the Moon's surface gravity to judge a ship lifting off from the Moon.
	ShipStats computeShipStats(const Ship& ship, double referenceGravity = kStandardGravity);
}
