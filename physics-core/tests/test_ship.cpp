// Step 3 tests: reading and writing the ship file format (docs/ship-format.md).
#include "doctest.h"

#include "physics_core/ship.h"

#include <fstream>
#include <sstream>
#include <string>

using namespace physics_core;

namespace
{
	std::string readExample(const char* fileName)
	{
		std::ifstream file(std::string(PHYSICS_CORE_EXAMPLES_DIR) + "/" + fileName);
		std::stringstream text;
		text << file.rdbuf();
		return text.str();
	}

	const char* kMinimalShip = R"({
		"format": "projecti-ship", "version": 1, "name": "Minimal",
		"parts": [
			{ "id": "tank", "type": "tank", "stage": 1, "position_m": [0, 0, 0],
			  "dry_mass_kg": 10, "length_m": 1, "radius_m": 0.5, "propellant_mass_kg": 90 }
		]
	})";

	bool anyErrorMentions(const ShipLoadResult& result, const char* words)
	{
		for (const std::string& error : result.errors)
		{
			if (error.find(words) != std::string::npos) return true;
		}
		return false;
	}
}

TEST_CASE("the example ship file loads")
{
	const ShipLoadResult result = loadShipFromJson(readExample("two-stage-test-ship.json"));
	for (const std::string& error : result.errors) MESSAGE(error);
	REQUIRE(result.ok);
	CHECK(result.ship.parts.size() == 8);

	const Part& engine = result.ship.parts[0];
	CHECK(engine.id == "s1-engine");
	CHECK(engine.type == PartType::Engine);
	CHECK(engine.stage == 1);
	CHECK(engine.thrust == 1500000.0);
	CHECK(engine.specificImpulse == 300.0);
	CHECK(engine.gimbalRange == 0.1);
	CHECK(engine.gimbalRate == 0.2);
	CHECK(engine.gimbalDelay == 0.02);
	CHECK(engine.orientation.w == 1.0); // orientation left out of the file means "not rotated"

	CHECK(result.ship.parts[2].gimbalRange == 0.0); // gimbal left out means a fixed engine
	CHECK(result.ship.parts[4].type == PartType::FlightComputer);
	CHECK(result.ship.parts[4].loopRateHz == 100);
	CHECK(result.ship.parts[4].gainP == 1.0);
	CHECK(result.ship.parts[4].gainD == 0.7);
	CHECK(result.ship.parts[5].type == PartType::Imu);
	CHECK(result.ship.parts[6].payloadMass == 1500.0);
}

TEST_CASE("saving a ship and loading it again gives back exactly the same ship")
{
	const ShipLoadResult first = loadShipFromJson(readExample("two-stage-test-ship.json"));
	REQUIRE(first.ok);
	const std::string saved = shipToJson(first.ship);
	const ShipLoadResult second = loadShipFromJson(saved);
	REQUIRE(second.ok);
	CHECK(shipToJson(second.ship) == saved);
	REQUIRE(second.ship.parts.size() == first.ship.parts.size());
	for (std::size_t i = 0; i < first.ship.parts.size(); ++i)
	{
		CHECK(second.ship.parts[i].id == first.ship.parts[i].id);
		CHECK(second.ship.parts[i].dryMass == first.ship.parts[i].dryMass);
		CHECK(second.ship.parts[i].position.x == first.ship.parts[i].position.x);
	}

	SUBCASE("awkward decimals survive the round trip unchanged")
	{
		Ship ship = first.ship;
		ship.parts[1].propellantMass = 80000.123456789012;
		ship.parts[0].gimbalRange = 0.1 + 0.2; // 0.30000000000000004
		const ShipLoadResult again = loadShipFromJson(shipToJson(ship));
		REQUIRE(again.ok);
		CHECK(again.ship.parts[1].propellantMass == ship.parts[1].propellantMass);
		CHECK(again.ship.parts[0].gimbalRange == ship.parts[0].gimbalRange);
	}
}

