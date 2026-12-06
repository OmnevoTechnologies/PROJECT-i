// Step 6 tests: the first flight computer. A PD controller with perfect sensors must hold a
// deliberately lopsided ship upright through a full first-stage burn.
// Test ships are made-up round numbers, not real vehicles.
#include "doctest.h"

#include "physics_core/constants.h"
#include "physics_core/flight.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <sstream>

using namespace physics_core;

namespace
{
	constexpr double kPi = 3.14159265358979323846;
	constexpr double kDegrees = 180.0 / kPi;

	Ship exampleShip()
	{
		std::ifstream file(std::string(PHYSICS_CORE_EXAMPLES_DIR) + "/two-stage-test-ship.json");
		std::stringstream text;
		text << file.rdbuf();
		const ShipLoadResult result = loadShipFromJson(text.str());
		REQUIRE(result.ok);
		return result.ship;
	}

	// The example ship made awkward: its payload sits 0.3 m off-centre, so the engine's push
	// no longer passes through the balance point and constantly tries to tip the ship over.
	Ship lopsidedShip()
	{
		Ship ship = exampleShip();
		for (Part& part : ship.parts)
		{
			if (part.type == PartType::PayloadBay) part.position.y = 0.3;
		}
		return ship;
	}

	void setGains(Ship& ship, double p, double d)
	{
		for (Part& part : ship.parts)
		{
			if (part.type == PartType::FlightComputer)
			{
				part.gainP = p;
				part.gainD = d;
			}
		}
	}

	// On the launch pad at Earth's equator, nose straight up (+X is "up" here).
	RigidBodyState onThePad(double tiltDegrees = 0.0)
	{
		RigidBodyState state;
		state.position = {kEarthEquatorialRadius, 0.0, 0.0};
		state.orientation = quatFromAxisAngle({0.0, 0.0, 1.0}, tiltDegrees / kDegrees);
		return state;
	}

	ShipSimulationConfig earth()
	{
		ShipSimulationConfig config;
		config.gravitationalParameter = kEarthGravitationalParameter;
		return config;
	}

	// Angle between the ship's nose and straight up, in degrees. Uses the TRUE state.
	double tiltFromVertical(const Flight& flight)
	{
		const Vec3 nose = rotate(flight.truth().state().orientation, {1.0, 0.0, 0.0});
		return std::acos(std::clamp(nose.x, -1.0, 1.0)) * kDegrees;
	}

	struct BurnResult
	{
		double worstTilt = 0.0;          // degrees, any time in the burn
		double worstTiltAfter10s = 0.0;  // degrees, once the controller has had time to settle
		double finalTilt = 0.0;
		double worstGimbal = 0.0;        // rad
		double burnTime = 0.0;
		double finalSpeed = 0.0;
	};

	BurnResult flyFullBurn(Flight& flight)
	{
		FlightCommand command;
		command.throttle = 1.0;
		command.targetOrientation = Quat{}; // nose straight up
		flight.setCommand(command);

		BurnResult result;
		while (flight.truth().state().propellantMass > 0.0 && flight.truth().time() < 400.0)
		{
			flight.step();
			const double tilt = tiltFromVertical(flight);
			result.worstTilt = std::max(result.worstTilt, tilt);
			if (flight.truth().time() > 10.0) result.worstTiltAfter10s = std::max(result.worstTiltAfter10s, tilt);
			const GimbalActuator& gimbal = flight.truth().gimbal(0);
			result.worstGimbal = std::max({result.worstGimbal, std::abs(gimbal.angleY()), std::abs(gimbal.angleZ())});
		}
		result.finalTilt = tiltFromVertical(flight);
		result.burnTime = flight.truth().time();
		result.finalSpeed = length(flight.truth().state().velocity);
		return result;
	}
}

TEST_CASE("without a working flight computer, a lopsided ship tumbles")
{
	Ship ship = lopsidedShip();
	setGains(ship, 0.0, 0.0); // computer fitted but not tuned: it never moves the engine
	Flight flight(ship, earth(), onThePad(2.0));
	const BurnResult result = flyFullBurn(flight);
	MESSAGE("no control: worst tilt " << result.worstTilt << " degrees");
	CHECK(result.worstTilt > 90.0); // it went past horizontal
}

TEST_CASE("PD controller with perfect sensors holds the ship vertical through a full burn")
{
	// Starts 2 degrees off vertical, with the off-centre payload trying to tip it the whole way.
	Flight flight(lopsidedShip(), earth(), onThePad(2.0));
	REQUIRE(flight.hasFlightComputer());
	const BurnResult result = flyFullBurn(flight);

	MESSAGE("PD control: worst tilt " << result.worstTilt << " deg, worst after 10 s "
	        << result.worstTiltAfter10s << " deg, at burn-out " << result.finalTilt << " deg");
	MESSAGE("burn lasted " << result.burnTime << " s; largest engine swivel "
	        << result.worstGimbal * kDegrees << " deg of " << 0.1 * kDegrees << " allowed");

	CHECK(result.worstTilt < 3.0);           // never worse than just after the 2 degree start
	CHECK(result.worstTiltAfter10s < 0.5);   // then held within half a degree
	CHECK(result.finalTilt < 0.5);
	CHECK(result.worstGimbal <= 0.1);        // the actuator's range was respected
	CHECK(result.burnTime == doctest::Approx(156.9).epsilon(0.01)); // the whole burn was flown
	CHECK(result.finalSpeed > 2000.0);       // and it went up, fast
}

