#pragma once

// Sensors: how the flight computer learns about the ship. A sensor reads the TRUE state and
// reports what it measured. The flight computer only ever sees these reports, never the truth.
//
// The gyro model has five imperfections, each off when its setting is 0:
//   sample rate  - it reports only so many times a second, repeating the last value in between;
//   noise        - every reading jitters randomly around the real value;
//   bias         - a small constant error, different every flight, plus a slow random wander;
//   resolution   - readings come in steps, like a ruler with only centimetre marks;
//   range        - turning faster than its limit just reads as the limit.
// With every setting at 0 the gyro is perfect: the reading equals the truth.
#include "physics_core/gust.h" // SeededRandom
#include "physics_core/math.h"
#include "physics_core/rigid_body.h"

#include <cstdint>

namespace physics_core
{
	// One reading from a gyro: how fast the ship is turning about each of its own axes.
	struct ImuReading
	{
		Vec3 angularVelocity; // rad/s, body frame
	};

	struct ImuSettings
	{
		double sampleRateHz = 0.0;  // readings per second. 0 = every physics step
		double noiseDensity = 0.0;  // rad/s per square-root-hertz (white noise; "angle random walk")
		double biasSigma = 0.0;     // rad/s: typical size of the constant error, drawn once per flight
		double biasWalk = 0.0;      // rad/s per square-root-second: how fast the bias wanders
		double resolution = 0.0;    // rad/s: size of one step in the reading. 0 = perfectly fine
		double range = 0.0;         // rad/s: largest turn rate it can report. 0 = no limit
	};

	class ImuSensor
	{
	public:
		// A perfect sensor.
		ImuSensor() = default;
		// `physicsTimeStep`: the interval between calls to read(). `seed` fixes all the randomness.
		ImuSensor(const ImuSettings& settings, double physicsTimeStep, std::uint64_t seed);

		// Call once per physics step. Returns the sensor's current report.
		ImuReading read(const RigidBodyState& truth);

		// The most recent report, without taking a new one.
		const ImuReading& lastReading() const { return m_reading; }

		// The sensor's hidden error right now, rad/s. For tests and displays only.
		Vec3 bias() const { return m_bias; }
		const ImuSettings& settings() const { return m_settings; }

	private:
		double gaussian();

		ImuSettings m_settings;
		SeededRandom m_random{0};
		int m_stepsPerSample = 1;
		int m_stepsUntilSample = 0;
		double m_sampleSeconds = 0.0;
		double m_noiseSigma = 0.0; // rad/s per reading
		Vec3 m_bias;
		ImuReading m_reading;
	};
}
