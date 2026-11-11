#pragma once

#include "ShipCore/Catalog.h"
#include "ShipCore/ShipCoreApi.h"
#include "ShipCore/ShipDesign.h"

#include <string>
#include <vector>

namespace shipcore
{
	// ---------------------------------------------------------------------------------------------
	// Planar flight around a body, in a non-rotating frame centred on the body.
	// Models gravity (inverse square), thrust that varies with ambient pressure, propellant burn-off
	// and exponential-atmosphere drag. The ship's attitude is set directly by a pitch angle:
	// 0 = straight up, 90 degrees = horizontal, flying "downrange".
	// ---------------------------------------------------------------------------------------------
	class SHIPCORE_API FlightSim
	{
	public:
		FlightSim(const ShipStats& stats, const Body& launchBody);

		void setThrottle(double value);          // 0..1
		void setPitch(double radians);           // from local vertical toward downrange
		void step(double dt);                    // advances time; substeps internally

		double time() const { return m_time; }
		double altitude() const;
		double speed() const;
		double radialVelocity() const;           // + = climbing
		double horizontalVelocity() const;       // + = downrange
		double downrange() const;                // m of surface arc from the pad
		double mass() const;
		double propellantRemaining() const;
		double propellantFraction() const;
		double throttle() const { return m_throttle; }
		double pitch() const { return m_pitch; }
		double currentThrust() const;            // N at the current throttle and altitude
		double currentAcceleration() const;      // m/s^2 from thrust alone
		double localGravity() const;             // m/s^2

		// Osculating orbit; apoapsis is +infinity on an escape trajectory.
		double apoapsisAltitude() const;
		double periapsisAltitude() const;

		bool hasLaunched() const { return m_launched; }
		bool hasCrashed() const { return m_crashed; }
		bool hasLanded() const { return m_landed; }
		bool isInStableOrbit() const;

		const Body& body() const { return m_body; }

	private:
		struct EngineGroup
		{
			double thrustVacuum = 0.0;
			double massFlow = 0.0;
			double exitArea = 0.0;
			double propellant = 0.0;
		};

		struct State
		{
			double x, y, vx, vy;
		};

		State derivative(const State& s, double massNow) const;
		void substep(double dt);
		void orbit(double& outPeriapsisRadius, double& outApoapsisRadius) const;

		Body m_body;
		double m_dryMass = 0.0;
		double m_initialPropellant = 0.0;
		double m_dragArea = 0.0; // Cd * A, m^2
		std::vector<EngineGroup> m_groups;

		State m_state{};
		double m_time = 0.0;
		double m_throttle = 0.0;
		double m_pitch = 0.0;
		bool m_launched = false;
		bool m_crashed = false;
		bool m_landed = false;
	};

	struct AscentProfile
	{
		double targetAltitude = 200e3;     // m, apoapsis to raise, then circularise at
		double turnStartAltitude = 1000.0; // m, start pitching over
		double turnEndAltitude = 70e3;     // m, fully horizontal by here
		double maxAccelerationG = 4.0;     // throttle back to stay under this (in Earth g)
		double timeLimit = 3600.0;         // s
		double sampleInterval = 1.0;       // s between trajectory samples
	};

	// Sensible defaults for a body: high and slow on Earth, low and quick on the Moon.
	SHIPCORE_API AscentProfile defaultAscentProfile(const Body& body);

	struct FlightSample
	{
		double time;
		double altitude;
		double downrange;
		double speed;
	};

	struct FlightReport
	{
		bool reachedOrbit = false;
		std::string outcome;
		double time = 0.0;
		double maxAltitude = 0.0;
		double apoapsisAltitude = 0.0;
		double periapsisAltitude = 0.0;
		double propellantRemaining = 0.0; // kg
		std::vector<FlightSample> samples;
	};

	// Flies the ship with a gravity-turn autopilot: climb, pitch over, coast to apoapsis, circularise.
	SHIPCORE_API FlightReport runAutopilotAscent(const ShipStats& stats, const Body& body, const AscentProfile& profile);
}