TEST_CASE("the flight computer works from belief, not truth")
{
	Flight flight(lopsidedShip(), earth(), onThePad(2.0));
	FlightCommand command;
	command.throttle = 1.0;
	flight.setCommand(command);
	for (int i = 0; i < 400 * 20; ++i) flight.step();

	// The computer's belief comes from adding up gyro readings 100 times a second. With a
	// perfect gyro it stays very close to the truth, but it is a separate number.
	const Quat truth = flight.truth().state().orientation;
	const Quat belief = flight.computer().estimatedOrientation();
	const Quat diff = Quat{truth.w, -truth.x, -truth.y, -truth.z} * belief;
	const double apartDegrees = 2.0 * std::asin(std::min(1.0, std::sqrt(diff.x * diff.x + diff.y * diff.y + diff.z * diff.z))) * kDegrees;
	MESSAGE("after 20 s, belief and truth differ by " << apartDegrees << " degrees");
	CHECK(apartDegrees < 0.05);
	CHECK(std::memcmp(&truth, &belief, sizeof(Quat)) != 0);
}

TEST_CASE("the computer thinks at its own rate and holds its output in between")
{
	// A 20 Hz computer on 400 Hz physics changes its mind only every 20th step.
	Ship ship = lopsidedShip();
	for (Part& part : ship.parts)
	{
		if (part.type == PartType::FlightComputer) part.loopRateHz = 20;
	}
	Flight flight(ship, earth(), onThePad(2.0));
	FlightCommand command;
	command.throttle = 1.0;
	flight.setCommand(command);

	int changes = 0;
	double previous = 1.0e9;
	for (int i = 0; i < 400; ++i) // one second
	{
		flight.step();
		if (flight.lastControl().gimbalZ != previous) ++changes;
		previous = flight.lastControl().gimbalZ;
	}
	CHECK(changes == 20);

	SUBCASE("even a slow 20 Hz computer still holds this ship upright")
	{
		Flight slow(ship, earth(), onThePad(2.0));
		const BurnResult result = flyFullBurn(slow);
		MESSAGE("20 Hz computer: worst tilt after 10 s " << result.worstTiltAfter10s << " deg");
		CHECK(result.worstTiltAfter10s < 1.0);
	}
}

TEST_CASE("the pilot commands a direction and the computer steers the ship there")
{
	Flight flight(exampleShip(), earth(), onThePad());
	FlightCommand command;
	command.throttle = 1.0;
	flight.setCommand(command);
	for (int i = 0; i < 400 * 5; ++i) flight.step();
	CHECK(tiltFromVertical(flight) < 0.01); // a balanced ship, told to stay up, stays up

	// Now ask for 5 degrees of lean.
	command.targetOrientation = quatFromAxisAngle({0.0, 0.0, 1.0}, 5.0 / kDegrees);
	flight.setCommand(command);
	for (int i = 0; i < 400 * 15; ++i) flight.step();
	MESSAGE("asked for 5 degrees of lean, got " << tiltFromVertical(flight) << " degrees");
	CHECK(tiltFromVertical(flight) == doctest::Approx(5.0).epsilon(0.02));
	const Vec3 nose = rotate(flight.truth().state().orientation, {1.0, 0.0, 0.0});
	CHECK(nose.y > 0.0); // and it leaned the way it was asked
}

TEST_CASE("a ship with no flight computer can burn but cannot steer")
{
	Ship ship = lopsidedShip();
	ship.parts.erase(std::remove_if(ship.parts.begin(), ship.parts.end(),
	                 [](const Part& part) { return part.type == PartType::FlightComputer; }), ship.parts.end());
	Flight flight(ship, earth(), onThePad(2.0));
	CHECK_FALSE(flight.hasFlightComputer());
	const BurnResult result = flyFullBurn(flight);
	CHECK(result.worstGimbal == 0.0);
	CHECK(result.worstTilt > 90.0);
}

TEST_CASE("controlled flights are repeatable, bit for bit")
{
	auto fly = [] {
		Flight flight(lopsidedShip(), earth(), onThePad(2.0));
		FlightCommand command;
		command.throttle = 1.0;
		flight.setCommand(command);
		for (int i = 0; i < 400 * 30; ++i) flight.step();
		return flight.truth().state();
	};
	const RigidBodyState a = fly();
	const RigidBodyState b = fly();
	CHECK(std::memcmp(&a, &b, sizeof(RigidBodyState)) == 0);
}
