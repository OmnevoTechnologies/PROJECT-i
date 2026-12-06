// Step 10 tests: the telemetry bus and the flight recorder.
#include "doctest.h"

#include "physics_core/constants.h"
#include "physics_core/flight.h"
#include "physics_core/flight_recorder.h"
#include "physics_core/telemetry.h"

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

	std::string readExample(const char* fileName)
	{
		std::ifstream file(std::string(PHYSICS_CORE_EXAMPLES_DIR) + "/" + fileName);
		std::stringstream text;
		text << file.rdbuf();
		return text.str();
	}

	Ship exampleShip(double gainD = 0.7)
	{
		ShipLoadResult result = loadShipFromJson(readExample("two-stage-test-ship.json"));
		REQUIRE(result.ok);
		for (Part& part : result.ship.parts)
		{
			if (part.type == PartType::FlightComputer) part.gainD = gainD;
		}
		return result.ship;
	}

	FlightPlan examplePlan()
	{
		const FlightPlanLoadResult result = loadFlightPlanFromJson(readExample("rise-pitch-cutoff.plan.json"));
		REQUIRE(result.ok);
		return result.plan;
	}

	Flight flightOnThePad(const Ship& ship, std::uint64_t seed = 0)
	{
		RigidBodyState pad;
		pad.position = {kEarthEquatorialRadius, 0.0, 0.0};
		ShipSimulationConfig config;
		config.gravitationalParameter = kEarthGravitationalParameter;
		config.seed = seed;
		return Flight(ship, config, pad);
	}

	Gust testGust()
	{
		Gust gust;
		gust.startTime = 5.0;
		gust.duration = 2.0;
		gust.peakForce = {0.0, 40000.0, 0.0};
		gust.point = {35.0, 0.0, 0.0};
		return gust;
	}

	// Fly the example plan for `seconds` with a gust, recording everything.
	FlightRecording recordFlight(const Ship& ship, double seconds)
	{
		Flight flight = flightOnThePad(ship);
		flight.startRecording();
		flight.setPlan(examplePlan(), {0.0, 1.0, 0.0});
		flight.addGust(testGust());
		const int steps = static_cast<int>(std::llround(seconds * 400.0));
		for (int i = 0; i < steps; ++i) flight.step();
		return flight.recording();
	}
}

TEST_CASE("telemetry bus: packets carry a stream id, a running count and the data")
{
	TelemetryBus bus;
	CHECK(bus.addStream({7, "test", {{"a", "m"}, {"b", "s"}}}));
	CHECK_FALSE(bus.addStream({7, "again", {}})); // ids are unique
	CHECK(bus.latest(7) == nullptr);              // nothing published yet

	bus.publish(7, 0.5, {1.0, 2.0});
	bus.publish(7, 1.0, {3.0, 4.0});
	REQUIRE(bus.latest(7) != nullptr);
	CHECK(bus.latest(7)->streamId == 7);
	CHECK(bus.latest(7)->count == 1); // second packet: counts go 0, 1, 2, ...
	CHECK(bus.latest(7)->time == 1.0);
	CHECK(bus.latestValue(7, "b") == 4.0);
	CHECK(bus.latestValue(7, "no_such_channel", -1.0) == -1.0);
	CHECK(bus.fresh().size() == 2);

	SUBCASE("a packet with the wrong number of values is not published")
	{
		bus.publish(7, 2.0, {9.0});
		CHECK(bus.latest(7)->count == 1);
		bus.publish(99, 2.0, {9.0}); // unknown stream
		CHECK(bus.fresh().size() == 2);
	}
}

