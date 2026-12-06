// Step 5 tests: the gimbal actuator and its limits, and torque from tilted or off-centre thrust.
// Test ships are made-up round numbers, not real vehicles.
#include "doctest.h"

#include "physics_core/gimbal.h"
#include "physics_core/rigid_body.h"
#include "physics_core/ship_stats.h"

#include <cmath>
#include <fstream>
#include <sstream>

using namespace physics_core;

namespace
{
	constexpr double kDt = kDefaultTimeStepSeconds;

	void run(GimbalActuator& gimbal, double seconds, double commandY, double commandZ)
	{
		const auto steps = static_cast<int>(std::llround(seconds / kDt));
		for (int i = 0; i < steps; ++i) gimbal.update(commandY, commandZ);
	}

	// A 20 m long, 2 m radius, 10,000 kg ship lying along X with its centre at the origin, a tank
	// of propellant at the centre, and one engine 10 m behind the centre.
	// The engine is absurdly efficient so the mass barely changes during a test.
	Ship testShip(Vec3 enginePosition = {-10.0, 0.0, 0.0})
	{
		Part body;
		body.id = "body";
		body.dryMass = 9000.0;
		body.length = 20.0;
		body.radius = 2.0;

		Part tank;
		tank.id = "tank";
		tank.type = PartType::Tank;
		tank.propellantMass = 1000.0;
		tank.length = 20.0;
		tank.radius = 2.0;

		Part engine;
		engine.id = "engine";
		engine.type = PartType::Engine;
		engine.position = enginePosition;
		engine.thrust = 100000.0;
		engine.specificImpulse = 1.0e9;
		engine.gimbalRange = 0.1;
		engine.gimbalRate = 1000.0; // near-instant, so these tests see the torque, not the actuator
		Ship ship;
		ship.name = "Torque test ship";
		ship.parts = {body, tank, engine};
		return ship;
	}

	void run(Simulation& sim, double seconds, const ControlInput& input)
	{
		const auto steps = static_cast<int>(std::llround(seconds / sim.config().timeStep));
		for (int i = 0; i < steps; ++i) sim.step(input);
	}
}

TEST_CASE("gimbal: the nozzle cannot go past its furthest angle")
{
	GimbalActuator gimbal({0.1, 1.0, 0.0}, kDt);
	run(gimbal, 5.0, 0.5, -0.5); // ask for five times the range, both ways
	CHECK(gimbal.angleY() == doctest::Approx(0.1));
	CHECK(gimbal.angleZ() == doctest::Approx(-0.1));
}

TEST_CASE("gimbal: the nozzle moves no faster than its top speed")
{
	// Range 0.1 rad, top speed 0.2 rad/s: full deflection takes half a second.
	GimbalActuator gimbal({0.1, 0.2, 0.0}, kDt);
	run(gimbal, 0.25, 0.0, 0.1);
	CHECK(gimbal.angleZ() == doctest::Approx(0.05)); // half-way after a quarter of a second
	run(gimbal, 0.25, 0.0, 0.1);
	CHECK(gimbal.angleZ() == doctest::Approx(0.1));
	run(gimbal, 1.0, 0.0, 0.1);
	CHECK(gimbal.angleZ() == doctest::Approx(0.1)); // holds, no overshoot
	CHECK(gimbal.angleY() == 0.0);                  // the other axis was never commanded

	SUBCASE("in one time step it moves at most rate x time step")
	{
		GimbalActuator one({0.1, 0.2, 0.0}, kDt);
		one.update(0.1, 0.0);
		CHECK(one.angleY() == doctest::Approx(0.2 * kDt));
	}
}

TEST_CASE("gimbal: nothing happens until the delay has passed")
{
	GimbalActuator gimbal({0.1, 0.2, 0.05}, kDt); // 0.05 s = 20 time steps
	run(gimbal, 0.05, 0.0, 0.1);
	CHECK(gimbal.angleZ() == 0.0);
	gimbal.update(0.0, 0.1);
	CHECK(gimbal.angleZ() == doctest::Approx(0.2 * kDt)); // first movement on the 21st step

	SUBCASE("a command that has been withdrawn still plays out, late")
	{
		GimbalActuator late({0.1, 1000.0, 0.05}, kDt);
		late.update(0.0, 0.1);            // one brief command...
		run(late, 0.05 - kDt, 0.0, 0.0);  // ...then nothing
		CHECK(late.angleZ() == 0.0);
		late.update(0.0, 0.0);
		CHECK(late.angleZ() == doctest::Approx(0.1)); // the old command arrives
		late.update(0.0, 0.0);
		CHECK(late.angleZ() == doctest::Approx(0.0)); // and is gone again
	}
}

