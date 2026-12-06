#pragma once

// RigidBody: the TRUE state of one ship, and the rules for how it moves.
//
// Step 2 scope: one ship, one gravitating body fixed at the world origin, one engine pushing
// straight through the centre of mass. Gimbals and off-centre thrust (torque from engines) arrive
// in step 5; mass properties computed from parts arrive in step 3.
//
// Conventions
//   World frame: inertial (not rotating), origin at the centre of the gravitating body.
//   Body frame:  fixed to the ship, origin at its centre of mass, +X pointing out of the nose.
//                The engine pushes the ship along body +X.
//   Units:       metres, kilograms, seconds, newtons, radians.
#include "physics_core/math.h"
#include "physics_core/version.h"

#include <cstdint>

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

	// One ship flying. Holds no global state: two Simulations never affect each other.
	class Simulation
	{
	public:
		Simulation(const SimulationConfig& config, const RigidBodyState& initialState);

		// Advance exactly one fixed time step.
		//   throttle: 0 (off) to 1 (full); values outside are clamped.
		//   loads:    extra force and torque held constant over the step.
		void step(double throttle, const ExternalLoads& loads = {});

		const RigidBodyState& state() const { return m_state; }
		const SimulationConfig& config() const { return m_config; }

		std::int64_t stepCount() const { return m_stepCount; }
		// Elapsed time, computed from the step count so it never accumulates rounding error.
		double time() const { return static_cast<double>(m_stepCount) * m_config.timeStep; }
		double totalMass() const { return m_config.mass.dryMass + m_state.propellantMass; }
		// Thrust actually delivered during the most recent step, N (0 once the tanks are empty).
		double lastThrust() const { return m_lastThrust; }

	private:
		SimulationConfig m_config;
		RigidBodyState m_state;
		std::int64_t m_stepCount = 0;
		double m_lastThrust = 0.0;
	};
}