TEST_CASE("broken ship files are refused with a plain explanation")
{
	CHECK(loadShipFromJson(kMinimalShip).ok);

	auto withChange = [](const std::string& from, const std::string& to) {
		std::string text = kMinimalShip;
		const auto at = text.find(from);
		REQUIRE(at != std::string::npos);
		text.replace(at, from.size(), to);
		return loadShipFromJson(text);
	};

	SUBCASE("not JSON at all")
	{
		const ShipLoadResult r = loadShipFromJson("this is not a ship");
		CHECK_FALSE(r.ok);
		CHECK(anyErrorMentions(r, "not a readable JSON"));
	}
	SUBCASE("a newer format version")
	{
		const ShipLoadResult r = withChange("\"version\": 1", "\"version\": 99");
		CHECK_FALSE(r.ok);
		CHECK(anyErrorMentions(r, "version 99"));
	}
	SUBCASE("some other kind of file")
	{
		CHECK_FALSE(withChange("projecti-ship", "something-else").ok);
	}
	SUBCASE("negative mass")
	{
		const ShipLoadResult r = withChange("\"dry_mass_kg\": 10", "\"dry_mass_kg\": -10");
		CHECK_FALSE(r.ok);
		CHECK(anyErrorMentions(r, "dry mass"));
	}
	SUBCASE("a missing field")
	{
		const ShipLoadResult r = withChange("\"propellant_mass_kg\": 90", "\"colour\": 3");
		CHECK_FALSE(r.ok);
		CHECK(anyErrorMentions(r, "propellant_mass_kg"));
	}
	SUBCASE("an unknown part type")
	{
		const ShipLoadResult r = withChange("\"type\": \"tank\"", "\"type\": \"warp_drive\"");
		CHECK_FALSE(r.ok);
		CHECK(anyErrorMentions(r, "warp_drive"));
	}
	SUBCASE("text where a number belongs")
	{
		CHECK_FALSE(withChange("\"radius_m\": 0.5", "\"radius_m\": \"wide\"").ok);
	}
	SUBCASE("stage zero")
	{
		CHECK_FALSE(withChange("\"stage\": 1", "\"stage\": 0").ok);
	}
}

TEST_CASE("older ship files still load: version 1 had no controller gains")
{
	const ShipLoadResult r = loadShipFromJson(R"({
		"format": "projecti-ship", "version": 1, "name": "Old file",
		"parts": [
			{ "id": "computer", "type": "flight_computer", "stage": 1, "position_m": [0, 0, 0],
			  "dry_mass_kg": 10, "length_m": 0, "radius_m": 0, "loop_rate_hz": 20 }
		]
	})");
	REQUIRE(r.ok);
	CHECK(r.ship.parts[0].loopRateHz == 20);
	CHECK(r.ship.parts[0].gainP == 0.0); // no gains: this computer will not steer until it is tuned
	// Saved again, it is written in the current version.
	CHECK(shipToJson(r.ship).find("\"version\": 2") != std::string::npos);
}

TEST_CASE("ship rules: ids, actuator limits and flight computer rates")
{
	Ship ship;
	ship.name = "Rules";
	Part engine;
	engine.id = "engine";
	engine.type = PartType::Engine;
	engine.thrust = 1000.0;
	engine.specificImpulse = 300.0;
	ship.parts.push_back(engine);
	CHECK(validateShip(ship).empty());

	SUBCASE("two parts cannot share an id")
	{
		ship.parts.push_back(engine);
		CHECK_FALSE(validateShip(ship).empty());
	}
	SUBCASE("an engine that can swivel must have a top swivel speed")
	{
		ship.parts[0].gimbalRange = 0.1;
		CHECK_FALSE(validateShip(ship).empty());
		ship.parts[0].gimbalRate = 0.2;
		CHECK(validateShip(ship).empty());
	}
	SUBCASE("a flight computer must tick on a whole number of physics steps")
	{
		Part computer;
		computer.id = "computer";
		computer.type = PartType::FlightComputer;
		for (int rate : {20, 100, 400})
		{
			computer.loopRateHz = rate;
			ship.parts.resize(1);
			ship.parts.push_back(computer);
			CHECK(validateShip(ship).empty());
		}
		ship.parts[1].loopRateHz = 120; // 400 / 120 is not a whole number
		CHECK_FALSE(validateShip(ship).empty());
	}
	SUBCASE("an empty ship is not a ship")
	{
		ship.parts.clear();
		CHECK_FALSE(validateShip(ship).empty());
	}
}
