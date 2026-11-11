#include "ShipCore/FlightSim.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <sstream>

namespace shipcore
{
	namespace flight_detail
	{
		constexpr double kHalfPi = 1.57079632679489661923;
		constexpr double kDragCoefficient = 0.5;
		constexpr double kMaxSubstep = 0.02; // s
		constexpr double kCrashSpeed = 3.0;  // m/s; touching down faster than this is a crash

		std::string km(double metres)
		{
			if (!std::isfinite(metres)) return "escape";
			std::ostringstream out;
			out.setf(std::ios::fixed);
			out.precision(1);
			out << metres / 1000.0 << " km";
			return out.str();
		}
	}

	FlightSim::FlightSim(const ShipStats& stats, const Body& launchBody)
		: m_body(launchBody)
	{
		using namespace flight_detail;
		m_dryMass = stats.dryMass;
		m_dragArea = kDragCoefficient * 3.14159265358979323846 * stats.maxRadius * stats.maxRadius;

		// One group per propellant, so each group's engines stop when its own tanks run dry.
		// ShipStats::engineGroups is built in the same order as ShipStats::propellant.
		for (size_t i = 0; i < stats.propellant.size() && i < stats.engineGroups.size(); ++i)
		{
			EngineGroup group;
			group.propellant = stats.propellant[i].mass;
			group.thrustVacuum = stats.engineGroups[i].thrustVacuum;
			group.massFlow = stats.engineGroups[i].massFlow;
			group.exitArea = stats.engineGroups[i].exitArea;
			m_groups.push_back(group);
			m_initialPropellant += group.propellant;
		}

		m_state = {0.0, m_body.radius, 0.0, 0.0};
	}

	void FlightSim::setThrottle(double value)
	{
		m_throttle = (std::min)(1.0, (std::max)(0.0, value));
	}

	void FlightSim::setPitch(double radians)
	{
		m_pitch = radians;
	}

	double FlightSim::altitude() const
	{
		return std::sqrt(m_state.x * m_state.x + m_state.y * m_state.y) - m_body.radius;
	}

	double FlightSim::speed() const
	{
		return std::sqrt(m_state.vx * m_state.vx + m_state.vy * m_state.vy);
	}

	double FlightSim::radialVelocity() const
	{
		const double r = std::sqrt(m_state.x * m_state.x + m_state.y * m_state.y);
		return (m_state.x * m_state.vx + m_state.y * m_state.vy) / r;
	}

	double FlightSim::horizontalVelocity() const
	{
		// Downrange is clockwise when viewed from +Z: horizontal unit = (up.y, -up.x).
		const double r = std::sqrt(m_state.x * m_state.x + m_state.y * m_state.y);
		return (m_state.vx * m_state.y - m_state.vy * m_state.x) / r;
	}

	double FlightSim::downrange() const
	{
		return std::atan2(m_state.x, m_state.y) * m_body.radius;
	}

	double FlightSim::propellantRemaining() const
	{
		double total = 0.0;
		for (const EngineGroup& g : m_groups) total += g.propellant;
		return total;
	}

	double FlightSim::propellantFraction() const
	{
		return m_initialPropellant > 0.0 ? propellantRemaining() / m_initialPropellant : 0.0;
	}

	double FlightSim::mass() const
	{
		return m_dryMass + propellantRemaining();
	}

	double FlightSim::currentThrust() const
	{
		const double ambient = m_body.pressureAt(altitude());
		double thrust = 0.0;
		for (const EngineGroup& g : m_groups)
		{
			if (g.propellant > 0.0 && m_throttle > 0.0)
			{
				thrust += (std::max)(0.0, m_throttle * g.thrustVacuum - ambient * g.exitArea);
			}
		}
		return thrust;
	}

	double FlightSim::currentAcceleration() const
	{
		return currentThrust() / mass();
	}