TEST_CASE("a flight publishes every subsystem at a fixed rate")
{
	Flight flight = flightOnThePad(exampleShip());
	const TelemetryBus& bus = flight.telemetry();

	// The example ship has engines, a gyro and a flight computer, so all six streams exist.
	for (const char* name : {"vehicle", "engines", "imu", "flight_computer", "guidance", "environment"})
	{
		CHECK(bus.findStream(name) != nullptr);
	}
	// Every channel says what unit it is in.
	CHECK(bus.findStream("engines")->channels[1].name == "engine_1_gimbal_y");
	CHECK(bus.findStream("engines")->channels[1].unit == "rad");
	// The pad state is published at time zero.
	REQUIRE(bus.latest(stream::kVehicle) != nullptr);
	CHECK(bus.latest(stream::kVehicle)->count == 0);
	CHECK(bus.latest(stream::kVehicle)->time == 0.0);

	FlightCommand command;
	command.throttle = 1.0;
	flight.setCommand(command);

	// 50 packets a second on 400 Hz physics: one packet per stream every 8th step, none between.
	int stepsWithPackets = 0;
	for (int i = 1; i <= 400; ++i)
	{
		flight.step();
		if (!bus.fresh().empty())
		{
			++stepsWithPackets;
			CHECK(i % 8 == 0);
			CHECK(bus.fresh().size() == 6);
		}
	}
	CHECK(stepsWithPackets == 50);
	CHECK(bus.latest(stream::kVehicle)->count == 50); // 0 on the pad, then 50 more
	CHECK(bus.latest(stream::kVehicle)->time == doctest::Approx(1.0));

	SUBCASE("the numbers on the bus are the ship's real numbers")
	{
		const RigidBodyState& truth = flight.truth().state();
		CHECK(bus.latestValue(stream::kVehicle, "speed") == length(truth.velocity));
		CHECK(bus.latestValue(stream::kVehicle, "propellant") == truth.propellantMass);
		CHECK(bus.latestValue(stream::kVehicle, "mass") == flight.truth().totalMass());
		CHECK(bus.latestValue(stream::kEngines, "thrust") == doctest::Approx(1500000.0));
		CHECK(bus.latestValue(stream::kEngines, "engine_1_gimbal_z") == flight.truth().gimbal(0).angleZ());
		CHECK(bus.latestValue(stream::kFlightComputer, "command_throttle") == 1.0);
		CHECK(bus.latestValue(stream::kVehicle, "tilt_from_vertical") == doctest::Approx(0.0));
	}
}

TEST_CASE("a ship without a subsystem has no stream for it")
{
	Ship ship = exampleShip();
	ship.parts.erase(std::remove_if(ship.parts.begin(), ship.parts.end(), [](const Part& part) {
		return part.type == PartType::FlightComputer || part.type == PartType::Imu;
	}), ship.parts.end());
	const Flight flight = flightOnThePad(ship);
	CHECK(flight.telemetry().findStream("imu") == nullptr);
	CHECK(flight.telemetry().findStream("flight_computer") == nullptr);
	CHECK(flight.telemetry().findStream("vehicle") != nullptr);
}

