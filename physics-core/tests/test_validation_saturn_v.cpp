// Step 4: validation against published figures for a real rocket, the Saturn V that launched
// Apollo 11 (vehicle AS-506, 16 July 1969). The plain-language report is docs/validation-report.md.
//
// SOURCES (every real-world figure below comes from one of these two NASA documents)
//   [ABTN]  Orloff, R. W., "Apollo By The Numbers: A Statistical Reference", NASA SP-2000-4029.
//           Tables "Ground Ignition Weights", "Ascent Data", "Earth Orbit Data",
//           "Launch Vehicle Propellant Use" and "Translunar Injection", Apollo 11 column.
//           https://www.nasa.gov/wp-content/uploads/static/history/SP-4029/
//   [FER]   "Saturn V Launch Vehicle Flight Evaluation Report - AS-506 Apollo 11 Mission",
//           NASA Marshall Space Flight Center, MPR-SAT-FE-69-9, 20 September 1969.
//           Section 6.3 (S-II mainstage performance), Table 7-2 (S-IVB steady-state performance,
//           second burn), Table 20-9 (flight sequence mass summary, "actual" columns).
//           https://www.ibiblio.org/apollo/Documents/lvfea-AS506-Apollo11.pdf
//
// Unit conversions are exact by definition (international yard and pound agreement, 1959;
// international nautical mile, 1929): 1 lb = 0.45359237 kg, 1 ft = 0.3048 m, 1 n mi = 1852 m.
#include "doctest.h"

#include "physics_core/constants.h"
#include "physics_core/rigid_body.h"
#include "physics_core/ship_stats.h"

#include <cmath>

using namespace physics_core;

namespace
{
	constexpr double kPi = 3.14159265358979323846;
	constexpr double kKgPerLb = 0.45359237;
	constexpr double kMetresPerFoot = 0.3048;
	constexpr double kMetresPerNauticalMile = 1852.0;

	Part massPart(const char* id, int stage, double pounds)
	{
		Part part;
		part.id = id;
		part.stage = stage;
		part.dryMass = pounds * kKgPerLb;
		return part;
	}

	Part tankPart(const char* id, int stage, double oxidizerPounds, double fuelPounds)
	{
		Part part;
		part.id = id;
		part.type = PartType::Tank;
		part.stage = stage;
		part.propellantMass = (oxidizerPounds + fuelPounds) * kKgPerLb;
		return part;
	}

	// The Apollo 11 Saturn V at ground ignition, one part per row of [ABTN] "Ground Ignition
	// Weights" (pounds mass). Masses only: positions are not given by that table.
	Ship saturnVApollo11()
	{
		Ship ship;
		ship.name = "Saturn V AS-506 (Apollo 11) at ground ignition";
		ship.parts = {
			massPart("S-IC stage, dry", 1, 287531.0),
			tankPart("S-IC propellant", 1, 3305786.0, 1424889.0),
			massPart("S-IC stage, other", 1, 5442.0),
			massPart("S-IC/S-II interstage, dry", 1, 11477.0),
			massPart("S-II stage, dry", 2, 79714.0),
			tankPart("S-II propellant", 2, 819050.0, 158116.0),
			massPart("S-II stage, other", 2, 1260.0),
			massPart("S-II/S-IVB interstage, dry", 2, 8076.0),
			massPart("S-IVB stage, dry", 3, 24852.0),
			tankPart("S-IVB propellant", 3, 192497.0, 43608.0),
			massPart("S-IVB stage, other", 3, 1656.0),
			massPart("Total Instrument Unit", 3, 4275.0),
			massPart("Spacecraft/Lunar Module Adapter", 3, 3951.0),
			massPart("LM", 3, 33278.0),
			massPart("Command and Service Module", 3, 63507.0),
			massPart("Total Launch Escape System", 3, 8910.0),
		};
		return ship;
	}
}

