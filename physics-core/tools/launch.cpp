#include "launch.h"

#include "physics_core/constants.h"
#include "physics_core/flight.h"
#include "physics_core/ship_stats.h"
#include "physics_core/version.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <ostream>
#include <sstream>

using namespace physics_core;

namespace launch_tool
{
	namespace
	{
		constexpr double kPi = 3.14159265358979323846;
		constexpr double kDegrees = 180.0 / kPi;

		const char* kUsage =
			"PROJECT-i launch tool: fly a ship file through a flight plan and print what happened.\n"
			"\n"
			"Usage:\n"
			"  physics_core_launch <ship file> <plan file> [options]\n"
			"\n"
			"Options:\n"
			"  --every <seconds>   Print a table row this often (default 10)\n"
			"  --seed <number>     Random seed for sensor noise and gusts (default 0)\n"
			"  --gust              Add one random sideways gust at the nose during the flight\n"
			"  --record <file>     Save the whole flight as a recording file\n"
			"\n"
			"The ship launches from Earth's surface at the equator, straight up, then leans the way\n"
			"the plan says. There is no air in the simulation yet.\n";

		bool readFile(const std::string& path, std::string& text)
		{
			std::ifstream file(path, std::ios::binary);
			if (!file) return false;
			std::stringstream buffer;
			buffer << file.rdbuf();
			text = buffer.str();
			return true;
		}

		std::string number(double value, int decimals)
		{
			char buffer[64];
			std::snprintf(buffer, sizeof(buffer), "%.*f", decimals, value);
			return buffer;
		}

		std::string padLeft(const std::string& text, std::size_t width)
		{
			return text.size() >= width ? text : std::string(width - text.size(), ' ') + text;
		}

		std::string padRight(const std::string& text, std::size_t width)
		{
			return text.size() >= width ? text.substr(0, width) : text + std::string(width - text.size(), ' ');
		}
	}

