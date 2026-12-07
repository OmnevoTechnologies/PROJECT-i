#pragma once

#include "ShipCore/ShipCoreApi.h"

#include <string>
#include <vector>

namespace shipcore
{
	// ---------------------------------------------------------------------------------------------
	// An engine is not a prebuilt module: it is assembled from sub-components. Each choice changes
	// thrust, efficiency, mass and which propellant the engine can burn.
	// ---------------------------------------------------------------------------------------------

	// Mixes propellant and sets combustion quality. Decides which propellant the engine burns.
	struct Injector
	{
		std::string propellantId = "kerolox";
		std::string materialId = "inconel718";
		double cstarEfficiency = 0.97; // fraction of ideal c* actually achieved (0.90 - 0.99)
	};

	// Where combustion happens. Throat size and pressure set mass flow, and therefore thrust.
	struct CombustionChamber
	{
		std::string materialId = "grcop42";
		double throatRadius = 0.13;      // m
		double chamberPressure = 9.7e6;  // Pa
		double wallThickness = 0.02;     // m
		double contractionRatio = 3.0;   // chamber area / throat area
		double characteristicLength = 1.0; // L* (m): chamber volume / throat area
	};

	// Expands exhaust. Larger expansion ratio = better in vacuum, worse (or unusable) in thick air.
	struct Nozzle
	{
		std::string materialId = "inconel718";
		double expansionRatio = 16.0;  // exit area / throat area
		double halfAngleDeg = 15.0;    // cone half-angle; sets divergence loss and length
		double wallThickness = 0.004;  // m
	};

	// Feeds propellant at pressure. Must be sized for the engine's flow and chamber pressure.
	struct Turbopump
	{
		double ratedMassFlow = 330.0;          // kg/s it can deliver
		double ratedDischargePressure = 14e6;  // Pa it can deliver
		double efficiency = 0.65;
		double specificPower = 50e3;           // W per kg of pump hardware
	};

	struct EngineDesign
	{
		std::string name = "Engine";
		Injector injector;
		CombustionChamber chamber;
		Nozzle nozzle;
		Turbopump pump;
	};

	struct EngineMassBreakdown
	{
		double injector = 0.0;
		double chamber = 0.0;
		double nozzle = 0.0;
		double pump = 0.0;
		double plumbing = 0.0;
		double total = 0.0;
	};

	struct EnginePerformance
	{
		bool valid = false;
		std::vector<std::string> issues; // human-readable reasons the design fails or is risky

		std::string propellantId;
		double massFlow = 0.0;         // kg/s at full throttle
		double throatArea = 0.0;       // m^2
		double exitArea = 0.0;         // m^2
		double exitPressure = 0.0;     // Pa
		double thrustVacuum = 0.0;     // N
		double ispVacuum = 0.0;        // s
		double thrustCoefficientVacuum = 0.0;
		EngineMassBreakdown mass;

		// Thrust and Isp at a given ambient pressure: F(pa) = F_vac - pa * A_exit.
		SHIPCORE_API double thrustAt(double ambientPressure) const;
		SHIPCORE_API double ispAt(double ambientPressure) const;
		// Summerfield criterion: flow separates when exit pressure < ~0.4 x ambient.
		SHIPCORE_API bool flowSeparatesAt(double ambientPressure) const;
	};

	// Ideal isentropic nozzle relations.
	// Exit-to-chamber pressure ratio for a supersonic nozzle of the given expansion ratio.
	SHIPCORE_API double exitPressureRatio(double expansionRatio, double gamma);
	// Vacuum thrust coefficient, with a divergence-loss factor applied to the momentum term.
	SHIPCORE_API double vacuumThrustCoefficient(double expansionRatio, double gamma, double divergenceFactor);

	SHIPCORE_API EnginePerformance evaluateEngine(const EngineDesign& design);
}
