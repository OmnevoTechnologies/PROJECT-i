// Step 8 tests: a realistic gyro (sample rate, noise, bias, resolution, range), and how much
// worse the ship flies with one than with a perfect sensor.
//
// REAL FIGURES USED (the "good gyro"): Analog Devices ADIS16495-1, a tactical-grade unit.
//   In-run bias stability 0.8 deg/hr, angular random walk 0.09 deg/sqrt(hr), range +/-125 deg/s.
//   Source: Analog Devices product page, https://www.analog.com/en/products/adis16495.html
//   CAVEAT: these three figures were confirmed through a web search of that page. The datasheet
//   itself could not be opened from this session, so its full table has not been checked.
// Everything else here (the "poor gyro", sample rates, resolution) is a made-up test value.
#include "doctest.h"

#include "physics_core/constants.h"
#include "physics_core/flight.h"
#include "physics_core/sensors.h"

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
	constexpr double kDt = kDefaultTimeStepSeconds;

	ImuSettings goodGyro()
	{
		ImuSettings s;
		s.noiseDensity = 0.09 / 60.0 / kDegrees; // 0.09 deg/sqrt(hr) = 0.0015 deg/s/sqrt(Hz)
		s.biasSigma = 0.8 / 3600.0 / kDegrees;   // 0.8 deg/hr
		s.range = 125.0 / kDegrees;
		s.sampleRateHz = 400.0;                  // assumption, not a datasheet figure
		return s;
	}

	ImuSettings poorGyro() // made-up values for a cheap, coarse sensor
	{
		ImuSettings s;
		s.noiseDensity = 0.05 / kDegrees;
		s.biasSigma = 0.2 / kDegrees;
		s.biasWalk = 0.002 / kDegrees;
		s.resolution = 0.05 / kDegrees;
		s.range = 250.0 / kDegrees;
		s.sampleRateHz = 50.0;
		return s;
	}

	RigidBodyState turningAt(double zRate)
	{
		RigidBodyState state;
		state.angularVelocity = {0.0, 0.0, zRate};
		return state;
	}

	Ship lopsidedShip(const ImuSettings& gyro)
	{
		std::ifstream file(std::string(PHYSICS_CORE_EXAMPLES_DIR) + "/two-stage-test-ship.json");
		std::stringstream text;
		text << file.rdbuf();
		ShipLoadResult result = loadShipFromJson(text.str());
		REQUIRE(result.ok);
		for (Part& part : result.ship.parts)
		{
			if (part.type == PartType::PayloadBay) part.position.y = 0.3;
			if (part.type == PartType::Imu)
			{
				part.sampleRateHz = gyro.sampleRateHz;
				part.noiseDensity = gyro.noiseDensity;
				part.biasSigma = gyro.biasSigma;
				part.biasWalk = gyro.biasWalk;
				part.resolution = gyro.resolution;
				part.range = gyro.range;
			}
		}
		return result.ship;
	}

	struct BurnReport
	{
		double worstTiltAfter10s = 0.0; // degrees, true
		double finalTilt = 0.0;         // degrees, true
		double beliefError = 0.0;       // degrees between what the computer believes and the truth, at burn-out
		double swivelTravel = 0.0;      // degrees the nozzle moved in total: wear and tear
		RigidBodyState finalState;
	};

	BurnReport flyFullBurn(const Ship& ship, std::uint64_t seed)
	{
		RigidBodyState pad;
		pad.position = {kEarthEquatorialRadius, 0.0, 0.0};
		pad.orientation = quatFromAxisAngle({0.0, 0.0, 1.0}, 2.0 / kDegrees);
		ShipSimulationConfig config;
		config.gravitationalParameter = kEarthGravitationalParameter;
		config.seed = seed;
		Flight flight(ship, config, pad);
		FlightCommand command;
		command.throttle = 1.0;
		command.targetOrientation = Quat{};
		flight.setCommand(command);

		BurnReport report;
		double previousY = 0.0;
		double previousZ = 0.0;
		auto tilt = [&] {
			const Vec3 nose = rotate(flight.truth().state().orientation, {1.0, 0.0, 0.0});
			return std::acos(std::clamp(nose.x, -1.0, 1.0)) * kDegrees;
		};
		while (flight.truth().state().propellantMass > 0.0 && flight.truth().time() < 400.0)
		{
			flight.step();
			if (flight.truth().time() > 10.0) report.worstTiltAfter10s = std::max(report.worstTiltAfter10s, tilt());
			const GimbalActuator& gimbal = flight.truth().gimbal(0);
			report.swivelTravel += (std::abs(gimbal.angleY() - previousY) + std::abs(gimbal.angleZ() - previousZ)) * kDegrees;
			previousY = gimbal.angleY();
			previousZ = gimbal.angleZ();
		}
		report.finalTilt = tilt();
		const Quat truth = flight.truth().state().orientation;
		const Quat diff = Quat{truth.w, -truth.x, -truth.y, -truth.z} * flight.computer().estimatedOrientation();
		report.beliefError = 2.0 * std::asin(std::min(1.0, std::sqrt(diff.x * diff.x + diff.y * diff.y + diff.z * diff.z))) * kDegrees;
		report.finalState = flight.truth().state();
		return report;
	}
}

