#pragma once

// Sensors: how the flight computer learns about the ship. A sensor reads the TRUE state and
// reports what it measured. The flight computer only ever sees these reports, never the truth.
//
// Step 6 has one mode, "perfect": the report equals the truth. Step 8 adds resolution, noise,
// drift, range limits and sample rate.
#include "physics_core/math.h"
#include "physics_core/rigid_body.h"

namespace physics_core
{
	// One reading from a gyro: how fast the ship is turning about each of its own axes.
	struct ImuReading
	{
		Vec3 angularVelocity; // rad/s, body frame
	};

	class ImuSensor
	{
	public:
		ImuReading read(const RigidBodyState& truth) const { return {truth.angularVelocity}; }
	};
}