	double FlightSim::localGravity() const
	{
		const double r = altitude() + m_body.radius;
		return m_body.gravParameter / (r * r);
	}

	FlightSim::State FlightSim::derivative(const State& s, double massNow) const
	{
		const double r2 = s.x * s.x + s.y * s.y;
		const double r = std::sqrt(r2);
		const double upX = s.x / r, upY = s.y / r;
		const double horizX = upY, horizY = -upX;

		const double gravity = m_body.gravParameter / r2;
		double ax = -gravity * upX;
		double ay = -gravity * upY;

		// Thrust along the commanded attitude.
		const double alt = r - m_body.radius;
		const double ambient = m_body.pressureAt(alt);
		double thrust = 0.0;
		for (const EngineGroup& g : m_groups)
		{
			if (g.propellant > 0.0 && m_throttle > 0.0)
			{
				thrust += (std::max)(0.0, m_throttle * g.thrustVacuum - ambient * g.exitArea);
			}
		}
		const double dirX = upX * std::cos(m_pitch) + horizX * std::sin(m_pitch);
		const double dirY = upY * std::cos(m_pitch) + horizY * std::sin(m_pitch);
		ax += thrust / massNow * dirX;
		ay += thrust / massNow * dirY;

		// Drag opposes velocity.
		const double v = std::sqrt(s.vx * s.vx + s.vy * s.vy);
		const double rho = m_body.airDensityAt(alt);
		if (rho > 0.0 && v > 0.0)
		{
			const double dragAccel = 0.5 * rho * v * v * m_dragArea / massNow;
			ax -= dragAccel * s.vx / v;
			ay -= dragAccel * s.vy / v;
		}

		return {s.vx, s.vy, ax, ay};
	}

	void FlightSim::substep(double dt)
	{
		using namespace flight_detail;
		const double massNow = mass();

		if (!m_launched)
		{
			// On the pad: wait until thrust beats weight.
			const double net = currentThrust() / massNow - localGravity();
			if (net <= 0.0)
			{
				for (EngineGroup& g : m_groups)
				{
					if (g.propellant > 0.0) g.propellant = (std::max)(0.0, g.propellant - m_throttle * g.massFlow * dt);
				}
				m_time += dt;
				return;
			}
			m_launched = true;
		}

		// Classic RK4 with the control and mass held over the substep.
		const State s0 = m_state;
		const State k1 = derivative(s0, massNow);
		const State s1{s0.x + 0.5 * dt * k1.x, s0.y + 0.5 * dt * k1.y, s0.vx + 0.5 * dt * k1.vx, s0.vy + 0.5 * dt * k1.vy};
		const State k2 = derivative(s1, massNow);
		const State s2{s0.x + 0.5 * dt * k2.x, s0.y + 0.5 * dt * k2.y, s0.vx + 0.5 * dt * k2.vx, s0.vy + 0.5 * dt * k2.vy};
		const State k3 = derivative(s2, massNow);
		const State s3{s0.x + dt * k3.x, s0.y + dt * k3.y, s0.vx + dt * k3.vx, s0.vy + dt * k3.vy};
		const State k4 = derivative(s3, massNow);
		m_state.x += dt / 6.0 * (k1.x + 2.0 * k2.x + 2.0 * k3.x + k4.x);
		m_state.y += dt / 6.0 * (k1.y + 2.0 * k2.y + 2.0 * k3.y + k4.y);
		m_state.vx += dt / 6.0 * (k1.vx + 2.0 * k2.vx + 2.0 * k3.vx + k4.vx);
		m_state.vy += dt / 6.0 * (k1.vy + 2.0 * k2.vy + 2.0 * k3.vy + k4.vy);

		for (EngineGroup& g : m_groups)
		{
			if (g.propellant > 0.0) g.propellant = (std::max)(0.0, g.propellant - m_throttle * g.massFlow * dt);
		}
		m_time += dt;

		// Ground contact.
		if (altitude() <= 0.0)
		{
			const double impact = speed();
			const double r = m_body.radius;
			const double len = std::sqrt(m_state.x * m_state.x + m_state.y * m_state.y);
			m_state.x *= r / len;
			m_state.y *= r / len;
			m_state.vx = 0.0;
			m_state.vy = 0.0;
			m_launched = false;
			if (impact > kCrashSpeed)
			{
				m_crashed = true;
			}
			else
			{
				m_landed = true;
			}
		}
	}