TEST_CASE("gyro: with every imperfection off, the reading equals the truth")
{
	ImuSensor perfect(ImuSettings{}, kDt, 1);
	CHECK(perfect.read(turningAt(0.123)).angularVelocity.z == 0.123);
	ImuSensor byDefault;
	CHECK(byDefault.read(turningAt(-0.5)).angularVelocity.z == -0.5);
}

TEST_CASE("gyro: sample rate - it reports only so often, repeating itself in between")
{
	ImuSettings s;
	s.sampleRateHz = 100.0; // every 4th physics step
	ImuSensor gyro(s, kDt, 1);
	CHECK(gyro.read(turningAt(1.0)).angularVelocity.z == 1.0); // fresh sample
	CHECK(gyro.read(turningAt(2.0)).angularVelocity.z == 1.0); // stale
	CHECK(gyro.read(turningAt(3.0)).angularVelocity.z == 1.0);
	CHECK(gyro.read(turningAt(4.0)).angularVelocity.z == 1.0);
	CHECK(gyro.read(turningAt(5.0)).angularVelocity.z == 5.0); // next sample
}

TEST_CASE("gyro: resolution - readings come in steps")
{
	ImuSettings s;
	s.resolution = 0.01;
	ImuSensor gyro(s, kDt, 1);
	CHECK(gyro.read(turningAt(0.1234)).angularVelocity.z == doctest::Approx(0.12));
	CHECK(gyro.read(turningAt(0.004)).angularVelocity.z == doctest::Approx(0.0)); // too slow to register
	CHECK(gyro.read(turningAt(-0.026)).angularVelocity.z == doctest::Approx(-0.03));
}

TEST_CASE("gyro: range - turning faster than the limit reads as the limit")
{
	ImuSettings s;
	s.range = 2.0;
	ImuSensor gyro(s, kDt, 1);
	CHECK(gyro.read(turningAt(5.0)).angularVelocity.z == 2.0);
	CHECK(gyro.read(turningAt(-5.0)).angularVelocity.z == -2.0);
	CHECK(gyro.read(turningAt(1.5)).angularVelocity.z == 1.5);
}

TEST_CASE("gyro: noise - readings jitter around the truth by the stated amount")
{
	ImuSettings s;
	s.noiseDensity = 0.001; // rad/s per sqrt(Hz)
	s.sampleRateHz = 100.0;
	ImuSensor gyro(s, kDt, 42);
	// Expected spread per reading = density x sqrt(sample rate) = 0.001 x 10 = 0.01 rad/s.
	double sum = 0.0;
	double sumSquares = 0.0;
	const int samples = 20000;
	for (int i = 0; i < samples * 4; ++i)
	{
		const double reading = gyro.read(turningAt(0.5)).angularVelocity.z;
		if (i % 4 == 0)
		{
			sum += reading;
			sumSquares += (reading - 0.5) * (reading - 0.5);
		}
	}
	CHECK(sum / samples == doctest::Approx(0.5).epsilon(0.001));              // centred on the truth
	CHECK(std::sqrt(sumSquares / samples) == doctest::Approx(0.01).epsilon(0.03)); // with the right spread
}

TEST_CASE("gyro: bias - a constant hidden error, different each flight, that can wander")
{
	ImuSettings s;
	s.biasSigma = 0.01;
	ImuSensor first(s, kDt, 1);
	ImuSensor second(s, kDt, 2);
	ImuSensor firstAgain(s, kDt, 1);
	CHECK(first.bias().z != 0.0);
	CHECK(first.bias().z != second.bias().z);     // another flight, another bias
	CHECK(first.bias().z == firstAgain.bias().z); // same seed, same bias
	// With no noise, a still ship reads exactly the bias, every time.
	CHECK(first.read(turningAt(0.0)).angularVelocity.z == first.bias().z);

	SUBCASE("typical size matches the setting")
	{
		double sumSquares = 0.0;
		for (std::uint64_t seed = 0; seed < 2000; ++seed)
		{
			const ImuSensor gyro(s, kDt, seed);
			sumSquares += gyro.bias().x * gyro.bias().x;
		}
		CHECK(std::sqrt(sumSquares / 2000.0) == doctest::Approx(0.01).epsilon(0.05));
	}
	SUBCASE("a wandering bias drifts away from where it started")
	{
		ImuSettings walking;
		walking.biasWalk = 0.001;
		ImuSensor gyro(walking, kDt, 5);
		CHECK(gyro.bias().z == 0.0);
		for (int i = 0; i < 400 * 100; ++i) gyro.read(turningAt(0.0));
		// After 100 s the typical wander is 0.001 x sqrt(100) = 0.01 rad/s.
		CHECK(std::abs(gyro.bias().z) > 0.0005);
		CHECK(std::abs(gyro.bias().z) < 0.05);
	}
}

