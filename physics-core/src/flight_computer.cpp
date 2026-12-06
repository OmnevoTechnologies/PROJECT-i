#include "physics_core/flight_computer.h"

#include <algorithm>
#include <cmath>

namespace physics_core
{
	void AttitudeEstimator::update(const ImuReading& reading, double dt)
	{
		m_angularVelocity = reading.angularVelocity;
		// Turn the estimate by (turn rate x time), assuming the rate held steady over the tick.
		const double rate = length(reading.angularVelocity);
		if (rate > 0.0)
		{
			const Quat turn = quatFromAxisAngle(reading.angularVelocity / rate, rate * dt);
			m_orientation = normalized(m_orientation * turn);
		}
	}

	FlightComputer::FlightComputer(const FlightComputerSettings& settings, double physicsTimeStep,
	                               Quat initialOrientation, double engineLeverArmX)
		: m_settings(settings), m_estimator(initialOrientation)
	{
		m_command.targetOrientation = normalized(initialOrientation);
		const double physicsRate = 1.0 / physicsTimeStep;
		m_stepsPerTick = std::max(1, static_cast<int>(std::llround(physicsRate / std::max(1, settings.loopRateHz))));
		m_tickSeconds = m_stepsPerTick * physicsTimeStep;
		// An engine behind the centre of mass swings the nose the opposite way to its push;
		// an engine ahead of it swings the nose the same way.
		m_swivelSign = engineLeverArmX < 0.0 ? -1.0 : 1.0;
	}

	ControlInput FlightComputer::update(const ImuReading& reading)
	{
		if (m_stepsUntilTick > 0)
		{
			--m_stepsUntilTick;
			return m_output;
		}
		m_stepsUntilTick = m_stepsPerTick - 1;

		// 1. Estimate: update the belief from the sensor reading.
		m_estimator.update(reading, m_tickSeconds);

		// 2. Error: the rotation that would take the believed orientation to the target,
		//    written as an angle about each of the ship's own axes.
		const Quat est = m_estimator.orientation();
		Quat diff = Quat{est.w, -est.x, -est.y, -est.z} * normalized(m_command.targetOrientation);
		if (diff.w < 0.0)
		{
			diff = diff * -1.0; // take the short way round
		}
		const Vec3 axis{diff.x, diff.y, diff.z};
		const double sine = length(axis);
		m_error = sine > 1e-12 ? axis * (2.0 * std::atan2(sine, diff.w) / sine) : axis * 2.0;

		// 3. Control (PD): push back in proportion to the error (P), and brake in proportion to
		//    how fast the ship is turning (D).
		const Vec3 rate = m_estimator.angularVelocity();
		m_output.throttle = std::clamp(m_command.throttle, 0.0, 1.0);
		m_output.gimbalY = m_swivelSign * (m_settings.gainP * m_error.y - m_settings.gainD * rate.y);
		m_output.gimbalZ = m_swivelSign * (m_settings.gainP * m_error.z - m_settings.gainD * rate.z);
		return m_output;
	}
}
