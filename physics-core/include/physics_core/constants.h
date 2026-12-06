#pragma once

// Real-world constants. Every figure here carries its source. Never add one without a citation.
namespace physics_core
{
	// Standard acceleration of gravity, g0. An exact, defined value (not a measurement), adopted
	// by the 3rd General Conference on Weights and Measures (CGPM) in 1901; listed by NIST CODATA
	// as "standard acceleration of gravity". Rocket engineering uses it to convert specific
	// impulse in seconds to exhaust velocity: exhaust velocity = Isp x g0.
	inline constexpr double kStandardGravity = 9.80665; // m/s^2

	// Earth's gravitational parameter GM (gravitational constant x Earth's mass).
	// Source: IERS Conventions (2010), IERS Technical Note 36, Table 1.1,
	// "Geocentric gravitational constant" (TCG-compatible), uncertainty 8e5 m^3/s^2.
	inline constexpr double kEarthGravitationalParameter = 3.986004418e14; // m^3/s^2

	// Earth's equatorial radius.
	// Source: IERS Conventions (2010), IERS Technical Note 36, Table 1.1 (zero-tide value),
	// uncertainty 0.1 m.
	inline constexpr double kEarthEquatorialRadius = 6378136.6; // m
}