TEST_CASE("gimbal: there is no such thing as an unlimited actuator")
{
	SUBCASE("a fixed engine never moves")
	{
		GimbalActuator fixed({0.0, 5.0, 0.0}, kDt);
		run(fixed, 1.0, 1.0, 1.0);
		CHECK(fixed.angleY() == 0.0);
		CHECK(fixed.angleZ() == 0.0);
	}
	SUBCASE("an actuator with no stated speed cannot move at all")
	{
		GimbalActuator noSpeed({0.1, 0.0, 0.0}, kDt);
		run(noSpeed, 1.0, 0.1, 0.1);
		CHECK(noSpeed.angleY() == 0.0);
	}
	SUBCASE("wild commands never break the limits")
	{
		GimbalActuator gimbal({0.1, 0.2, 0.01}, kDt);
		double previous = 0.0;
		for (int i = 0; i < 4000; ++i)
		{
			gimbal.update(i % 7 < 3 ? 1.0e9 : -1.0e9, std::sin(i * 0.37) * 50.0);
			CHECK(std::abs(gimbal.angleY()) <= 0.1);
			CHECK(std::abs(gimbal.angleZ()) <= 0.1);
			CHECK(std::abs(gimbal.angleY() - previous) <= 0.2 * kDt + 1e-15);
			previous = gimbal.angleY();
		}
	}
}

TEST_CASE("gimbal: a tilted nozzle tilts the push")
{
	GimbalActuator gimbal({0.2, 1000.0, 0.0}, kDt);
	gimbal.update(0.0, 0.1);
	Vec3 d = gimbal.thrustDirection();
	CHECK(d.x == doctest::Approx(std::cos(0.1)));
	CHECK(d.y == doctest::Approx(std::sin(0.1))); // angleZ: from +X towards +Y
	CHECK(d.z == doctest::Approx(0.0));
	gimbal.update(0.1, 0.0);
	d = gimbal.thrustDirection();
	CHECK(d.z == doctest::Approx(-std::sin(0.1))); // angleY: from +X towards -Z
	CHECK(length(d) == doctest::Approx(1.0));
}

TEST_CASE("torque: thrust straight through the centre of mass does not turn the ship")
{
	Simulation sim(testShip(), ShipSimulationConfig{}, RigidBodyState{});
	run(sim, 2.0, ControlInput{1.0, 0.0, 0.0});
	CHECK(sim.state().angularVelocity.x == 0.0);
	CHECK(sim.state().angularVelocity.y == 0.0);
	CHECK(sim.state().angularVelocity.z == 0.0);
	// 100,000 N on 10,000 kg: 10 m/s^2, so 20 m/s after 2 s.
	CHECK(sim.state().velocity.x == doctest::Approx(20.0).epsilon(1e-6));
}

TEST_CASE("torque: a tilted engine turns the ship by T x sin(tilt) x distance / inertia")
{
	const Ship ship = testShip();
	Simulation sim(ship, ShipSimulationConfig{}, RigidBodyState{});
	const double tilt = 0.05; // rad, about 2.9 degrees
	run(sim, 0.1, ControlInput{1.0, 0.0, tilt});

	// By hand: inertia across the ship = m (3 r^2 + L^2) / 12 = 10000 x (12 + 400) / 12 = 343,333.
	const double inertia = 10000.0 * (3.0 * 4.0 + 400.0) / 12.0;
	CHECK(sim.massSummary().inertia.m[2][2] == doctest::Approx(inertia).epsilon(1e-6));
	// Torque = 100,000 N x sin(0.05) x 10 m = 49,979 N m. The engine is behind the centre of mass
	// and pushes its tail towards +Y, so the nose swings towards -Y: a negative turn about Z.
	const double torque = 100000.0 * std::sin(tilt) * 10.0;
	const double expectedSpin = -torque / inertia * 0.1;
	MESSAGE("spin after 0.1 s: " << sim.state().angularVelocity.z << " rad/s, by hand: " << expectedSpin << " rad/s");
	CHECK(sim.state().angularVelocity.z == doctest::Approx(expectedSpin).epsilon(1e-3));
	CHECK(sim.state().angularVelocity.x == doctest::Approx(0.0));
	CHECK(sim.state().angularVelocity.y == doctest::Approx(0.0));
	// The tilted push also shoves the whole ship sideways: T sin(tilt) / m.
	CHECK(sim.state().velocity.y == doctest::Approx(100000.0 * std::sin(tilt) / 10000.0 * 0.1).epsilon(2e-3));

	SUBCASE("tilting the other way turns it the other way; the other axis works the same")
	{
		Simulation other(ship, ShipSimulationConfig{}, RigidBodyState{});
		run(other, 0.1, ControlInput{1.0, 0.0, -tilt});
		CHECK(other.state().angularVelocity.z == doctest::Approx(-expectedSpin).epsilon(1e-3));

		Simulation pitch(ship, ShipSimulationConfig{}, RigidBodyState{});
		run(pitch, 0.1, ControlInput{1.0, tilt, 0.0});
		CHECK(std::abs(pitch.state().angularVelocity.y) == doctest::Approx(std::abs(expectedSpin)).epsilon(1e-3));
		CHECK(pitch.state().angularVelocity.z == doctest::Approx(0.0));
	}

	SUBCASE("the further the engine is from the centre of mass, the harder it turns the ship")
	{
		Simulation far(testShip({-20.0, 0.0, 0.0}), ShipSimulationConfig{}, RigidBodyState{});
		run(far, 0.1, ControlInput{1.0, 0.0, tilt});
		CHECK(far.state().angularVelocity.z == doctest::Approx(2.0 * expectedSpin).epsilon(1e-3));
	}

	SUBCASE("no thrust, no torque: a tilted nozzle on a dead engine does nothing")
	{
		Simulation dead(ship, ShipSimulationConfig{}, RigidBodyState{});
		run(dead, 0.1, ControlInput{0.0, 0.0, tilt});
		CHECK(dead.state().angularVelocity.z == 0.0);
	}
}

