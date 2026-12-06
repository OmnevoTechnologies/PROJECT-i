#pragma once

// Gimbal actuator: the machinery that swivels an engine's nozzle to steer the ship.
//
// A real actuator cannot do whatever it is told. It has a furthest angle, a top speed and a
// reaction delay, and this model always applies all three. There is no unlimited mode.
//
// Angles are in radians, in the engine's own frame (+X is the direction the engine pushes):
//   angleZ turns the push from +X towards +Y;
//   angleY turns the push from +X towards -Z.
#include "physics_core/math.h"

#include <cstddef>
#include <vector>

namespace physics_core
{
	struct GimbalLimits
	{
		double range = 0.0; // rad either side of centre, per axis. 0 = a fixed engine
		double rate = 0.0;  // rad/s, top swivel speed. 0 = cannot move
		double delay = 0.0; // s between a command arriving and the nozzle starting to move
	};

	class GimbalActuator
	{
	public:
		// `timeStep` is the fixed interval between calls to update().
		GimbalActuator(const GimbalLimits& limits, double timeStep);

		// Advance one time step towards the commanded angles.
		void update(double commandY, double commandZ);

		double angleY() const { return m_angleY; }
		double angleZ() const { return m_angleZ; }
		const GimbalLimits& limits() const { return m_limits; }

		// Direction the engine pushes, in the engine's own frame, at the current angles.
		Vec3 thrustDirection() const;

	private:
		struct Command
		{
			double y = 0.0;
			double z = 0.0;
		};

		GimbalLimits m_limits;
		double m_maxStep = 0.0;          // furthest the nozzle can move in one time step
		std::vector<Command> m_pipeline; // commands still "in the wires" (the delay)
		std::size_t m_next = 0;
		double m_angleY = 0.0;
		double m_angleZ = 0.0;
	};
}
