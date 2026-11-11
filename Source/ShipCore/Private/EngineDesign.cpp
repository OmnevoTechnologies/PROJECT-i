#include "ShipCore/EngineDesign.h"

#include "ShipCore/Catalog.h"

#include <cmath>
#include <sstream>

namespace shipcore
{
	namespace engine_detail
	{
		constexpr double kPi = 3.14159265358979323846;
		constexpr double kStructuralSafetyFactor = 1.4;
		constexpr double kPumpPressureMargin = 1.3; // pump must exceed chamber pressure (injector drop, cooling)
		constexpr double kPlumbingFraction = 0.10;

		// Area ratio A/A* produced by a given pressure ratio p/pc (isentropic, supersonic branch).
		double areaRatioFromPressureRatio(double pr, double gamma)
		{
			const double g = gamma;
			const double term = 1.0 - std::pow(pr, (g - 1.0) / g);
			if (term <= 0.0) return 1.0;
			const double numerator = std::pow(2.0 / (g + 1.0), 1.0 / (g - 1.0)) * std::pow(1.0 / pr, 1.0 / g);
			const double denominator = std::sqrt((g + 1.0) / (g - 1.0) * term);
			return numerator / denominator;
		}

		std::string formatNumber(double value, int precision = 3)
		{
			std::ostringstream out;
			out.precision(precision);
			out << value;
			return out.str();
		}
	}

	double exitPressureRatio(double expansionRatio, double gamma)
	{
		using namespace engine_detail;
		const double critical = std::pow(2.0 / (gamma + 1.0), gamma / (gamma - 1.0));
		if (expansionRatio <= 1.0) return critical;

		// Area ratio falls monotonically as the pressure ratio rises toward the critical value.
		// Bisect in log space between a tiny ratio and the critical (sonic) ratio.
		double lo = std::log(1e-12);
		double hi = std::log(critical);
		for (int i = 0; i < 200; ++i)
		{
			const double mid = 0.5 * (lo + hi);
			if (areaRatioFromPressureRatio(std::exp(mid), gamma) > expansionRatio)
			{
				lo = mid; // too much expansion: pressure ratio must be higher
			}
			else
			{
				hi = mid;
			}
		}
		return std::exp(0.5 * (lo + hi));
	}

	double vacuumThrustCoefficient(double expansionRatio, double gamma, double divergenceFactor)
	{
		const double g = gamma;
		const double pr = exitPressureRatio(expansionRatio, g);
		const double momentum = std::sqrt(
			(2.0 * g * g / (g - 1.0)) *
			std::pow(2.0 / (g + 1.0), (g + 1.0) / (g - 1.0)) *
			(1.0 - std::pow(pr, (g - 1.0) / g)));
		return momentum * divergenceFactor + pr * expansionRatio;
	}

	double EnginePerformance::thrustAt(double ambientPressure) const
	{
		const double thrust = thrustVacuum - ambientPressure * exitArea;
		return thrust > 0.0 ? thrust : 0.0;
	}

	double EnginePerformance::ispAt(double ambientPressure) const
	{
		return massFlow > 0.0 ? thrustAt(ambientPressure) / (massFlow * kStandardGravity) : 0.0;
	}

	bool EnginePerformance::flowSeparatesAt(double ambientPressure) const
	{
		return exitPressure < 0.4 * ambientPressure;
	}