TEST_CASE("torque: an engine mounted off-centre turns the ship even pointing straight")
{
	// Engine 1.5 m to one side (+Y). Torque = force x offset = 100,000 x 1.5 = 150,000 N m.
	// It pushes the +Y side of the ship forward, so the nose swings towards -Y. As a cross
	// product: r x F = (-10, 1.5, 0) x (100000, 0, 0) = (0, 0, -150000).
	Simulation sim(testShip({-10.0, 1.5, 0.0}), ShipSimulationConfig{}, RigidBodyState{});
	run(sim, 0.1, ControlInput{1.0, 0.0, 0.0});
	const double inertia = 10000.0 * (3.0 * 4.0 + 400.0) / 12.0;
	CHECK(sim.state().angularVelocity.z == doctest::Approx(-150000.0 / inertia * 0.1).epsilon(1e-3));

	SUBCASE("two engines mounted either side cancel out")
	{
		Ship ship = testShip({-10.0, 1.5, 0.0});
		Part second = ship.parts[2];
		second.id = "engine-2";
		second.position = {-10.0, -1.5, 0.0};
		ship.parts.push_back(second);
		Simulation pair(ship, ShipSimulationConfig{}, RigidBodyState{});
		run(pair, 0.1, ControlInput{1.0, 0.0, 0.0});
		CHECK(pair.state().angularVelocity.z == doctest::Approx(0.0));
		CHECK(pair.lastThrust() == doctest::Approx(200000.0));
		CHECK(pair.engineCount() == 2);
	}
}

TEST_CASE("torque: a slow actuator delays the turn")
{
	Ship ship = testShip();
	ship.parts[2].gimbalRate = 0.1;   // 0.1 rad/s: takes 0.5 s to reach 0.05 rad
	ship.parts[2].gimbalDelay = 0.05;
	Simulation slow(ship, ShipSimulationConfig{}, RigidBodyState{});
	Simulation fast(testShip(), ShipSimulationConfig{}, RigidBodyState{});
	const ControlInput input{1.0, 0.0, 0.05};

	run(slow, 0.05, input);
	run(fast, 0.05, input);
	CHECK(slow.state().angularVelocity.z == 0.0); // still inside the delay
	CHECK(fast.state().angularVelocity.z < 0.0);

	run(slow, 0.25, input);
	run(fast, 0.25, input);
	CHECK(slow.gimbal(0).angleZ() == doctest::Approx(0.025)); // half-way there
	CHECK(std::abs(slow.state().angularVelocity.z) < std::abs(fast.state().angularVelocity.z));
}

TEST_CASE("a ship built from parts: mass and balance are recomputed as the tanks drain")
{
	std::ifstream file(std::string(PHYSICS_CORE_EXAMPLES_DIR) + "/two-stage-test-ship.json");
	std::stringstream text;
	text << file.rdbuf();
	const ShipLoadResult loaded = loadShipFromJson(text.str());
	REQUIRE(loaded.ok);
	const ShipStats stats = computeShipStats(loaded.ship);

	Simulation sim(loaded.ship, ShipSimulationConfig{}, RigidBodyState{});
	CHECK(sim.totalMass() == doctest::Approx(stats.totalMass));
	const double balanceAtStart = sim.massSummary().centreOfMass.x;
	const double inertiaAtStart = sim.massSummary().inertia.m[1][1];

	int steps = 0;
	while (sim.state().propellantMass > 0.0 && steps < 400 * 1000)
	{
		sim.step(1.0);
		++steps;
	}
	// The full first-stage burn gains exactly the designer's stage-1 delta-v...
	CHECK(sim.state().velocity.x == doctest::Approx(stats.stages[0].deltaV).epsilon(1e-9));
	// ...ending at the stage's burnt-out mass, with the second stage still full on top.
	CHECK(sim.totalMass() == doctest::Approx(stats.stages[0].endMass));
	// With the big lower tank empty, the balance point has moved towards the nose.
	MESSAGE("balance point: " << balanceAtStart << " m from the base at lift-off, "
	        << sim.massSummary().centreOfMass.x << " m at burn-out");
	CHECK(sim.massSummary().centreOfMass.x > balanceAtStart + 5.0);
	CHECK(sim.massSummary().inertia.m[1][1] != doctest::Approx(inertiaAtStart));
	// A straight burn on a symmetrical ship never starts it turning.
	CHECK(sim.state().angularVelocity.y == 0.0);
	CHECK(sim.state().angularVelocity.z == 0.0);
}
