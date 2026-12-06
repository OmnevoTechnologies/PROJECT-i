#pragma once

// RigidBody: the TRUE state of one ship, and the rules for how it moves.
//
// One ship and one gravitating body fixed at the world origin. A Simulation can be built two ways:
//   - from a simple config: one fixed engine pushing straight through the centre of mass, with a
//     constant resistance to turning (used by the basic tests);
//   - from a Ship (a list of parts): every engine pushes at its real position and can swivel, and
//     mass, balance point and resistance to turning are recomputed as the tanks drain.
//
// Conventions
//   World frame: inertial (not rotating), origin at the centre of the gravitating body.
//   Body frame:  fixed to the ship, origin at its centre of mass, +X pointing out of the nose.
//                A ship built from parts keeps the axes of its ship file, moved to the
//                centre of mass.
//   Units:       metres, kilograms, seconds, newtons, radians.
#include "physics_core/gimbal.h"
#include "physics_core/math.h"
#include "physics_core/ship.h"
#include "physics_core/ship_stats.h"
#include "physics_core/version.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace physics_core
{
	// Everything that changes during flight.
	struct RigidBodyState
	{
		Vec3 position;            // m, world frame
		Vec3 velocity;            // m/s, world frame
		Quat orientation;         // body frame -> world frame
		Vec3 angularVelocity;     // rad/s, body frame (spin)
		double propellantMass = 0.0; // kg remaining
	};

	// What the ship is made of. In step 3 these are computed from the ship's parts.
	struct MassProperties
	{
		double dryMass = 1.0; // kg, everything except propellant
		// Moments of inertia about the body X, Y and Z axes, kg m^2. Step 2 keeps them constant
		// during a burn; step 3 recomputes them as the tanks empty.
		Vec3 principalInertia{1.0, 1.0, 1.0};
	};

	// One engine, fixed along the body +X axis.
	struct Engine
	{
		double maxThrust = 0.0;       // N at full throttle
		double specificImpulse = 1.0; // s
	};

	// An extra push applied from outside (used by tests now, by wind gusts and gimbals later).
	struct ExternalLoads
	{
		Vec3 force;  // N, world frame, acting at the centre of mass
		Vec3 torque; // N m, body frame
	};

	// The loads made by a force acting at a point on the ship rather than at its centre of mass:
	// the same force, plus the torque (twist) from its lever arm.
	ExternalLoads forceAtBodyPoint(Vec3 forceBody, Vec3 pointBody, Quat orientation);

	// Gravitational acceleration at `position` from a body of gravitational parameter
	// `gravitationalParameter` (m^3/s^2) at the origin. Inverse-square law.
	Vec3 gravityAcceleration(Vec3 position, double gravitationalParameter);

	struct SimulationConfig
	{
		double timeStep = kDefaultTimeStepSeconds; // s, fixed
		double gravitationalParameter = 0.0;       // m^3/s^2 of the body at the origin; 0 = none
		MassProperties mass;
		Engine engine;
	};

	// What the flight computer (or a test) asks of the ship for one time step.
	struct ControlInput
	{
		double throttle = 0.0; // 0 (off) to 1 (full)
		// Requested swivel angles, rad, sent to every engine. See gimbal.h for the directions.
		// The engines get there only as fast and as far as their actuators allow.
		double gimbalY = 0.0;
		double gimbalZ = 0.0;
	};

	struct ShipSimulationConfig
	{
		double timeStep = kDefaultTimeStepSeconds; // s, fixed
		double gravitationalParameter = 0.0;       // m^3/s^2 of the body at the origin; 0 = none
		int firingStage = 1;                       // earlier stages are treated as already dropped
		std::uint64_t seed = 0;                    // fixes all randomness (sensor noise) for this flight
		int telemetryRateHz = 50;                  // packets per second per stream; must divide the physics rate
	};

	// One ship flying. Holds no global state: two Simulations never affect each other.
	class Simulation
	{
	public:
		Simulation(const SimulationConfig& config, const RigidBodyState& initialState);

		// Fly a ship built from parts. `initialState.position` is the ship's centre of mass, and
		// `initialState.propellantMass` is ignored: the firing stage starts with full tanks.
		Simulation(const Ship& ship, const ShipSimulationConfig& config, const RigidBodyState& initialState);

		// Advance exactly one fixed time step.
		//   throttle: 0 (off) to 1 (full); values outside are clamped.
		//   loads:    extra force and torque held constant over the step.
		void step(double throttle, const ExternalLoads& loads = {});
		void step(const ControlInput& input, const ExternalLoads& loads = {});

		const RigidBodyState& state() const { return m_state; }
		const SimulationConfig& config() const { return m_config; }

		std::int64_t stepCount() const { return m_stepCount; }
		// Elapsed time, computed from the step count so it never accumulates rounding error.
		double time() const { return static_cast<double>(m_stepCount) * m_config.timeStep; }
		double totalMass() const { return m_dryMass + m_state.propellantMass; }
		// Thrust actually delivered during the most recent step, N (0 once the tanks are empty).
		double lastThrust() const { return m_lastThrust; }

		// Mass, balance point (ship frame) and resistance to turning right now.
		MassSummary massSummary() const;
		// Engines of the firing stage, and where each nozzle is actually pointing.
		std::size_t engineCount() const { return m_engines.size(); }
		const GimbalActuator& gimbal(std::size_t engineIndex) const { return m_engines[engineIndex].actuator; }

	private:
		struct EngineUnit
		{
			Vec3 position;      // m, ship frame
			Quat orientation;   // engine frame -> ship frame
			double maxThrust = 0.0;
			double specificImpulse = 1.0;
			GimbalActuator actuator;
		};

		SimulationConfig m_config;
		bool m_fromShip = false;
		Ship m_ship;
		int m_firingStage = 1;
		double m_dryMass = 0.0;          // kg: everything on board except the firing stage's propellant
		double m_fullPropellant = 0.0;   // kg in the firing stage's tanks when full
		std::vector<EngineUnit> m_engines;
		RigidBodyState m_state;
		std::int64_t m_stepCount = 0;
		double m_lastThrust = 0.0;
	};
}
