// Step 11 tests: the command-line launch tool.
#include "doctest.h"

#include "../tools/launch.h"

#include "physics_core/flight_recorder.h"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace
{
	const std::string kShip = std::string(PHYSICS_CORE_EXAMPLES_DIR) + "/two-stage-test-ship.json";
	const std::string kPlan = std::string(PHYSICS_CORE_EXAMPLES_DIR) + "/rise-pitch-cutoff.plan.json";

	struct ToolRun
	{
		int exitCode = 0;
		std::string out;
		std::string err;
	};

	ToolRun runTool(const std::vector<std::string>& arguments)
	{
		std::ostringstream out;
		std::ostringstream err;
		ToolRun result;
		result.exitCode = launch_tool::run(arguments, out, err);
		result.out = out.str();
		result.err = err.str();
		return result;
	}

	bool contains(const std::string& text, const char* words) { return text.find(words) != std::string::npos; }
}

TEST_CASE("launch tool: flies the example ship through the example plan and prints a table")
{
	const ToolRun result = runTool({kShip, kPlan, "--every", "20"});
	MESSAGE("\n" << result.out);
	CHECK(result.exitCode == 0);
	CHECK(result.err.empty());
	// Design stats first...
	CHECK(contains(result.out, "Total mass"));
	CHECK(contains(result.out, "100000 kg"));
	CHECK(contains(result.out, "Stage 1"));
	// ...then the plan, the flight table and the result.
	CHECK(contains(result.out, "1. Vertical rise"));
	CHECK(contains(result.out, "Pitch-over"));
	CHECK(contains(result.out, "Engine cutoff and coast"));
	CHECK(contains(result.out, "Highest altitude"));
	CHECK(contains(result.out, "Largest gap from plan"));

	SUBCASE("the same command prints exactly the same thing every time")
	{
		CHECK(runTool({kShip, kPlan, "--every", "20"}).out == result.out);
	}
}

TEST_CASE("launch tool: --record saves a recording that loads back")
{
	const std::string path = std::string(PHYSICS_CORE_TEST_OUTPUT_DIR) + "/launch-tool-test-recording.jsonl";
	const ToolRun result = runTool({kShip, kPlan, "--record", path, "--gust", "--seed", "7"});
	CHECK(result.exitCode == 0);
	CHECK(contains(result.out, "GUST:"));
	CHECK(contains(result.out, "Recording saved"));

	std::ifstream file(path, std::ios::binary);
	REQUIRE(file.good());
	std::stringstream text;
	text << file.rdbuf();
	const physics_core::FlightRecordingLoadResult loaded = physics_core::loadFlightRecordingFromText(text.str());
	REQUIRE(loaded.ok);
	CHECK(loaded.recording.seed == 7);
	CHECK(loaded.recording.hasPlan);
	CHECK(loaded.recording.packets.size() == 6 * (1 + 50 * 160));
	file.close();
	std::remove(path.c_str());
}

TEST_CASE("launch tool: problems are explained in plain language")
{
	SUBCASE("no arguments")
	{
		const ToolRun r = runTool({});
		CHECK(r.exitCode == 1);
		CHECK(contains(r.err, "give exactly two files"));
		CHECK(contains(r.err, "Usage:"));
	}
	SUBCASE("--help")
	{
		const ToolRun r = runTool({"--help"});
		CHECK(r.exitCode == 0);
		CHECK(contains(r.out, "Usage:"));
	}
	SUBCASE("a file that does not exist")
	{
		const ToolRun r = runTool({"no-such-ship.json", kPlan});
		CHECK(r.exitCode == 1);
		CHECK(contains(r.err, "cannot open the ship file"));
	}
	SUBCASE("the files the wrong way round")
	{
		const ToolRun r = runTool({kPlan, kShip});
		CHECK(r.exitCode == 1);
		CHECK(contains(r.err, "cannot be used"));
	}
	SUBCASE("an unknown option")
	{
		const ToolRun r = runTool({kShip, kPlan, "--warp"});
		CHECK(r.exitCode == 1);
		CHECK(contains(r.err, "unknown option --warp"));
	}
}

TEST_CASE("launch tool: a ship too heavy for its engine is refused before it flies")
{
	// The example ship with its first-stage engine cut to a third of the thrust.
	std::ifstream in(kShip, std::ios::binary);
	std::stringstream text;
	text << in.rdbuf();
	std::string ship = text.str();
	const std::string from = "\"thrust_n\": 1500000.0";
	REQUIRE(ship.find(from) != std::string::npos);
	ship.replace(ship.find(from), from.size(), "\"thrust_n\": 500000.0");
	const std::string path = std::string(PHYSICS_CORE_TEST_OUTPUT_DIR) + "/launch-tool-heavy-ship.json";
	std::ofstream(path, std::ios::binary) << ship;

	const ToolRun r = runTool({path, kPlan});
	CHECK(r.exitCode == 1);
	CHECK(contains(r.err, "cannot lift off"));
	std::remove(path.c_str());
}
