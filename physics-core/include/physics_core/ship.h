#pragma once

// The ship description: a list of parts. This is the in-memory form of the ship file format
// documented in docs/ship-format.md. Change that page and kShipFormatVersion together.
//
// Ship frame: +X points out of the nose. The origin is wherever the designer puts it (the base of
// the rocket is the usual choice). Units: metres, kilograms, seconds, newtons, radians.
#include "physics_core/math.h"

#include <string>
#include <string_view>
#include <vector>

namespace physics_core
{
	inline constexpr int kShipFormatVersion = 3;          // written by shipToJson
	inline constexpr int kOldestReadableShipFormatVersion = 1; // still accepted by loadShipFromJson
	inline constexpr const char* kShipFormatName = "projecti-ship";

	enum class PartType
	{
		Structure,      // nose cones, interstages, anything that is only mass
		Tank,
		Engine,
		PayloadBay,
		FlightComputer,
		Imu,
	};

	struct Part
	{
		std::string id;                 // unique within the ship
		PartType type = PartType::Structure;
		int stage = 1;                  // 1 fires first and is dropped first
		Vec3 position;                  // m, centre of the part, ship frame
		Quat orientation;               // part frame -> ship frame
		double dryMass = 0.0;           // kg, the part itself with nothing in it
		// Size, for working out how hard the ship is to turn. Every part is treated as a cylinder
		// lying along its own +X axis. Zero length and radius means "a point".
		double length = 0.0;            // m
		double radius = 0.0;            // m

		double propellantMass = 0.0;    // Tank: kg when full

		double thrust = 0.0;            // Engine: N at full throttle, along the part's +X
		double specificImpulse = 0.0;   // Engine: s
		double gimbalRange = 0.0;       // Engine: rad either side of centre (0 = fixed engine)
		double gimbalRate = 0.0;        // Engine: rad/s, fastest the nozzle can swivel
		double gimbalDelay = 0.0;       // Engine: s between a command and the nozzle starting to move

		double payloadMass = 0.0;       // PayloadBay: kg of cargo carried

		int loopRateHz = 100;           // FlightComputer: control loop runs this many times a second
		double gainP = 0.0;             // FlightComputer: rad of swivel per rad of pointing error
		double gainD = 0.0;             // FlightComputer: rad of swivel per rad/s of turning (seconds)

		// Imu (gyro): see sensors.h. All zero means a perfect sensor.
		double sampleRateHz = 0.0;      // readings per second (0 = every physics step)
		double noiseDensity = 0.0;      // rad/s per square-root-hertz
		double biasSigma = 0.0;         // rad/s, constant error drawn once per flight
		double biasWalk = 0.0;          // rad/s per square-root-second
		double resolution = 0.0;        // rad/s per step of the reading
		double range = 0.0;             // rad/s, largest rate it can report (0 = no limit)
	};

	struct Ship
	{
		std::string name;
		std::vector<Part> parts;
	};

	// Problems found in a ship, in plain language. Empty means the ship is valid.
	std::vector<std::string> validateShip(const Ship& ship);

	struct ShipLoadResult
	{
		bool ok = false;
		Ship ship;
		std::vector<std::string> errors; // why loading failed, in plain language
	};

	// Read a ship from the text of a ship file. Never throws.
	ShipLoadResult loadShipFromJson(std::string_view jsonText);

	// Write a ship as ship-file text (format version kShipFormatVersion).
	std::string shipToJson(const Ship& ship);

	const char* partTypeName(PartType type);
}