	int run(const std::vector<std::string>& arguments, std::ostream& out, std::ostream& err)
	{
		std::vector<std::string> files;
		double every = 10.0;
		std::uint64_t seed = 0;
		bool addGust = false;
		std::string recordPath;

		for (std::size_t i = 0; i < arguments.size(); ++i)
		{
			const std::string& argument = arguments[i];
			auto value = [&](std::string& into) {
				if (i + 1 >= arguments.size())
				{
					err << "Problem: " << argument << " needs a value after it.\n";
					return false;
				}
				into = arguments[++i];
				return true;
			};
			std::string text;
			if (argument == "--help" || argument == "-h")
			{
				out << kUsage;
				return 0;
			}
			else if (argument == "--every")
			{
				if (!value(text)) return 1;
				every = std::atof(text.c_str());
				if (!(every > 0.0))
				{
					err << "Problem: --every must be a number of seconds above zero.\n";
					return 1;
				}
			}
			else if (argument == "--seed")
			{
				if (!value(text)) return 1;
				seed = std::strtoull(text.c_str(), nullptr, 10);
			}
			else if (argument == "--gust")
			{
				addGust = true;
			}
			else if (argument == "--record")
			{
				if (!value(recordPath)) return 1;
			}
			else if (argument.rfind("--", 0) == 0)
			{
				err << "Problem: unknown option " << argument << ".\n\n" << kUsage;
				return 1;
			}
			else
			{
				files.push_back(argument);
			}
		}
		if (files.size() != 2)
		{
			err << "Problem: give exactly two files: a ship file, then a plan file.\n\n" << kUsage;
			return 1;
		}

		// Load the ship and the plan.
		std::string shipText;
		if (!readFile(files[0], shipText))
		{
			err << "Problem: cannot open the ship file \"" << files[0] << "\".\n";
			return 1;
		}
		const ShipLoadResult shipResult = loadShipFromJson(shipText);
		if (!shipResult.ok)
		{
			err << "Problem: the ship file \"" << files[0] << "\" cannot be used:\n";
			for (const std::string& error : shipResult.errors) err << "  - " << error << "\n";
			return 1;
		}
		std::string planText;
		if (!readFile(files[1], planText))
		{
			err << "Problem: cannot open the plan file \"" << files[1] << "\".\n";
			return 1;
		}
		const FlightPlanLoadResult planResult = loadFlightPlanFromJson(planText);
		if (!planResult.ok)
		{
			err << "Problem: the plan file \"" << files[1] << "\" cannot be used:\n";
			for (const std::string& error : planResult.errors) err << "  - " << error << "\n";
			return 1;
		}
		const Ship& ship = shipResult.ship;
		const FlightPlan& plan = planResult.plan;

		// Design stats, before anything flies.
		const double surfaceGravity = kEarthGravitationalParameter / (kEarthEquatorialRadius * kEarthEquatorialRadius);
		const ShipStats stats = computeShipStats(ship, surfaceGravity);
		out << "PROJECT-i physics core " << version() << "\n\n";
		out << "SHIP: " << ship.name << "\n";
		out << "  Total mass      " << padLeft(number(stats.totalMass, 0), 12) << " kg\n";
		out << "  Propellant      " << padLeft(number(stats.propellantMass, 0), 12) << " kg\n";
		out << "  Dry mass        " << padLeft(number(stats.dryMass, 0), 12) << " kg  (everything except propellant)\n";
		out << "  Payload         " << padLeft(number(stats.payloadMass, 0), 12) << " kg\n";
		out << "  Balance point   " << padLeft(number(stats.loaded.centreOfMass.x, 2), 12) << " m along the ship when full, "
		    << number(stats.empty.centreOfMass.x, 2) << " m when empty\n";
		for (const StageStats& stage : stats.stages)
		{
			out << "  Stage " << stage.stage << ": thrust " << number(stage.thrust / 1000.0, 0) << " kN, thrust-to-weight "
			    << number(stage.thrustToWeight, 2) << ", burn time " << number(stage.burnTime, 1) << " s, delta-v "
			    << number(stage.deltaV, 0) << " m/s\n";
		}
		out << "  Total delta-v   " << padLeft(number(stats.totalDeltaV, 0), 12) << " m/s  (no gravity or air losses)\n\n";

		out << "PLAN: " << plan.name << "\n";
		for (std::size_t i = 0; i < plan.phases.size(); ++i)
		{
			const FlightPhase& phase = plan.phases[i];
			out << "  " << i + 1 << ". " << padRight(phase.name, 26) << padLeft(number(phase.duration, 0), 5) << " s   throttle "
			    << number(phase.throttle * 100.0, 0) << "%   lean " << number(phase.pitchStart * kDegrees, 1) << " to "
			    << number(phase.pitchEnd * kDegrees, 1) << " deg\n";
		}
		out << "\n";

		bool hasComputer = false;
		bool hasGyro = false;
		for (const Part& part : ship.parts)
		{
			hasComputer = hasComputer || part.type == PartType::FlightComputer;
			hasGyro = hasGyro || part.type == PartType::Imu;
		}
		if (!hasComputer) out << "WARNING: this ship has no flight computer, so it cannot steer.\n";
		if (hasComputer && !hasGyro) out << "WARNING: this ship has no gyro, so its flight computer is blind.\n";
		if (stats.stages.empty() || stats.thrustToWeight <= 1.0)
		{
			err << "Problem: this ship cannot lift off. Its thrust-to-weight at Earth's surface is "
			    << number(stats.thrustToWeight, 2) << "; it must be above 1.\n";
			return 1;
		}

		// Fly. Up is +X at this launch site; the ship leans towards +Y.
		RigidBodyState pad;
		pad.position = {kEarthEquatorialRadius, 0.0, 0.0};
		ShipSimulationConfig config;
		config.gravitationalParameter = kEarthGravitationalParameter;
		config.seed = seed;
		Flight flight(ship, config, pad);
		flight.startRecording();
		flight.setPlan(plan, {0.0, 1.0, 0.0});
		if (addGust)
		{
			// Made-up test gust range: 20 to 60 kN at the nose for 2 to 4 s, in the first half of the plan.
			double noseX = 0.0;
			for (const Part& part : ship.parts) noseX = std::max(noseX, part.position.x + 0.5 * part.length);
			GustRange range;
			range.earliestStart = 0.1 * totalDuration(plan);
			range.latestStart = 0.5 * totalDuration(plan);
			range.shortest = 2.0;
			range.longest = 4.0;
			range.weakest = 20000.0;
			range.strongest = 60000.0;
			range.point = {noseX, 0.0, 0.0};
			const Gust gust = makeGust(seed, range);
			flight.addGust(gust);
			out << "GUST: " << number(length(gust.peakForce) / 1000.0, 1) << " kN at the nose, starting at "
			    << number(gust.startTime, 1) << " s, lasting " << number(gust.duration, 1) << " s\n\n";
		}

		out << "FLIGHT\n";
		out << "   time  phase                      altitude     speed   lean  plan  thrust  propellant  nozzle\n";
		out << "      s                                   km       m/s    deg   deg      kN          kg     deg\n";

		const TelemetryBus& bus = flight.telemetry();
		auto altitude = [&] { return bus.latestValue(stream::kVehicle, "distance_from_centre") - kEarthEquatorialRadius; };
		// Lean of the nose from straight up at the launch site, towards downrange. The plan's lean
		// is measured the same way, so the two columns can be compared directly.
		auto lean = [&] {
			const Quat q{bus.latestValue(stream::kVehicle, "orientation_w", 1.0), bus.latestValue(stream::kVehicle, "orientation_x"),
			             bus.latestValue(stream::kVehicle, "orientation_y"), bus.latestValue(stream::kVehicle, "orientation_z")};
			const Vec3 nose = rotate(q, {1.0, 0.0, 0.0});
			return std::acos(std::clamp(nose.x, -1.0, 1.0)) * kDegrees;
		};
		auto printRow = [&] {
			const int phaseIndex = static_cast<int>(bus.latestValue(stream::kGuidance, "phase", -1.0));
			const bool onThePad = bus.latest(stream::kVehicle)->count == 0;
			const std::string phaseName = onThePad ? "On the pad"
				: phaseIndex >= 0 && static_cast<std::size_t>(phaseIndex) < plan.phases.size()
				? plan.phases[static_cast<std::size_t>(phaseIndex)].name : "(plan over)";
			const double gimbalY = bus.latestValue(stream::kEngines, "engine_1_gimbal_y");
			const double gimbalZ = bus.latestValue(stream::kEngines, "engine_1_gimbal_z");
			out << padLeft(number(bus.latest(stream::kVehicle)->time, 0), 7) << "  " << padRight(phaseName, 25)
			    << padLeft(number(altitude() / 1000.0, 1), 10)
			    << padLeft(number(bus.latestValue(stream::kVehicle, "speed"), 0), 10)
			    << padLeft(number(lean(), 1), 7)
			    << padLeft(number(bus.latestValue(stream::kGuidance, "pitch") * kDegrees, 1), 6)
			    << padLeft(number(bus.latestValue(stream::kEngines, "thrust") / 1000.0, 0), 8)
			    << padLeft(number(bus.latestValue(stream::kVehicle, "propellant"), 0), 12)
			    << padLeft(number(std::sqrt(gimbalY * gimbalY + gimbalZ * gimbalZ) * kDegrees, 2), 8) << "\n";
		};
		printRow();

		const double duration = totalDuration(plan);
		const auto totalSteps = static_cast<long long>(std::llround(duration / config.timeStep));
		const auto stepsPerRow = std::max<long long>(1, std::llround(every / config.timeStep));
		double highest = 0.0;
		double fastest = 0.0;
		double worstGap = 0.0; // degrees between the plan's lean and the ship's
		bool crashed = false;
		for (long long step = 1; step <= totalSteps; ++step)
		{
			flight.step();
			if (!bus.fresh().empty())
			{
				highest = std::max(highest, altitude());
				fastest = std::max(fastest, bus.latestValue(stream::kVehicle, "speed"));
				if (bus.latestValue(stream::kGuidance, "phase", -1.0) >= 0.0)
				{
					worstGap = std::max(worstGap, std::abs(lean() - bus.latestValue(stream::kGuidance, "pitch") * kDegrees));
				}
			}
			if (length(flight.truth().state().position) < kEarthEquatorialRadius)
			{
				crashed = true;
				out << "\nThe ship hit the ground " << number(flight.truth().time(), 1) << " s into the flight.\n";
				break;
			}
			if (step % stepsPerRow == 0 || step == totalSteps) printRow();
		}

		out << "\nRESULT\n";
		out << "  Highest altitude        " << padLeft(number(highest / 1000.0, 1), 10) << " km\n";
		out << "  Top speed               " << padLeft(number(fastest, 0), 10) << " m/s\n";
		out << "  Propellant left         " << padLeft(number(flight.truth().state().propellantMass, 0), 10) << " kg\n";
		out << "  Largest gap from plan   " << padLeft(number(worstGap, 2), 10) << " deg\n";
		if (!crashed && worstGap > 10.0)
		{
			out << "  NOTE: the ship strayed a long way from the plan. Check its flight computer gains and gyro.\n";
		}

		if (!recordPath.empty())
		{
			std::ofstream file(recordPath, std::ios::binary);
			if (!file)
			{
				err << "Problem: cannot write the recording file \"" << recordPath << "\".\n";
				return 1;
			}
			file << flightRecordingToText(flight.recording());
			out << "\nRecording saved to " << recordPath << " (" << flight.recording().packets.size() << " packets).\n";
		}
		return crashed ? 1 : 0;
	}
}
