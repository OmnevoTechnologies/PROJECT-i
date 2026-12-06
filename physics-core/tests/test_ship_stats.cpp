// Step 3 tests: design stats. Every expected figure is worked out by hand in the comments.
// The ships are made-up round numbers, not real vehicles.
#include "doctest.h"

#include "physics_core/constants.h"
#include "physics_core/rigid_body.h"
#include "physics_core/ship_stats.h"

#include <cmath>
#include <fstream>
#include <sstream>

using namespace physics_core;

namespace
{
	constexpr double kPi = 3.14159265358979323846;

	Part mass(const char* id, double kg, Vec3 position)
	{
		Part part;
		part.id = id;
		part.dryMass = kg;
		part.position = position;
		return part;
	}

	Ship exampleShip()
	{
		std::ifstream file(std::string(PHYSICS_CORE_EXAMPLES_DIR) + "/two-stage-test-ship.json");
		std::stringstream text;
		text << file.rdbuf();
		const ShipLoadResult result = loadShipFromJson(text.str());
		REQUIRE(result.ok);
		return result.ship;
	}
}

TEST_CASE("centre of mass is the mass-weighted average position")
{
	Ship ship;
	ship.parts = {mass("a", 1000.0, {0.0, 0.0, 0.0}), mass("b", 3000.0, {8.0, 0.0, 0.0})};
	const MassSummary s = computeMassSummary(ship);
	CHECK(s.mass == doctest::Approx(4000.0));
	// (1000 x 0 + 3000 x 8) / 4000 = 6 m: three quarters of the way towards the heavy part.
	CHECK(s.centreOfMass.x == doctest::Approx(6.0));
	CHECK(s.centreOfMass.y == doctest::Approx(0.0));
}

TEST_CASE("moment of inertia")
{
	SUBCASE("two point masses on a rod")
	{
		// 2 kg at each end of a 6 m rod: centre of mass in the middle, each mass 3 m from it.
		// Spinning end over end: 2 x 3^2 + 2 x 3^2 = 36 kg m^2. Spinning along the rod: 0.
		Ship ship;
		ship.parts = {mass("a", 2.0, {0.0, 0.0, 0.0}), mass("b", 2.0, {6.0, 0.0, 0.0})};
		const MassSummary s = computeMassSummary(ship);
		CHECK(s.inertia.m[0][0] == doctest::Approx(0.0));
		CHECK(s.inertia.m[1][1] == doctest::Approx(36.0));
		CHECK(s.inertia.m[2][2] == doctest::Approx(36.0));
		CHECK(s.inertia.m[0][1] == doctest::Approx(0.0));
	}

	SUBCASE("one solid cylinder")
	{
		// 120 kg, 4 m long, 1 m radius.
		// Along its axis: 1/2 x 120 x 1^2 = 60. Across: 120 x (3 x 1^2 + 4^2) / 12 = 190.
		Part part = mass("cyl", 120.0, {5.0, 0.0, 0.0});
		part.length = 4.0;
		part.radius = 1.0;
		Ship ship;
		ship.parts = {part};
		const MassSummary s = computeMassSummary(ship);
		CHECK(s.inertia.m[0][0] == doctest::Approx(60.0));
		CHECK(s.inertia.m[1][1] == doctest::Approx(190.0));
		CHECK(s.inertia.m[2][2] == doctest::Approx(190.0));

		SUBCASE("turned on its side, the easy and hard axes swap")
		{
			ship.parts[0].orientation = quatFromAxisAngle({0.0, 0.0, 1.0}, kPi / 2.0); // now lies along Y
			const MassSummary turned = computeMassSummary(ship);
			CHECK(turned.inertia.m[0][0] == doctest::Approx(190.0));
			CHECK(turned.inertia.m[1][1] == doctest::Approx(60.0));
			CHECK(turned.inertia.m[2][2] == doctest::Approx(190.0));
		}
	}

	SUBCASE("a part off to one side makes the ship lopsided")
	{
		// 1 kg at (1, 1, 0) and 1 kg at (-1, -1, 0). Centre of mass at the origin.
		// Ixx = Iyy = 1 + 1 = 2, Izz = 2 + 2 = 4, and a cross term Ixy = -(1x1 + 1x1) = -2.
		Ship ship;
		ship.parts = {mass("a", 1.0, {1.0, 1.0, 0.0}), mass("b", 1.0, {-1.0, -1.0, 0.0})};
		const MassSummary s = computeMassSummary(ship);
		CHECK(s.inertia.m[0][0] == doctest::Approx(2.0));
		CHECK(s.inertia.m[1][1] == doctest::Approx(2.0));
		CHECK(s.inertia.m[2][2] == doctest::Approx(4.0));
		CHECK(s.inertia.m[0][1] == doctest::Approx(-2.0));
		CHECK(s.inertia.m[1][0] == doctest::Approx(-2.0));
	}
}

