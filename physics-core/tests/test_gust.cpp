// Step 7 tests: wind gusts, and the side-by-side comparison of P-only against PD control.
// Gust strengths and the test ship are made-up round numbers, not real weather or vehicles.
#include "doctest.h"

#include "physics_core/constants.h"
#include "physics_core/flight.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <vector>

using namespace physics_core;

namespace
{
	constexpr double kPi = 3.14159265358979323846;
	constexpr double kDegrees = 180.0 / kPi;

	Ship exampleShip(double gainP, double gainD)
	{
		std::ifstream file(std::string(PHYSICS_CORE_EXAMPLES_DIR) + "/two-stage-test-ship.json");
		std::stringstream text;
		text << file.rdbuf();
		ShipLoadResult result = loadShipFromJson(text.str());
		REQUIRE(result.ok);
		for (Part& part : result.ship.parts)
		{
			if (part.type == PartType::FlightComputer)
			{
				part.gainP = gainP;
				part.gainD = gainD;
			}
		}
		return result.ship;
	}

	// Gusts that hit the nose (35 m up the ship) between 20 and 30 s into the flight.
	GustRange noseGusts()
	{
		GustRange range;
		range.earliestStart = 20.0;
		range.latestStart = 30.0;
		range.shortest = 2.0;
		range.longest = 4.0;
		range.weakest = 20000.0;
		range.strongest = 60000.0;
		range.point = {35.0, 0.0, 0.0};
		return range;
	}

	double tiltDegrees(const Flight& flight)
	{
		const Vec3 nose = rotate(flight.truth().state().orientation, {1.0, 0.0, 0.0});
		return std::acos(std::clamp(nose.x, -1.0, 1.0)) * kDegrees;
	}

	struct GustRun
	{
		double worstTilt = 0.0;       // degrees
		double tiltAt60s = 0.0;       // degrees, half a minute after the gust
		double worstTiltLate = 0.0;   // degrees, worst between 50 s and 60 s
		double steadyAfter = -1.0;    // s after the gust ends when tilt stays under 0.05 degrees; -1 = never
		double worstGimbal = 0.0;     // rad
		std::vector<double> tiltEachSecond;
		RigidBodyState finalState;
	};

	GustRun flyThroughGust(double gainP, double gainD, const Gust& gust)
	{
		RigidBodyState pad;
		pad.position = {kEarthEquatorialRadius, 0.0, 0.0};
		ShipSimulationConfig config;
		config.gravitationalParameter = kEarthGravitationalParameter;
		Flight flight(exampleShip(gainP, gainD), config, pad);
		FlightCommand command;
		command.throttle = 1.0;
		flight.setCommand(command);
		flight.addGust(gust);

		GustRun run;
		const double gustEnd = gust.startTime + gust.duration;
		double lastTimeOutside = gustEnd;
		for (int i = 0; i < 400 * 60; ++i)
		{
			flight.step();
			const double time = flight.truth().time();
			const double tilt = tiltDegrees(flight);
			run.worstTilt = std::max(run.worstTilt, tilt);
			if (time >= 50.0) run.worstTiltLate = std::max(run.worstTiltLate, tilt);
			if (time >= gustEnd && tilt > 0.05) lastTimeOutside = time;
			const GimbalActuator& gimbal = flight.truth().gimbal(0);
			run.worstGimbal = std::max({run.worstGimbal, std::abs(gimbal.angleY()), std::abs(gimbal.angleZ())});
			if ((i + 1) % 400 == 0) run.tiltEachSecond.push_back(tilt);
		}
		run.tiltAt60s = tiltDegrees(flight);
		run.steadyAfter = lastTimeOutside < 59.0 ? lastTimeOutside - gustEnd : -1.0;
		run.finalState = flight.truth().state();
		return run;
	}
}

TEST_CASE("gust: builds smoothly to its peak and dies away")
{
	Gust gust;
	gust.startTime = 10.0;
	gust.duration = 4.0;
	gust.peakForce = {0.0, 1000.0, 0.0};
	CHECK(gustForce(gust, 9.9).y == 0.0);                       // calm before
	CHECK(gustForce(gust, 11.0).y == doctest::Approx(500.0));   // half strength a quarter of the way in
	CHECK(gustForce(gust, 12.0).y == doctest::Approx(1000.0));  // peak in the middle
	CHECK(gustForce(gust, 13.0).y == doctest::Approx(500.0));
	CHECK(gustForce(gust, 14.1).y == 0.0);                      // calm after
}