TEST_CASE("flight recorder: a flight saved to text loads back with every number identical")
{
	const FlightRecording recording = recordFlight(exampleShip(), 30.0);
	// 6 streams x (1 on the pad + 50 a second x 30 s).
	CHECK(recording.packets.size() == 6 * (1 + 50 * 30));

	const std::string text = flightRecordingToText(recording);
	MESSAGE("30 s recording: " << recording.packets.size() << " packets, " << text.size() / 1024 << " kB of text");
	const FlightRecordingLoadResult loaded = loadFlightRecordingFromText(text);
	for (const std::string& error : loaded.errors) MESSAGE(error);
	REQUIRE(loaded.ok);
	const FlightRecording& again = loaded.recording;

	REQUIRE(again.packets.size() == recording.packets.size());
	bool identical = true;
	for (std::size_t i = 0; i < recording.packets.size(); ++i)
	{
		const TelemetryPacket& a = recording.packets[i];
		const TelemetryPacket& b = again.packets[i];
		identical = identical && a.streamId == b.streamId && a.count == b.count
			&& std::memcmp(&a.time, &b.time, sizeof(double)) == 0 && a.values.size() == b.values.size()
			&& std::memcmp(a.values.data(), b.values.data(), a.values.size() * sizeof(double)) == 0;
	}
	CHECK(identical);
	CHECK(flightRecordingToText(again) == text);

	SUBCASE("the recording says exactly what was flown")
	{
		CHECK(again.coreVersion == "0.1.0");
		CHECK(again.timeStep == 0.0025);
		CHECK(again.telemetryRateHz == 50);
		CHECK(again.gravitationalParameter == kEarthGravitationalParameter);
		CHECK(again.ship.parts.size() == 8); // the whole ship is stored in the recording
		CHECK(validateShip(again.ship).empty());
		REQUIRE(again.hasPlan);
		CHECK(again.plan.phases.size() == 4);
		CHECK(again.streams.size() == 6);
	}

	SUBCASE("no packet is missing: counts run 0, 1, 2, ... in every stream")
	{
		for (const TelemetryStream& stream : again.streams)
		{
			std::uint32_t expected = 0;
			for (const TelemetryPacket& packet : again.packets)
			{
				if (packet.streamId != stream.id) continue;
				CHECK(packet.count == expected);
				++expected;
			}
			CHECK(expected == 1501);
		}
	}

	SUBCASE("a channel can be pulled out as a series for graphs")
	{
		const std::vector<double> times = again.times("vehicle");
		const std::vector<double> speed = again.series("vehicle", "speed");
		const std::vector<double> gust = again.series("environment", "gust_force_y");
		REQUIRE(times.size() == 1501);
		REQUIRE(speed.size() == 1501);
		CHECK(times.front() == 0.0);
		CHECK(times.back() == doctest::Approx(30.0));
		CHECK(speed.front() == 0.0);
		CHECK(speed.back() > 100.0);
		// The gust (5 s to 7 s, peak 40 kN at 6 s) is in the record.
		CHECK(*std::max_element(gust.begin(), gust.end()) == doctest::Approx(40000.0).epsilon(0.001));
		CHECK(gust[50 * 4] == 0.0);
		CHECK(again.series("vehicle", "no_such_channel").empty());
	}
}

TEST_CASE("flight recorder: damaged or foreign files are refused with a plain explanation")
{
	const std::string text = flightRecordingToText(recordFlight(exampleShip(), 1.0));
	CHECK(loadFlightRecordingFromText(text).ok);

	CHECK_FALSE(loadFlightRecordingFromText("").ok);
	CHECK_FALSE(loadFlightRecordingFromText("hello").ok);
	CHECK_FALSE(loadFlightRecordingFromText(readExample("two-stage-test-ship.json")).ok);

	SUBCASE("a newer format version")
	{
		std::string newer = text;
		const std::string from = "\"version\":1";
		newer.replace(newer.find(from), from.size(), "\"version\":2");
		const FlightRecordingLoadResult r = loadFlightRecordingFromText(newer);
		CHECK_FALSE(r.ok);
	}
	SUBCASE("a packet cut off part-way through")
	{
		const FlightRecordingLoadResult r = loadFlightRecordingFromText(text.substr(0, text.size() - 20));
		CHECK_FALSE(r.ok);
		REQUIRE_FALSE(r.errors.empty());
		CHECK(r.errors[0].find("line") != std::string::npos);
	}
}

TEST_CASE("recordings make side-by-side comparison possible")
{
	// Same ship, same plan, same gust. One flight has the D gain, one does not.
	const FlightRecording pd = recordFlight(exampleShip(0.7), 20.0);
	const FlightRecording pOnly = recordFlight(exampleShip(0.0), 20.0);

	auto worstErrorDegrees = [](const FlightRecording& recording) {
		// How far the computer believed it was from where the plan wanted it to point.
		const std::vector<double> error = recording.series("flight_computer", "error_z");
		double worst = 0.0;
		for (double value : error) worst = std::max(worst, std::abs(value) * kDegrees);
		return worst;
	};
	MESSAGE("worst pointing error after the gust: PD " << worstErrorDegrees(pd) << " deg, P-only "
	        << worstErrorDegrees(pOnly) << " deg");
	CHECK(worstErrorDegrees(pOnly) > 2.0 * worstErrorDegrees(pd));

	// Both recordings line up packet for packet, so they can be replayed together.
	REQUIRE(pd.packets.size() == pOnly.packets.size());
	CHECK(pd.times("vehicle") == pOnly.times("vehicle"));

	SUBCASE("the same flight recorded twice gives the same file, character for character")
	{
		CHECK(flightRecordingToText(recordFlight(exampleShip(0.7), 20.0)) == flightRecordingToText(pd));
	}
}
