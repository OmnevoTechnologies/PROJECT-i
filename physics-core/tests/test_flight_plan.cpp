// Step 9 tests: flight plan with phases (vertical rise, gradual pitch-over, engine cutoff),
// guidance, and a full planned flight. The plan and ship are made-up test values.
#include "doctest.h"

#include "physics_core/constants.h"
#include "physics_core/flight.h"
#include "physics_core/flight_plan.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>

using namespace physics_core;

namespace
{
	constexpr double kPi = 3.14159265358979323846;
	constexpr double kDegrees = 180.0 / kPi;

	std::string readExample(const char* fileName)
	{
		std::ifstream file(std::string(PHYSICS_CORE_EXAMPLES_DIR) + "/" + fileName);
		std::stringstream text;
		text << file.rdbuf();
		return text.str();
	}

	FlightPlan examplePlan()
	{
		const FlightPlanLoadResult result = loadFlightPlanFromJson(readExample("rise-pitch-cutoff.plan.json"));
		for (const std::string& error : result.errors) MESSAGE(error);
		REQUIRE(result.ok);
		return result.plan;
	}

	Ship exampleShip()
	{
		const ShipLoadResult result = loadShipFromJson(readExample("two-stage-test-ship.json"));
		REQUIRE(result.ok);
		return result.ship;
	}

	// Up is +X at this launch site; the plan leans the ship towards +Y.
	const Vec3 kUp{1.0, 0.0, 0.0};
	const Vec3 kDownrange{0.0, 1.0, 0.0};

	Flight flightOnThePad()
	{
		RigidBodyState pad;
		pad.position = {kEarthEquatorialRadius, 0.0, 0.0};
		ShipSimulationConfig config;
		config.gravitationalParameter = kEarthGravitationalParameter;
		return Flight(exampleShip(), config, pad);
	}

	// True lean of the nose from straight up, towards downrange, in degrees.
	double truePitchDegrees(const Flight& flight)
	{
		const Vec3 nose = rotate(flight.truth().state().orientation, {1.0, 0.0, 0.0});
		return std::atan2(dot(nose, kDownrange), dot(nose, kUp)) * kDegrees;
	}
}

TEST_CASE("flight plan: the example plan loads, with its four phases")
{
	const FlightPlan plan = examplePlan();
	REQUIRE(plan.phases.size() == 4);
	CHECK(plan.phases[0].name == "Vertical rise");
	CHECK(plan.phases[1].pitchEnd == doctest::Approx(45.0 / kDegrees));
	CHECK(plan.phases[3].throttle == 0.0);
	CHECK(totalDuration(plan) == doctest::Approx(160.0));

	SUBCASE("saving and loading gives back the same plan")
	{
		const std::string saved = flightPlanToJson(plan);
		const FlightPlanLoadResult again = loadFlightPlanFromJson(saved);
		REQUIRE(again.ok);
		CHECK(flightPlanToJson(again.plan) == saved);
	}
}

TEST_CASE("flight plan: broken plans are refused with a plain explanation")
{
	CHECK_FALSE(loadFlightPlanFromJson("not a plan").ok);
	CHECK_FALSE(loadFlightPlanFromJson(readExample("two-stage-test-ship.json")).ok); // a ship is not a plan

	FlightPlan plan = examplePlan();
	CHECK(validateFlightPlan(plan).empty());
	SUBCASE("no phases")
	{
		plan.phases.clear();
		CHECK_FALSE(validateFlightPlan(plan).empty());
	}
	SUBCASE("a phase that takes no time")
	{
		plan.phases[1].duration = 0.0;
		CHECK_FALSE(validateFlightPlan(plan).empty());
	}
	SUBCASE("throttle above full")
	{
		plan.phases[0].throttle = 1.5;
		CHECK_FALSE(validateFlightPlan(plan).empty());
	}
	SUBCASE("a missing field in the file")
	{
		const FlightPlanLoadResult r = loadFlightPlanFromJson(R"({"format": "projecti-flight-plan", "version": 1,
			"phases": [ { "name": "Up", "duration_s": 5, "throttle": 1, "pitch_start_rad": 0 } ]})");
		CHECK_FALSE(r.ok);
		REQUIRE_FALSE(r.errors.empty());
		CHECK(r.errors[0].find("pitch_end_rad") != std::string::npos);
	}
}

TEST_CASE("guidance: the right phase, throttle and lean at each moment")
{
	const Guidance guidance(examplePlan(), Quat{}, kUp, kDownrange);

	GuidanceTarget t = guidance.targetAt(0.0);
	CHECK(t.phaseIndex == 0);
	CHECK(t.throttle == 1.0);
	CHECK(t.pitch == 0.0);

	t = guidance.targetAt(14.9);
	CHECK(t.phaseIndex == 0);
	CHECK(t.pitch == 0.0); // still straight up

	t = guidance.targetAt(65.0); // half-way through the 100 s pitch-over
	CHECK(t.phaseIndex == 1);
	CHECK(t.pitch * kDegrees == doctest::Approx(22.5));

	t = guidance.targetAt(130.0);
	CHECK(t.phaseIndex == 2);
	CHECK(t.pitch * kDegrees == doctest::Approx(45.0));
	CHECK(t.throttle == 1.0);

	t = guidance.targetAt(141.0);
	CHECK(t.phaseIndex == 3);
	CHECK(t.throttle == 0.0); // engine cutoff

	t = guidance.targetAt(500.0); // after the plan ends
	CHECK(t.phaseIndex == -1);
	CHECK(t.throttle == 0.0);
	CHECK(t.pitch * kDegrees == doctest::Approx(45.0)); // keeps its last heading

	SUBCASE("the command points the nose where the plan says")
	{
		const FlightCommand command = guidance.commandAt(65.0);
		const Vec3 nose = rotate(command.targetOrientation, {1.0, 0.0, 0.0});
		CHECK(nose.x == doctest::Approx(std::cos(22.5 / kDegrees)));
		CHECK(nose.y == doctest::Approx(std::sin(22.5 / kDegrees))); // leaning towards downrange
		CHECK(nose.z == doctest::Approx(0.0));
	}
	SUBCASE("the lean changes gradually, never in a jump between phases")
	{
		double previous = guidance.targetAt(0.0).pitch;
		for (double time = 0.0025; time < 170.0; time += 0.0025)
		{
			const double pitch = guidance.targetAt(time).pitch;
			CHECK(std::abs(pitch - previous) < 1e-4);
			previous = pitch;
		}
	}
}

