#pragma once

#include "ShipCore/ShipCoreApi.h"

#include <string>
#include <vector>

namespace shipcore
{
	// Standard gravity, used to convert exhaust velocity to specific impulse (s).
	inline constexpr double kStandardGravity = 9.80665;

	// A structural or engine material. Values are approximate, room-temperature figures
	// for real alloys and composites; good enough for game-scale engineering tradeoffs.
	struct Material
	{
		std::string id;
		std::string name;
		double density = 0.0;          // kg/m^3
		double yieldStrength = 0.0;    // Pa
		double maxServiceTempK = 0.0;  // K, rough upper limit for structural use
		double costPerKg = 0.0;        // in-game credits per kg (placeholder economy)
	};

	// A bipropellant combination burned at a fixed mixture ratio.
	struct Propellant
	{
		std::string id;
		std::string name;
		double characteristicVelocity = 0.0; // c*, m/s (ideal, at the listed mixture ratio)
		double gamma = 1.2;                  // effective ratio of specific heats of the exhaust
		double mixtureRatio = 0.0;           // oxidizer mass / fuel mass
		double bulkDensity = 0.0;            // kg/m^3 of the mixed load at that ratio
	};

	// A celestial body the ship can launch from.
	struct Body
	{
		std::string id;
		std::string name;
		double gravParameter = 0.0;        // mu = G*M, m^3/s^2
		double radius = 0.0;               // m
		double surfacePressure = 0.0;      // Pa
		double surfaceAirDensity = 0.0;    // kg/m^3
		double scaleHeight = 1.0;          // m, exponential atmosphere model
		double minStableOrbitAlt = 0.0;    // m, lowest periapsis that counts as "in orbit"

		double surfaceGravity() const { return gravParameter / (radius * radius); }
		SHIPCORE_API double pressureAt(double altitude) const;
		SHIPCORE_API double airDensityAt(double altitude) const;
	};

	SHIPCORE_API const std::vector<Material>& materialCatalog();
	SHIPCORE_API const std::vector<Propellant>& propellantCatalog();
	SHIPCORE_API const std::vector<Body>& bodyCatalog();

	// Lookups return nullptr when the id is unknown.
	SHIPCORE_API const Material* findMaterial(const std::string& id);
	SHIPCORE_API const Propellant* findPropellant(const std::string& id);
	SHIPCORE_API const Body* findBody(const std::string& id);
}