TEST_CASE("Saturn V: the core's mass build-up matches NASA's total for Apollo 11")
{
	const Ship ship = saturnVApollo11();
	REQUIRE(validateShip(ship).empty());
	const ShipStats stats = computeShipStats(ship);

	// [ABTN] Ground Ignition Weights, Apollo 11: "Total Vehicle" 6,477,875 lb.
	const double publishedTotal = 6477875.0 * kKgPerLb;
	MESSAGE("total mass: core " << stats.totalMass << " kg, NASA " << publishedTotal << " kg");
	CHECK(stats.totalMass == doctest::Approx(publishedTotal).epsilon(1e-9));

	// Propellant on board at ground ignition, from the same table's oxidizer and fuel rows:
	// S-IC 4,730,675 lb + S-II 977,166 lb + S-IVB 236,105 lb. These three totals are also
	// printed as "Burn Start" in [ABTN] Launch Vehicle Propellant Use.
	CHECK(stats.propellantMass == doctest::Approx((4730675.0 + 977166.0 + 236105.0) * kKgPerLb).epsilon(1e-9));
	// Nine-tenths of the rocket on the pad was propellant.
	CHECK(stats.propellantMass / stats.totalMass == doctest::Approx(0.9176).epsilon(1e-3));
}

TEST_CASE("Saturn V: propellant flow follows thrust / specific impulse on real engines")
{
	// The core's rule is: mass flow = thrust / (Isp x g0). Check it against measured flight data
	// by running each engine set for ten seconds and comparing the propellant used.
	auto simulatedFlow = [](double thrustNewtons, double ispSeconds) {
		SimulationConfig config;
		config.mass.dryMass = 1.0e5;
		config.engine = {thrustNewtons, ispSeconds};
		RigidBodyState start;
		start.propellantMass = 1.0e5;
		Simulation sim(config, start);
		for (int i = 0; i < 4000; ++i) sim.step(1.0);
		return (1.0e5 - sim.state().propellantMass) / 10.0;
	};

	SUBCASE("second stage (S-II, five J-2 engines), 61 seconds after engine start")
	{
		// [FER] section 6.3: thrust 5,141,516 N; stage specific impulse 4150.2 N-s/kg
		// (423.2 lbf-s/lbm); total propellant flowrate 1239 kg/s.
		const double flow = simulatedFlow(5141516.0, 4150.2 / kStandardGravity);
		MESSAGE("S-II flow: core " << flow << " kg/s, NASA 1239 kg/s");
		CHECK(flow == doctest::Approx(1239.0).epsilon(0.001));
	}
	SUBCASE("third stage (S-IVB, one J-2 engine), second burn")
	{
		// [FER] Table 7-2, flight reconstruction: thrust 894,364 N; specific impulse 4204 N-s/kg
		// (428.7 lbf-s/lbm); LOX flowrate 176.86 kg/s; fuel flowrate 35.88 kg/s.
		const double flow = simulatedFlow(894364.0, 4204.0 / kStandardGravity);
		MESSAGE("S-IVB flow: core " << flow << " kg/s, NASA " << 176.86 + 35.88 << " kg/s");
		CHECK(flow == doctest::Approx(176.86 + 35.88).epsilon(0.001));
	}
}

TEST_CASE("Apollo 11 parking orbit: the core's gravity gives NASA's orbit time and speed")
{
	// [ABTN] Earth Orbit Data, Apollo 11: apogee 100.4 n mi, perigee 98.9 n mi,
	// period 88.18 minutes, space-fixed velocity at insertion 25,567.9 ft/sec.
	const double meanAltitude = 0.5 * (100.4 + 98.9) * kMetresPerNauticalMile;
	const double r = kEarthEquatorialRadius + meanAltitude;
	const double speed = std::sqrt(kEarthGravitationalParameter / r);

	RigidBodyState start;
	start.position = {r, 0.0, 0.0};
	start.velocity = {0.0, speed, 0.0};
	SimulationConfig config;
	config.gravitationalParameter = kEarthGravitationalParameter;
	Simulation sim(config, start);

	// Fly until the ship comes back round to where it started (crosses the +X axis again).
	double previousY = 0.0;
	do
	{
		previousY = sim.state().position.y;
		sim.step(0.0);
	} while (!(previousY < 0.0 && sim.state().position.y >= 0.0) && sim.time() < 7000.0);

	const double periodMinutes = sim.time() / 60.0;
	MESSAGE("orbit time: core " << periodMinutes << " min, NASA 88.18 min");
	MESSAGE("orbit speed: core " << speed << " m/s, NASA " << 25567.9 * kMetresPerFoot << " m/s");
	CHECK(periodMinutes == doctest::Approx(88.18).epsilon(0.0005)); // within 3 seconds
	CHECK(speed == doctest::Approx(25567.9 * kMetresPerFoot).epsilon(0.001));
}