TEST_CASE("gust: the same seed always gives exactly the same gust")
{
	const Gust a = makeGust(2026, noseGusts());
	const Gust b = makeGust(2026, noseGusts());
	CHECK(std::memcmp(&a, &b, sizeof(Gust)) == 0);

	const Gust other = makeGust(2027, noseGusts());
	CHECK(other.startTime != a.startTime);

	SUBCASE("every gust stays inside the range asked for, and blows sideways")
	{
		for (std::uint64_t seed = 0; seed < 500; ++seed)
		{
			const Gust g = makeGust(seed, noseGusts());
			CHECK(g.startTime >= 20.0);
			CHECK(g.startTime < 30.0);
			CHECK(g.duration >= 2.0);
			CHECK(g.duration < 4.0);
			CHECK(length(g.peakForce) >= 20000.0 - 1e-6);
			CHECK(length(g.peakForce) < 60000.0);
			CHECK(g.peakForce.x == doctest::Approx(0.0)); // no part of it along "up"
		}
	}

	SUBCASE("the random numbers are fixed by the algorithm, not by the compiler")
	{
		// First outputs of SplitMix64 from seed 0, from the algorithm's published reference code.
		SeededRandom random(0);
		CHECK(random.next() == 0xE220A8397B1DCDAFULL);
		CHECK(random.next() == 0x6E789E6AA1B965F4ULL);
		CHECK(random.next() == 0x06C45D188009454FULL);
	}
}

TEST_CASE("gust: a push at the nose both shoves the ship sideways and twists it")
{
	Gust gust;
	gust.startTime = 1.0;
	gust.duration = 2.0;
	gust.peakForce = {0.0, 500.0, 0.0}; // gentle, so the ship barely turns while it is being pushed
	gust.point = {35.0, 0.0, 0.0};

	Flight flight(exampleShip(0.0, 0.0), ShipSimulationConfig{}, RigidBodyState{}); // engines off, no steering
	flight.addGust(gust);
	for (int i = 0; i < 400 * 4; ++i) flight.step();

	// Sideways speed = impulse / mass. A one-minus-cosine gust delivers peak x duration / 2:
	// 500 x 2 / 2 = 500 N s, on 100,000 kg: 0.005 m/s.
	CHECK(flight.truth().state().velocity.y == doctest::Approx(0.005).epsilon(1e-6));
	// Twist = impulse x lever arm / inertia. The nose is ahead of the balance point, and a push
	// towards +Y there turns the nose towards +Y: a positive turn about Z.
	const MassSummary mass = flight.truth().massSummary();
	const double expectedSpin = 500.0 * (35.0 - mass.centreOfMass.x) / mass.inertia.m[2][2];
	CHECK(flight.truth().state().angularVelocity.z == doctest::Approx(expectedSpin).epsilon(1e-5));
	CHECK(expectedSpin > 0.0);
}

TEST_CASE("side by side: the same gust against P-only and PD control")
{
	const Gust gust = makeGust(7, noseGusts());
	MESSAGE("gust (seed 7): starts " << gust.startTime << " s, lasts " << gust.duration
	        << " s, peak " << length(gust.peakForce) / 1000.0 << " kN at the nose");

	const GustRun pOnly = flyThroughGust(1.0, 0.0, gust);
	const GustRun pd = flyThroughGust(1.0, 0.7, gust);

	std::string table = "\n  time   P-only tilt   PD tilt   (degrees)\n";
	for (std::size_t second = 19; second < 60; second += 4)
	{
		char line[96];
		std::snprintf(line, sizeof(line), "  %3zu s   %9.3f   %8.3f\n", second + 1,
		              pOnly.tiltEachSecond[second], pd.tiltEachSecond[second]);
		table += line;
	}
	MESSAGE(table);
	MESSAGE("P-only: worst tilt " << pOnly.worstTilt << " deg, still swinging up to "
	        << pOnly.worstTiltLate << " deg in the last 10 s");
	MESSAGE("PD:     worst tilt " << pd.worstTilt << " deg, steady " << pd.steadyAfter
	        << " s after the gust ended, " << pd.tiltAt60s << " deg at 60 s");

	// PD: knocked off line, then back and steady.
	CHECK(pd.worstTilt < 3.0);
	CHECK(pd.steadyAfter >= 0.0);
	CHECK(pd.steadyAfter < 10.0);
	CHECK(pd.worstTiltLate < 0.01);
	CHECK(pd.worstGimbal <= 0.1);

	// P-only: nothing brakes the swing, so it never settles.
	CHECK(pOnly.steadyAfter < 0.0);
	CHECK(pOnly.worstTiltLate > 10.0 * pd.worstTiltLate);
	CHECK(pOnly.worstTilt > pd.worstTilt);

	SUBCASE("the comparison is repeatable: same gust, same result, bit for bit")
	{
		const GustRun again = flyThroughGust(1.0, 0.7, makeGust(7, noseGusts()));
		CHECK(std::memcmp(&again.finalState, &pd.finalState, sizeof(RigidBodyState)) == 0);
	}

	SUBCASE("a different seed is a different test")
	{
		const GustRun other = flyThroughGust(1.0, 0.7, makeGust(8, noseGusts()));
		CHECK(std::memcmp(&other.finalState, &pd.finalState, sizeof(RigidBodyState)) != 0);
		CHECK(other.worstTiltLate < 0.01); // PD copes with that one too
	}
}