	EnginePerformance evaluateEngine(const EngineDesign& design)
	{
		using namespace engine_detail;
		EnginePerformance perf;

		const Propellant* prop = findPropellant(design.injector.propellantId);
		const Material* injectorMat = findMaterial(design.injector.materialId);
		const Material* chamberMat = findMaterial(design.chamber.materialId);
		const Material* nozzleMat = findMaterial(design.nozzle.materialId);

		if (!prop) perf.issues.push_back("Unknown propellant '" + design.injector.propellantId + "'.");
		if (!injectorMat) perf.issues.push_back("Unknown injector material '" + design.injector.materialId + "'.");
		if (!chamberMat) perf.issues.push_back("Unknown chamber material '" + design.chamber.materialId + "'.");
		if (!nozzleMat) perf.issues.push_back("Unknown nozzle material '" + design.nozzle.materialId + "'.");
		if (design.chamber.throatRadius <= 0.0) perf.issues.push_back("Throat radius must be positive.");
		if (design.chamber.chamberPressure <= 0.0) perf.issues.push_back("Chamber pressure must be positive.");
		if (design.chamber.wallThickness <= 0.0 || design.nozzle.wallThickness <= 0.0)
			perf.issues.push_back("Wall thicknesses must be positive.");
		if (design.chamber.contractionRatio < 1.0 || design.chamber.characteristicLength <= 0.0)
			perf.issues.push_back("Contraction ratio must be at least 1 and L* positive.");
		if (design.pump.efficiency <= 0.0 || design.pump.specificPower <= 0.0)
			perf.issues.push_back("Turbopump efficiency and specific power must be positive.");
		if (design.nozzle.expansionRatio < 1.0) perf.issues.push_back("Expansion ratio must be at least 1.");
		if (design.nozzle.halfAngleDeg <= 0.0 || design.nozzle.halfAngleDeg >= 45.0)
			perf.issues.push_back("Nozzle half-angle must be between 0 and 45 degrees.");
		if (!perf.issues.empty()) return perf;

		const CombustionChamber& ch = design.chamber;
		const Nozzle& nz = design.nozzle;
		perf.propellantId = prop->id;

		// --- Gas dynamics ---
		const double throatArea = kPi * ch.throatRadius * ch.throatRadius;
		const double cstar = prop->characteristicVelocity * design.injector.cstarEfficiency;
		const double divergence = (1.0 + std::cos(nz.halfAngleDeg * kPi / 180.0)) / 2.0;
		const double cfVac = vacuumThrustCoefficient(nz.expansionRatio, prop->gamma, divergence);

		perf.throatArea = throatArea;
		perf.exitArea = throatArea * nz.expansionRatio;
		perf.exitPressure = exitPressureRatio(nz.expansionRatio, prop->gamma) * ch.chamberPressure;
		perf.massFlow = ch.chamberPressure * throatArea / cstar;
		perf.thrustCoefficientVacuum = cfVac;
		perf.thrustVacuum = cfVac * ch.chamberPressure * throatArea;
		perf.ispVacuum = perf.thrustVacuum / (perf.massFlow * kStandardGravity);

		// --- Chamber: cylindrical shell sized by contraction ratio and L* ---
		const double chamberRadius = ch.throatRadius * std::sqrt(ch.contractionRatio);
		const double chamberArea = kPi * chamberRadius * chamberRadius;
		const double chamberLength = ch.characteristicLength * throatArea / chamberArea;
		const double chamberShellArea = 2.0 * kPi * chamberRadius * chamberLength + chamberArea; // wall + converging end
		perf.mass.chamber = chamberShellArea * ch.wallThickness * chamberMat->density;

		const double hoopStress = ch.chamberPressure * chamberRadius / ch.wallThickness;
		if (hoopStress * kStructuralSafetyFactor > chamberMat->yieldStrength)
		{
			perf.issues.push_back("Chamber wall too thin for its pressure: hoop stress " +
				formatNumber(hoopStress / 1e6) + " MPa x1.4 safety exceeds " + chamberMat->name + " yield " +
				formatNumber(chamberMat->yieldStrength / 1e6) + " MPa.");
		}
		// Simplified thermal rule: the hot chamber needs a regeneratively-cooled, high-temperature material.
		if (chamberMat->maxServiceTempK < 900.0)
		{
			perf.issues.push_back(chamberMat->name + " cannot survive combustion temperatures as a chamber wall.");
		}

		// --- Nozzle: conical frustum from throat to exit ---
		const double exitRadius = ch.throatRadius * std::sqrt(nz.expansionRatio);
		const double halfAngle = nz.halfAngleDeg * kPi / 180.0;
		const double nozzleLength = (exitRadius - ch.throatRadius) / std::tan(halfAngle);
		const double slant = std::sqrt(nozzleLength * nozzleLength + (exitRadius - ch.throatRadius) * (exitRadius - ch.throatRadius));
		const double nozzleShellArea = kPi * (exitRadius + ch.throatRadius) * slant;
		perf.mass.nozzle = nozzleShellArea * nz.wallThickness * nozzleMat->density;
		if (nozzleMat->maxServiceTempK < 900.0)
		{
			perf.issues.push_back(nozzleMat->name + " cannot survive exhaust temperatures as a nozzle.");
		}

		// --- Injector: perforated plate across the chamber ---
		perf.mass.injector = chamberArea * 0.03 * injectorMat->density * 0.5;

		// --- Turbopump ---
		const Turbopump& pump = design.pump;
		const double ratedPower = pump.ratedMassFlow * pump.ratedDischargePressure / (prop->bulkDensity * pump.efficiency);
		perf.mass.pump = ratedPower / pump.specificPower;
		if (pump.ratedMassFlow < perf.massFlow)
		{
			perf.issues.push_back("Turbopump flow " + formatNumber(pump.ratedMassFlow) + " kg/s is below the engine's " +
				formatNumber(perf.massFlow) + " kg/s.");
		}
		if (pump.ratedDischargePressure < ch.chamberPressure * kPumpPressureMargin)
		{
			perf.issues.push_back("Turbopump pressure " + formatNumber(pump.ratedDischargePressure / 1e6) +
				" MPa is below the " + formatNumber(ch.chamberPressure * kPumpPressureMargin / 1e6) + " MPa this chamber needs.");
		}

		const double hardware = perf.mass.injector + perf.mass.chamber + perf.mass.nozzle + perf.mass.pump;
		perf.mass.plumbing = hardware * kPlumbingFraction;
		perf.mass.total = hardware + perf.mass.plumbing;

		perf.valid = perf.issues.empty();
		return perf;
	}
}