TEST_CASE("Apollo 11 translunar injection: flying the S-IVB second burn in the core")
{
	// The burn that sent Apollo 11 from Earth orbit towards the Moon. It happens in vacuum, so
	// the core can fly it without an atmosphere model.
	//
	// [FER] Table 20-9, actual: vehicle mass 133,883 kg at mainstage, 63,189 kg at second S-IVB
	// cutoff. [FER] Table 7-2: specific impulse 4204 N-s/kg (428.7 s).
	// [ABTN] Launch Vehicle Propellant Use, Apollo 11: S-IVB 2nd burn time 346.83 s.
	const double startMass = 133883.0;
	const double endMass = 63189.0;
	const double isp = 4204.0 / kStandardGravity;
	const double burnTime = 346.83;

	// ASSUMPTIONS (not NASA figures; see the validation report):
	//  - constant thrust, set so the published propellant burns in the published time;
	//  - the burn starts from a circular orbit at the parking orbit's mean altitude;
	//  - the nose turns at the parking orbit's steady rate, staying close to the flight direction;
	//  - altitudes are measured from Earth's equatorial radius.
	const double thrust = (startMass - endMass) / burnTime * isp * kStandardGravity;
	const double r0 = kEarthEquatorialRadius + 0.5 * (100.4 + 98.9) * kMetresPerNauticalMile;
	const double v0 = std::sqrt(kEarthGravitationalParameter / r0);

	SimulationConfig config;
	config.gravitationalParameter = kEarthGravitationalParameter;
	config.mass.dryMass = endMass;
	config.engine = {thrust, isp};
	RigidBodyState start;
	start.position = {r0, 0.0, 0.0};
	start.velocity = {0.0, v0, 0.0};
	start.propellantMass = startMass - endMass;
	start.orientation = quatFromAxisAngle({0.0, 0.0, 1.0}, kPi / 2.0); // nose along the flight direction
	start.angularVelocity = {0.0, 0.0, v0 / r0};
	Simulation sim(config, start);

	// NASA defines translunar injection as 10 seconds after engine cutoff.
	const auto steps = static_cast<int>(std::llround((burnTime + 10.0) / config.timeStep));
	for (int i = 0; i < steps; ++i) sim.step(1.0);
	CHECK(sim.state().propellantMass == doctest::Approx(0.0).epsilon(1e-6));

	const Vec3 p = sim.state().position;
	const Vec3 v = sim.state().velocity;
	const double speed = length(v);
	const double altitude = length(p) - kEarthEquatorialRadius;
	const double flightPathAngle = std::asin(dot(p, v) / (length(p) * speed)) * 180.0 / kPi;

	// [ABTN] Translunar Injection, Apollo 11: space-fixed velocity 35,545.6 ft/sec;
	// altitude 1,097,229 ft; flight path angle 7.367 deg.
	const double nasaSpeed = 35545.6 * kMetresPerFoot;
	const double nasaAltitude = 1097229.0 * kMetresPerFoot;
	const double idealDeltaV = isp * kStandardGravity * std::log(startMass / endMass);

	MESSAGE("speed after the burn: core " << speed << " m/s, NASA " << nasaSpeed << " m/s");
	MESSAGE("altitude: core " << altitude / 1000.0 << " km, NASA " << nasaAltitude / 1000.0 << " km");
	MESSAGE("flight path angle: core " << flightPathAngle << " deg, NASA 7.367 deg");
	MESSAGE("speed gained: core " << speed - v0 << " m/s; rocket equation alone " << idealDeltaV << " m/s");

	// Tolerances reflect the steering and starting-point assumptions above, not the physics.
	CHECK(speed == doctest::Approx(nasaSpeed).epsilon(0.005));       // within 0.5 %
	CHECK(altitude == doctest::Approx(nasaAltitude).epsilon(0.02));  // within 2 %
	CHECK(flightPathAngle == doctest::Approx(7.367).epsilon(0.03));  // within 3 %
	// Gravity takes its share: the real speed gain is less than the rocket equation's figure.
	CHECK(speed - v0 < idealDeltaV);
}
