// Step 2 tests: rigid body, gravity, thrust, propellant use, and the integrator.
//
// The test ships below are made-up round numbers chosen to make the sums easy to check. They are
// not figures for any real vehicle. Real constants come from constants.h, which cites its sources.
#include "doctest.h"

#include "physics_core/constants.h"
#include "physics_core/rigid_body.h"

#include <cmath>
#include <cstring>

using namespace physics_core;

namespace
{
	constexpr double kPi = 3.14159265358979323846;

	SimulationConfig earthConfig()
	{
		SimulationConfig config;
		config.gravitationalParameter = kEarthGravitationalParameter;
		config.mass.dryMass = 1000.0;
		config.mass.principalInertia = {500.0, 4000.0, 4000.0};
		return config;
	}

	void run(Simulation& sim, double seconds, double throttle)
	{
		const auto steps = static_cast<int>(std::llround(seconds / sim.config().timeStep));
		for (int i = 0; i < steps; ++i)
		{
			sim.step(throttle);
		}
	}
}

TEST_CASE("a ship with no thrust falls at about 9.81 m/s^2 near Earth's surface")
{
	RigidBodyState start;
	start.position = {kEarthEquatorialRadius + 100.0, 0.0, 0.0}; // 100 m up, at rest
	Simulation sim(earthConfig(), start);

	run(sim, 1.0, 0.0);

	const double speedAfterOneSecond = length(sim.state().velocity);
	MESSAGE("fall speed after 1 s: " << speedAfterOneSecond << " m/s");
	// "About 9.81": the everyday figure. Pure inverse-square gravity at the equatorial radius
	// gives 9.798 (Earth's spin and shape, not modelled here, shift the measured value by place).
	CHECK(speedAfterOneSecond == doctest::Approx(9.81).epsilon(0.002));
	// Exact check against Newton's law, GM / r^2, at the starting height.
	const double r = kEarthEquatorialRadius + 100.0;
	CHECK(speedAfterOneSecond == doctest::Approx(kEarthGravitationalParameter / (r * r)).epsilon(1e-6));
	// It fell towards the centre of the Earth, by 1/2 g t^2.
	const double fallen = r - length(sim.state().position);
	CHECK(fallen == doctest::Approx(0.5 * speedAfterOneSecond).epsilon(1e-6));
	CHECK(sim.state().velocity.x < 0.0);
	CHECK(sim.time() == doctest::Approx(1.0));
}

TEST_CASE("gravity weakens with the square of distance")
{
	const double g1 = length(gravityAcceleration({kEarthEquatorialRadius, 0.0, 0.0}, kEarthGravitationalParameter));
	const double g2 = length(gravityAcceleration({0.0, 2.0 * kEarthEquatorialRadius, 0.0}, kEarthGravitationalParameter));
	CHECK(g2 == doctest::Approx(g1 / 4.0));
}

TEST_CASE("mass drops as propellant burns, at thrust / (Isp x g0)")
{
	SimulationConfig config; // deep space: no gravity
	config.mass.dryMass = 1000.0;
	config.engine = {20000.0, 300.0};
	RigidBodyState start;
	start.propellantMass = 500.0;
	Simulation sim(config, start);

	run(sim, 10.0, 1.0);

	const double massFlow = 20000.0 / (300.0 * kStandardGravity);
	CHECK(sim.state().propellantMass == doctest::Approx(500.0 - massFlow * 10.0));
	CHECK(sim.totalMass() == doctest::Approx(1500.0 - massFlow * 10.0));

	SUBCASE("half throttle burns half as fast")
	{
		Simulation half(config, start);
		run(half, 10.0, 0.5);
		CHECK(half.state().propellantMass == doctest::Approx(500.0 - 0.5 * massFlow * 10.0));
	}
}

TEST_CASE("a full burn in empty space matches the rocket equation")
{
	SimulationConfig config;
	config.mass.dryMass = 1000.0;
	config.engine = {20000.0, 300.0};
	RigidBodyState start;
	start.propellantMass = 3000.0;
	Simulation sim(config, start);

	run(sim, 600.0, 1.0); // far longer than the burn lasts (about 441 s)

	// Tsiolkovsky: delta-v = Isp x g0 x ln(start mass / end mass).
	const double expected = 300.0 * kStandardGravity * std::log(4000.0 / 1000.0);
	MESSAGE("speed gained: " << sim.state().velocity.x << " m/s, rocket equation: " << expected << " m/s");
	CHECK(sim.state().velocity.x == doctest::Approx(expected).epsilon(1e-9));
	CHECK(sim.state().propellantMass == 0.0);
	CHECK(sim.lastThrust() == 0.0); // engine is out: no thrust without propellant
	CHECK(sim.state().velocity.y == 0.0);
}

TEST_CASE("thrust pushes along the ship's nose, wherever it points")
{
	SimulationConfig config;
	config.mass.dryMass = 1000.0;
	config.engine = {20000.0, 300.0};
	RigidBodyState start;
	start.propellantMass = 100.0;
	start.orientation = quatFromAxisAngle({0.0, 0.0, 1.0}, kPi / 2.0); // nose turned to world +Y
	Simulation sim(config, start);

	run(sim, 1.0, 1.0);

	CHECK(sim.state().velocity.y > 18.0);
	CHECK(std::abs(sim.state().velocity.x) < 1e-9);
	CHECK(std::abs(sim.state().velocity.z) < 1e-9);
}