TEST_CASE("a flight computer with no gyro is blind")
{
	Ship ship = lopsidedShip(ImuSettings{});
	ship.parts.erase(std::remove_if(ship.parts.begin(), ship.parts.end(),
	                 [](const Part& part) { return part.type == PartType::Imu; }), ship.parts.end());
	const BurnReport report = flyFullBurn(ship, 1);
	CHECK(report.worstTiltAfter10s > 90.0); // it never notices it is falling over
}

TEST_CASE("degradation: the same flight with a perfect, a good and a poor gyro")
{
	const BurnReport perfect = flyFullBurn(lopsidedShip(ImuSettings{}), 11);
	const BurnReport good = flyFullBurn(lopsidedShip(goodGyro()), 11);
	const BurnReport poor = flyFullBurn(lopsidedShip(poorGyro()), 11);

	char table[512];
	std::snprintf(table, sizeof(table),
		"\n  gyro      worst tilt after 10 s   tilt at burn-out   belief wrong by   nozzle travel\n"
		"  perfect   %12.3f deg        %9.3f deg     %9.4f deg   %9.1f deg\n"
		"  good      %12.3f deg        %9.3f deg     %9.4f deg   %9.1f deg\n"
		"  poor      %12.3f deg        %9.3f deg     %9.4f deg   %9.1f deg\n",
		perfect.worstTiltAfter10s, perfect.finalTilt, perfect.beliefError, perfect.swivelTravel,
		good.worstTiltAfter10s, good.finalTilt, good.beliefError, good.swivelTravel,
		poor.worstTiltAfter10s, poor.finalTilt, poor.beliefError, poor.swivelTravel);
	MESSAGE(table);

	// Perfect: belief and truth agree; the ship holds its small steady lean (see step 6).
	CHECK(perfect.beliefError < 0.001);
	CHECK(perfect.finalTilt < 0.5);

	// Good (tactical-grade figures): barely distinguishable in a two-and-a-half minute burn.
	CHECK(good.beliefError < 0.2);
	CHECK(good.finalTilt < 0.5);

	// Poor: the hidden bias makes the computer's belief drift away from the truth. It steers to
	// keep its BELIEF upright, so the real ship leans further and further.
	CHECK(poor.beliefError > 10.0 * good.beliefError);
	CHECK(poor.finalTilt > 5.0 * perfect.finalTilt);
	CHECK(poor.beliefError > 1.0);
	// And the noise makes it fidget: the nozzle works much harder for a worse result.
	CHECK(poor.swivelTravel > 3.0 * perfect.swivelTravel);

	SUBCASE("noisy flights are still repeatable: same seed, same flight, bit for bit")
	{
		const BurnReport again = flyFullBurn(lopsidedShip(poorGyro()), 11);
		CHECK(std::memcmp(&again.finalState, &poor.finalState, sizeof(RigidBodyState)) == 0);
		const BurnReport otherSeed = flyFullBurn(lopsidedShip(poorGyro()), 12);
		CHECK(std::memcmp(&otherSeed.finalState, &poor.finalState, sizeof(RigidBodyState)) != 0);
	}
}

TEST_CASE("gyro settings save and load with the ship (format version 3)")
{
	const Ship ship = lopsidedShip(poorGyro());
	const ShipLoadResult again = loadShipFromJson(shipToJson(ship));
	REQUIRE(again.ok);
	for (const Part& part : again.ship.parts)
	{
		if (part.type != PartType::Imu) continue;
		CHECK(part.sampleRateHz == 50.0);
		CHECK(part.noiseDensity == poorGyro().noiseDensity);
		CHECK(part.biasSigma == poorGyro().biasSigma);
		CHECK(part.biasWalk == poorGyro().biasWalk);
		CHECK(part.resolution == poorGyro().resolution);
		CHECK(part.range == poorGyro().range);
	}
}