TEST_CASE("the example two-stage ship: masses, thrust-to-weight and delta-v")
{
	const ShipStats stats = computeShipStats(exampleShip());

	// Stage 1: engine 1000 + tank 4000 = 5000 kg dry, 80000 kg propellant.
	// Stage 2: 300 + 700 + 50 + 5 + 345 + 100 = 1500 kg dry, 1500 kg payload, 12000 kg propellant.
	CHECK(stats.totalMass == doctest::Approx(100000.0));
	CHECK(stats.propellantMass == doctest::Approx(92000.0));
	CHECK(stats.dryMass == doctest::Approx(8000.0)); // everything except propellant
	CHECK(stats.payloadMass == doctest::Approx(1500.0));

	REQUIRE(stats.stages.size() == 2);
	const StageStats& first = stats.stages[0];
	const StageStats& second = stats.stages[1];

	// Stage 1 lifts the whole ship: 100000 kg down to 20000 kg. Mass ratio 5.
	CHECK(first.stage == 1);
	CHECK(first.startMass == doctest::Approx(100000.0));
	CHECK(first.endMass == doctest::Approx(20000.0));
	CHECK(first.deltaV == doctest::Approx(300.0 * kStandardGravity * std::log(5.0))); // 4735 m/s
	// Thrust-to-weight: 1,500,000 N / (100000 kg x 9.80665) = 1.53. Above 1, so it lifts off.
	CHECK(first.thrustToWeight == doctest::Approx(1500000.0 / (100000.0 * kStandardGravity)));
	CHECK(first.thrustToWeight > 1.0);
	// Burn time: 80000 kg / (1,500,000 / (300 x 9.80665) kg/s) = 156.9 s.
	CHECK(first.burnTime == doctest::Approx(80000.0 * 300.0 * kStandardGravity / 1500000.0));

	// Stage 2 flies alone: 15000 kg down to 3000 kg. Mass ratio 5 again.
	CHECK(second.stage == 2);
	CHECK(second.startMass == doctest::Approx(15000.0));
	CHECK(second.endMass == doctest::Approx(3000.0));
	CHECK(second.deltaV == doctest::Approx(350.0 * kStandardGravity * std::log(5.0))); // 5524 m/s

	CHECK(stats.totalDeltaV == doctest::Approx(first.deltaV + second.deltaV));
	CHECK(stats.thrustToWeight == doctest::Approx(first.thrustToWeight));
	MESSAGE("example ship: stage 1 " << first.deltaV << " m/s, stage 2 " << second.deltaV
	        << " m/s, total " << stats.totalDeltaV << " m/s, lift-off thrust-to-weight " << stats.thrustToWeight);

	SUBCASE("the balance point moves forward as the tanks empty")
	{
		// Full, the heavy first-stage tank low in the stack dominates; empty, the payload does.
		CHECK(stats.empty.centreOfMass.x > stats.loaded.centreOfMass.x);
		CHECK(stats.loaded.centreOfMass.y == doctest::Approx(0.0));
		// A long thin rocket is far harder to tip end over end than to roll.
		CHECK(stats.loaded.inertia.m[1][1] > 20.0 * stats.loaded.inertia.m[0][0]);
		CHECK(stats.empty.inertia.m[1][1] < stats.loaded.inertia.m[1][1]);
	}

	SUBCASE("on the Moon the same ship has a much higher thrust-to-weight")
	{
		// Reference gravity is an input; 1.6 here is only a test value, not a cited Moon figure.
		const ShipStats low = computeShipStats(exampleShip(), 1.6);
		CHECK(low.thrustToWeight == doctest::Approx(1500000.0 / (100000.0 * 1.6)));
		CHECK(low.totalDeltaV == doctest::Approx(stats.totalDeltaV)); // delta-v does not depend on gravity
	}
}

TEST_CASE("engines with different efficiencies combine by total thrust over total propellant flow")
{
	Ship ship;
	Part tank = mass("tank", 100.0, {});
	tank.type = PartType::Tank;
	tank.propellantMass = 900.0;
	Part a = mass("a", 0.0, {});
	a.type = PartType::Engine;
	a.thrust = 3000.0;
	a.specificImpulse = 300.0;
	Part b = a;
	b.id = "b";
	b.thrust = 2000.0;
	b.specificImpulse = 400.0;
	ship.parts = {tank, a, b};
	const ShipStats stats = computeShipStats(ship);
	// 5000 N total; flow = 3000/300 + 2000/400 = 15 (per g0). Combined Isp = 5000 / 15 = 333.3 s.
	CHECK(stats.stages[0].specificImpulse == doctest::Approx(5000.0 / 15.0));
}

TEST_CASE("a ship with no engines or no propellant has no delta-v, and nothing divides by zero")
{
	Ship ship;
	ship.parts = {mass("lump", 500.0, {})};
	const ShipStats stats = computeShipStats(ship);
	CHECK(stats.totalDeltaV == 0.0);
	CHECK(stats.thrustToWeight == 0.0);
	CHECK(stats.totalMass == doctest::Approx(500.0));

	const ShipStats nothing = computeShipStats(Ship{});
	CHECK(nothing.totalMass == 0.0);
	CHECK(nothing.stages.empty());
}

TEST_CASE("the designer's delta-v matches what the step 2 simulation actually flies")
{
	// Fly the example ship's first stage in empty space and compare with the stats.
	const ShipStats stats = computeShipStats(exampleShip());
	const StageStats& first = stats.stages[0];

	SimulationConfig config;
	config.mass.dryMass = first.endMass;
	config.engine = {first.thrust, first.specificImpulse};
	RigidBodyState start;
	start.propellantMass = first.propellantMass;
	Simulation sim(config, start);
	int steps = 0;
	while (sim.state().propellantMass > 0.0 && steps < 400 * 1000)
	{
		sim.step(1.0);
		++steps;
	}
	MESSAGE("stage 1: designer says " << first.deltaV << " m/s in " << first.burnTime
	        << " s; simulation flew " << sim.state().velocity.x << " m/s in " << sim.time() << " s");
	CHECK(sim.state().velocity.x == doctest::Approx(first.deltaV).epsilon(1e-9));
	CHECK(sim.time() == doctest::Approx(first.burnTime).epsilon(1e-4));
}