TEST_CASE("hovering: thrust equal to weight holds a ship still")
{
	SimulationConfig config = earthConfig();
	const double r = kEarthEquatorialRadius + 100.0;
	const double weight = 1000.0 * kEarthGravitationalParameter / (r * r);
	config.engine = {weight, 1.0e9}; // absurdly efficient test engine, so mass barely changes
	RigidBodyState start;
	start.position = {r, 0.0, 0.0};
	start.propellantMass = 1.0e-6;
	start.orientation = Quat{}; // nose along +X: straight up
	Simulation sim(config, start);

	run(sim, 0.01, 1.0); // while the propellant lasts
	CHECK(std::abs(sim.state().velocity.x) < 1e-6);
}

TEST_CASE("the integrator is stable: a circular orbit stays circular")
{
	const double r = kEarthEquatorialRadius + 400000.0;
	const double speed = std::sqrt(kEarthGravitationalParameter / r);
	const double period = 2.0 * kPi * std::sqrt(r * r * r / kEarthGravitationalParameter);
	RigidBodyState start;
	start.position = {r, 0.0, 0.0};
	start.velocity = {0.0, speed, 0.0};
	Simulation sim(earthConfig(), start);

	run(sim, period, 0.0); // about 92 minutes of flight, 2.2 million steps

	const double radiusDrift = std::abs(length(sim.state().position) - r);
	const double speedDrift = std::abs(length(sim.state().velocity) - speed);
	MESSAGE("after one orbit: radius drift " << radiusDrift << " m, speed drift " << speedDrift << " m/s");
	CHECK(radiusDrift < 0.01);
	CHECK(speedDrift < 1e-5);
	// Back where it started, to within the last partial time step (about 19 m of travel).
	CHECK(length(sim.state().position - start.position) < 20.0);
}

TEST_CASE("spin: steady rotation, and a torque changes spin by torque / inertia")
{
	SimulationConfig config;
	config.mass.dryMass = 1000.0;
	config.mass.principalInertia = {500.0, 4000.0, 4000.0};

	SUBCASE("a ship spinning about one axis keeps spinning at the same rate")
	{
		RigidBodyState start;
		start.angularVelocity = {0.0, 0.0, 0.5}; // rad/s about body Z
		Simulation sim(config, start);
		run(sim, 2.0, 0.0);
		// After 2 s at 0.5 rad/s the nose has turned 1 radian.
		const Vec3 nose = rotate(sim.state().orientation, {1.0, 0.0, 0.0});
		CHECK(nose.x == doctest::Approx(std::cos(1.0)).epsilon(1e-9));
		CHECK(nose.y == doctest::Approx(std::sin(1.0)).epsilon(1e-9));
		CHECK(length(sim.state().orientation) == doctest::Approx(1.0).epsilon(1e-14));
		CHECK(sim.state().angularVelocity.z == doctest::Approx(0.5));
	}

	SUBCASE("a sideways push at the nose turns the ship")
	{
		RigidBodyState start;
		Simulation sim(config, start);
		// 100 N sideways (+Y), 10 m ahead of the centre of mass: torque = 100 x 10 = 1000 N m.
		const auto steps = 400; // 1 s
		for (int i = 0; i < steps; ++i)
		{
			const ExternalLoads push = forceAtBodyPoint({0.0, 100.0, 0.0}, {10.0, 0.0, 0.0}, sim.state().orientation);
			sim.step(0.0, push);
		}
		// Spin gained = torque / inertia x time = 1000 / 4000 x 1 = 0.25 rad/s.
		CHECK(sim.state().angularVelocity.z == doctest::Approx(0.25).epsilon(1e-9));
	}

	SUBCASE("a tumbling ship keeps its angular momentum and rotational energy")
	{
		RigidBodyState start;
		start.angularVelocity = {0.3, 0.2, -0.1};
		Simulation sim(config, start);
		const Vec3 I = config.mass.principalInertia;
		auto momentumWorld = [&] {
			const Vec3 w = sim.state().angularVelocity;
			return rotate(sim.state().orientation, {I.x * w.x, I.y * w.y, I.z * w.z});
		};
		auto energy = [&] {
			const Vec3 w = sim.state().angularVelocity;
			return 0.5 * (I.x * w.x * w.x + I.y * w.y * w.y + I.z * w.z * w.z);
		};
		const Vec3 before = momentumWorld();
		const double energyBefore = energy();
		run(sim, 60.0, 0.0);
		CHECK(length(momentumWorld() - before) < 1e-6 * length(before));
		CHECK(energy() == doctest::Approx(energyBefore).epsilon(1e-9));
	}
}

TEST_CASE("the same inputs give exactly the same flight, bit for bit")
{
	auto fly = [] {
		SimulationConfig config = earthConfig();
		config.engine = {30000.0, 300.0};
		RigidBodyState start;
		start.position = {kEarthEquatorialRadius, 0.0, 0.0};
		start.propellantMass = 800.0;
		start.angularVelocity = {0.01, 0.02, 0.03};
		Simulation sim(config, start);
		for (int i = 0; i < 40000; ++i)
		{
			sim.step(i % 1000 < 700 ? 1.0 : 0.4);
		}
		return sim.state();
	};
	const RigidBodyState a = fly();
	const RigidBodyState b = fly();
	CHECK(std::memcmp(&a, &b, sizeof(RigidBodyState)) == 0);
}