	void FlightSim::step(double dt)
	{
		using namespace flight_detail;
		if (m_crashed || dt <= 0.0) return;
		const int count = static_cast<int>(std::ceil(dt / kMaxSubstep));
		const double h = dt / count;
		for (int i = 0; i < count && !m_crashed; ++i) substep(h);
	}

	void FlightSim::orbit(double& outPeriapsisRadius, double& outApoapsisRadius) const
	{
		const double mu = m_body.gravParameter;
		const double r = std::sqrt(m_state.x * m_state.x + m_state.y * m_state.y);
		const double v2 = m_state.vx * m_state.vx + m_state.vy * m_state.vy;
		const double energy = 0.5 * v2 - mu / r;
		const double h = m_state.x * m_state.vy - m_state.y * m_state.vx;
		const double e = std::sqrt((std::max)(0.0, 1.0 + 2.0 * energy * h * h / (mu * mu)));
		if (energy >= 0.0)
		{
			outPeriapsisRadius = h * h / (mu * (1.0 + e));
			outApoapsisRadius = std::numeric_limits<double>::infinity();
			return;
		}
		const double a = -mu / (2.0 * energy);
		outPeriapsisRadius = a * (1.0 - e);
		outApoapsisRadius = a * (1.0 + e);
	}

	double FlightSim::apoapsisAltitude() const
	{
		double rp = 0.0, ra = 0.0;
		orbit(rp, ra);
		return ra - m_body.radius;
	}

	double FlightSim::periapsisAltitude() const
	{
		double rp = 0.0, ra = 0.0;
		orbit(rp, ra);
		return rp - m_body.radius;
	}

	bool FlightSim::isInStableOrbit() const
	{
		return !m_crashed && periapsisAltitude() >= m_body.minStableOrbitAlt;
	}

	AscentProfile defaultAscentProfile(const Body& body)
	{
		AscentProfile profile;
		if (body.surfacePressure > 0.0)
		{
			profile.targetAltitude = body.minStableOrbitAlt + 60e3;
			profile.turnStartAltitude = 1000.0;
			profile.turnEndAltitude = 70e3;
		}
		else
		{
			profile.targetAltitude = body.minStableOrbitAlt + 35e3;
			profile.turnStartAltitude = 200.0;
			profile.turnEndAltitude = 12e3;
		}
		return profile;
	}

