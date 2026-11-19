#pragma once

namespace physics_core
{
	// Version of the physics core library, e.g. "0.1.0".
	const char* version();

	// Default physics rate: the simulation advances in fixed steps of 1/400 s, whatever the
	// game's frame rate. 400 divides evenly by flight-computer rates of 20, 100 and 400 Hz.
	inline constexpr int kDefaultPhysicsRateHz = 400;
	inline constexpr double kDefaultTimeStepSeconds = 1.0 / kDefaultPhysicsRateHz;
}