TEST_CASE("a full planned flight: vertical rise, gradual pitch-over, engine cutoff")
{
	Flight flight = flightOnThePad();
	flight.setPlan(examplePlan(), kDownrange);
	const double startRadius = length(flight.truth().state().position);

	std::string table = "\n   time  phase                      plan lean  true lean   altitude  speed   thrust\n";
	double worstLeanDuringRise = 0.0;
	double worstTrackingError = 0.0;
	double worstOutOfPlane = 0.0;
	double propellantAtCutoff = -1.0;

	const int steps = 400 * 160;
	for (int i = 1; i <= steps; ++i)
	{
		const GuidanceTarget target = flight.planTarget(); // what the plan wants during this step
		flight.step();
		const double time = flight.truth().time();
		const double lean = truePitchDegrees(flight);

		if (target.phaseIndex == 0) worstLeanDuringRise = std::max(worstLeanDuringRise, std::abs(lean));
		if (target.phaseIndex >= 0 && target.phaseIndex <= 2)
		{
			worstTrackingError = std::max(worstTrackingError, std::abs(lean - target.pitch * kDegrees));
		}
		worstOutOfPlane = std::max(worstOutOfPlane, std::abs(flight.truth().state().position.z));
		if (target.phaseIndex == 3 && propellantAtCutoff < 0.0)
		{
			propellantAtCutoff = flight.truth().state().propellantMass;
		}
		if (i % (400 * 20) == 0 || i == 400 * 15)
		{
			const FlightPlan& plan = examplePlan();
			char line[160];
			std::snprintf(line, sizeof(line), "  %4.0f s  %-25s %6.1f deg %6.1f deg  %7.1f km  %5.0f m/s  %4.0f kN\n",
			              time, target.phaseIndex >= 0 ? plan.phases[static_cast<std::size_t>(target.phaseIndex)].name.c_str() : "(plan over)",
			              target.pitch * kDegrees, lean,
			              (length(flight.truth().state().position) - startRadius) / 1000.0,
			              length(flight.truth().state().velocity), flight.truth().lastThrust() / 1000.0);
			table += line;
		}
	}
	MESSAGE(table);
	MESSAGE("worst lean during vertical rise " << worstLeanDuringRise << " deg; worst gap between plan and ship "
	        << worstTrackingError << " deg");

	// Vertical rise: straight up.
	CHECK(worstLeanDuringRise < 0.05);
	// Pitch-over and hold: the ship follows the plan closely the whole way.
	CHECK(worstTrackingError < 1.0);
	CHECK(truePitchDegrees(flight) == doctest::Approx(45.0).epsilon(0.01));
	// It flew downrange, in the plane it was told to, and climbed.
	CHECK(flight.truth().state().velocity.y > 500.0);
	CHECK(worstOutOfPlane < 1e-6);
	CHECK(length(flight.truth().state().position) - startRadius > 50000.0);

	// Engine cutoff: the engine stopped on the plan's command with propellant still in the tanks,
	// and none has been used since.
	CHECK(flight.truth().lastThrust() == 0.0);
	CHECK(propellantAtCutoff > 1000.0);
	CHECK(flight.truth().state().propellantMass == propellantAtCutoff);
}

TEST_CASE("a plan takes over from the pilot, and hands back")
{
	Flight flight = flightOnThePad();
	flight.setPlan(examplePlan(), kDownrange);
	CHECK(flight.hasPlan());

	FlightCommand pilot;
	pilot.throttle = 0.0; // the pilot tries to shut the engine down mid-plan
	flight.setCommand(pilot);
	for (int i = 0; i < 400; ++i) flight.step();
	CHECK(flight.truth().lastThrust() > 0.0); // the plan is in charge

	flight.clearPlan();
	flight.setCommand(pilot);
	for (int i = 0; i < 400; ++i) flight.step();
	CHECK(flight.truth().lastThrust() == 0.0); // now the pilot is
}

TEST_CASE("planned flights are repeatable, bit for bit")
{
	auto fly = [] {
		Flight flight = flightOnThePad();
		flight.setPlan(examplePlan(), kDownrange);
		for (int i = 0; i < 400 * 60; ++i) flight.step();
		return flight.truth().state();
	};
	const RigidBodyState a = fly();
	const RigidBodyState b = fly();
	CHECK(std::memcmp(&a, &b, sizeof(RigidBodyState)) == 0);
}