	FlightReport runAutopilotAscent(const ShipStats& stats, const Body& body, const AscentProfile& profile)
	{
		using namespace flight_detail;
		FlightReport report;
		if (!stats.valid)
		{
			report.outcome = "Design is not flightworthy: " + (stats.issues.empty() ? std::string("unknown issue") : stats.issues.front());
			return report;
		}

		FlightSim sim(stats, body);
		const double tick = 0.1;
		const double g0 = kStandardGravity;
		double nextSample = 0.0;

		enum class Phase { Ascent, Coast, Circularise };
		Phase phase = Phase::Ascent;

		auto finish = [&](const std::string& outcome, bool success) {
			report.reachedOrbit = success;
			report.outcome = outcome;
			report.time = sim.time();
			report.apoapsisAltitude = sim.apoapsisAltitude();
			report.periapsisAltitude = sim.periapsisAltitude();
			report.propellantRemaining = sim.propellantRemaining();
		};

		if (stats.thrustToWeight(body) <= 1.0)
		{
			finish("Thrust-to-weight on " + body.name + " is below 1: the ship cannot leave the pad.", false);
			return report;
		}

		while (sim.time() < profile.timeLimit)
		{
			const double alt = sim.altitude();
			report.maxAltitude = (std::max)(report.maxAltitude, alt);
			if (sim.time() >= nextSample)
			{
				report.samples.push_back({sim.time(), alt, sim.downrange(), sim.speed()});
				nextSample += profile.sampleInterval;
			}

			// Limit thrust so acceleration stays under the cap.
			const double fullThrustAccel = [&] {
				const double saved = sim.throttle();
				sim.setThrottle(1.0);
				const double a = sim.currentAcceleration();
				sim.setThrottle(saved);
				return a;
			}();
			const double cappedThrottle = fullThrustAccel > 0.0
				? (std::min)(1.0, profile.maxAccelerationG * g0 / fullThrustAccel) : 0.0;

			if (phase == Phase::Ascent)
			{
				double pitch = 0.0;
				if (alt > profile.turnStartAltitude)
				{
					const double f = (alt - profile.turnStartAltitude) / (profile.turnEndAltitude - profile.turnStartAltitude);
					pitch = kHalfPi * std::sqrt((std::min)(1.0, (std::max)(0.0, f)));
				}
				sim.setPitch(pitch);
				sim.setThrottle(cappedThrottle);
				if (sim.apoapsisAltitude() >= profile.targetAltitude)
				{
					sim.setThrottle(0.0);
					phase = Phase::Coast;
				}
			}
			else if (phase == Phase::Coast)
			{
				sim.setThrottle(0.0);
				const double r = alt + body.radius;
				const double vCirc = std::sqrt(body.gravParameter / r);
				const double dvNeeded = (std::max)(0.0, vCirc - sim.horizontalVelocity());
				const double accel = cappedThrottle * fullThrustAccel;
				const double burnTime = accel > 0.0 ? dvNeeded / accel : 0.0;
				const double gEff = sim.localGravity() - sim.horizontalVelocity() * sim.horizontalVelocity() / r;
				const double timeToApo = gEff > 0.0 ? sim.radialVelocity() / gEff : 0.0;
				if (timeToApo <= 0.5 * burnTime) phase = Phase::Circularise;
			}
			else
			{
				// Burn horizontally, tilting up or down just enough to hold altitude.
				const double r = alt + body.radius;
				const double accel = cappedThrottle * fullThrustAccel;
				const double gEff = sim.localGravity() - sim.horizontalVelocity() * sim.horizontalVelocity() / r;
				const double wantVertical = gEff - sim.radialVelocity() / 10.0;
				const double s = accel > 0.0 ? (std::min)(0.5, (std::max)(-0.5, wantVertical / accel)) : 0.0;
				sim.setPitch(kHalfPi - std::asin(s));
				sim.setThrottle(cappedThrottle);
				if (sim.periapsisAltitude() >= (std::max)(body.minStableOrbitAlt, 0.9 * profile.targetAltitude))
				{
					sim.setThrottle(0.0);
					finish("Reached orbit around " + body.name + ": " + km(sim.periapsisAltitude()) + " x " +
						km(sim.apoapsisAltitude()) + ".", true);
					return report;
				}
			}

			if (sim.propellantRemaining() <= 0.0 && phase != Phase::Coast)
			{
				finish("Out of propellant before orbit. Apoapsis " + km(sim.apoapsisAltitude()) + ", periapsis " +
					km(sim.periapsisAltitude()) + " (needs " + km(body.minStableOrbitAlt) + ").", false);
				return report;
			}

			sim.step(tick);

			if (sim.hasCrashed())
			{
				finish("Crashed into " + body.name + " after " + std::to_string(static_cast<int>(sim.time())) + " s.", false);
				return report;
			}
		}

		finish("Time limit reached without orbit.", false);
		return report;
	}
}
