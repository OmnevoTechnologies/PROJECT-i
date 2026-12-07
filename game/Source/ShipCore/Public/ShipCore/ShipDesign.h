#pragma once

#include "ShipCore/Catalog.h"
#include "ShipCore/EngineDesign.h"
#include "ShipCore/ShipCoreApi.h"
#include "ShipCore/Vec3.h"

#include <string>
#include <vector>

namespace shipcore
{
	// ---------------------------------------------------------------------------------------------
	// A ship is assembled piece by piece. Every part has a position in ship space (metres, +Z up the
	// ship's long axis) and a material, so mass, balance and strength fall out of the design.
	// ---------------------------------------------------------------------------------------------

	// Frames, trusses, fuselage sections and hull skins: a box of material.
	// solidFraction < 1 models trusses and thin skins (0.05 = a light truss box).
	struct StructurePart
	{
		std::string label;
		std::string materialId = "al2219";
		Vec3 position;
		Vec3 size{1.0, 1.0, 1.0}; // m
		double solidFraction = 1.0;
	};

	// Pressurised propellant tank: a cylinder along Z with hemispherical ends.
	struct TankPart
	{
		std::string label;
		std::string materialId = "al2219";
		std::string propellantId = "kerolox";
		Vec3 position;
		double radius = 1.5;          // m
		double cylinderLength = 6.0;  // m, excluding the end domes
		double wallThickness = 0.004; // m
		double pressure = 0.3e6;      // Pa, tank ullage pressure
		double fillFraction = 1.0;    // 0..1 loaded at launch
	};

	// An engine instance: refers to an entry in ShipDesign::engineDesigns.
	struct EnginePart
	{
		std::string label;
		int engineDesignIndex = 0;
		Vec3 position;
		Vec3 thrustDirection{0.0, 0.0, 1.0}; // direction the engine pushes the ship
	};

	// Crew modules, cargo, avionics: anything treated as a fixed mass.
	struct PayloadPart
	{
		std::string label;
		double mass = 0.0; // kg
		Vec3 position;
	};

	struct ShipDesign
	{
		std::string name = "Untitled ship";
		std::vector<EngineDesign> engineDesigns; // reusable engine blueprints
		std::vector<StructurePart> structures;
		std::vector<TankPart> tanks;
		std::vector<EnginePart> engines;
		std::vector<PayloadPart> payloads;
	};

	struct PropellantLoad
	{
		std::string propellantId;
		double mass = 0.0;      // kg loaded
		double capacity = 0.0;  // kg when full
	};

	// Engines that burn the same propellant, summed (all instances placed on the ship).
	struct PropellantEngineGroup
	{
		std::string propellantId;
		double thrustVacuum = 0.0; // N along the net thrust axis
		double massFlow = 0.0;     // kg/s
		double exitArea = 0.0;     // m^2
	};

	struct ShipStats
	{
		bool valid = false;
		std::vector<std::string> issues;   // the design cannot fly as built
		std::vector<std::string> warnings; // it flies, but something is wasteful or risky

		std::vector<EnginePerformance> enginePerformance; // one per engine design

		double structureMass = 0.0;
		double tankMass = 0.0;
		double engineMass = 0.0;
		double payloadMass = 0.0;
		double dryMass = 0.0;
		std::vector<PropellantLoad> propellant;
		double propellantMass = 0.0;
		double wetMass = 0.0;

		Vec3 centerOfMassWet;
		Vec3 centerOfMassDry;
		double inertiaWet[3][3] = {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}}; // kg m^2 about centerOfMassWet

		std::vector<PropellantEngineGroup> engineGroups;

		Vec3 thrustVacuum;              // net vector, N
		double totalMassFlow = 0.0;     // kg/s, all engines at full throttle
		double totalExitArea = 0.0;     // m^2
		Vec3 thrustTorqueVacuum;        // N m about the wet centre of mass; non-zero = the ship spins
		double thrustMisalignmentDeg = 0.0; // angle between net thrust and the +Z axis

		double ispVacuum = 0.0;         // s, combined
		double deltaVVacuum = 0.0;      // m/s, burning all propellant in vacuum
		double burnTime = 0.0;          // s at full throttle until the last tank is empty
		double maxRadius = 0.0;         // m, largest cross-section radius (for drag)

		// Thrust along the net direction at a given ambient pressure.
		SHIPCORE_API double thrustAt(double ambientPressure) const;
		// Liftoff thrust-to-weight ratio on a body's surface (fully fuelled).
		SHIPCORE_API double thrustToWeight(const Body& body) const;
	};

	SHIPCORE_API ShipStats evaluateShip(const ShipDesign& design);

	// A reference single-stage lander/ascent vehicle with one kerosene engine.
	// It is built to reach lunar orbit easily and fall well short of Earth orbit.
	SHIPCORE_API ShipDesign makeSampleShip();
}
