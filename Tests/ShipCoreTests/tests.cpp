// Minimal self-contained test runner for ShipCore (no external test framework needed).
#include "ShipCore/Catalog.h"
#include "ShipCore/EngineDesign.h"
#include "ShipCore/FlightSim.h"
#include "ShipCore/ShipDesign.h"

#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

using namespace shipcore;

namespace
{
	int g_failures = 0;
	std::string g_current;

	void expect(bool condition, const std::string& what)
	{
		if (!condition)
		{
			++g_failures;
			std::printf("  FAIL [%s] %s\n", g_current.c_str(), what.c_str());
		}
	}

	void expectNear(double actual, double expected, double tolerance, const std::string& what)
	{
		const bool ok = std::fabs(actual - expected) <= tolerance;
		if (!ok)
		{
			++g_failures;
			std::printf("  FAIL [%s] %s: got %.6g, expected %.6g +/- %.3g\n", g_current.c_str(), what.c_str(), actual, expected, tolerance);
		}
	}

	struct TestCase
	{
		const char* name;
		std::function<void()> body;
	};
}

int main()
{
	const std::vector<TestCase> tests = {
		{"catalog lookups", [] {
			expect(findMaterial("al2219") != nullptr, "aluminium exists");
			expect(findPropellant("methalox") != nullptr, "methalox exists");
			expect(findBody("moon") != nullptr, "moon exists");
			expect(findMaterial("unobtainium") == nullptr, "unknown material is null");
			expectNear(findBody("earth")->surfaceGravity(), 9.82, 0.02, "Earth surface gravity");
			expectNear(findBody("moon")->surfaceGravity(), 1.62, 0.01, "Moon surface gravity");
		}},

		{"nozzle: sonic throat", [] {
			// An expansion ratio of 1 is a bare throat: exit pressure is the critical ratio.
			const double g = 1.2;
			const double critical = std::pow(2.0 / (g + 1.0), g / (g - 1.0));
			expectNear(exitPressureRatio(1.0, g), critical, 1e-9, "critical pressure ratio");
		}},

		{"nozzle: textbook thrust coefficient", [] {
			// Ideal vacuum Cf for gamma 1.2, expansion ratio 10 is about 1.75 (standard nozzle tables).
			expectNear(vacuumThrustCoefficient(10.0, 1.2, 1.0), 1.75, 0.03, "Cf(gamma 1.2, eps 10)");
			// More expansion always helps in vacuum.
			expect(vacuumThrustCoefficient(40.0, 1.2, 1.0) > vacuumThrustCoefficient(10.0, 1.2, 1.0), "Cf grows with expansion");
		}},

		{"engine: kerolox gas-generator class", [] {
			EngineDesign design = makeSampleShip().engineDesigns.front();
			const EnginePerformance perf = evaluateEngine(design);
			expect(perf.valid, "sample engine is valid");
			// Real engines of this class: about 280 s at sea level, about 310-330 s in vacuum.
			expectNear(perf.ispAt(101325.0), 285.0, 20.0, "sea-level Isp");
			expectNear(perf.ispVacuum, 320.0, 20.0, "vacuum Isp");
			expect(perf.thrustAt(101325.0) > 700e3 && perf.thrustAt(101325.0) < 1000e3, "sea-level thrust 700-1000 kN");
			expect(perf.mass.total > 200.0 && perf.mass.total < 2000.0, "engine mass is plausible");
		}},

		{"engine: sub-components change behaviour", [] {
			EngineDesign base = makeSampleShip().engineDesigns.front();
			const EnginePerformance basePerf = evaluateEngine(base);

			EngineDesign vac = base;
			vac.nozzle.expansionRatio = 80.0;
			const EnginePerformance vacPerf = evaluateEngine(vac);
			expect(vacPerf.ispVacuum > basePerf.ispVacuum, "bigger nozzle: better vacuum Isp");
			expect(vacPerf.flowSeparatesAt(101325.0), "bigger nozzle: flow separates at sea level");
			expect(vacPerf.mass.nozzle > basePerf.mass.nozzle, "bigger nozzle: heavier");

			EngineDesign hydro = base;
			hydro.injector.propellantId = "hydrolox";
			expect(evaluateEngine(hydro).ispVacuum > basePerf.ispVacuum + 60.0, "hydrogen: much higher Isp");

			EngineDesign thin = base;
			thin.chamber.wallThickness = 0.002;
			expect(!evaluateEngine(thin).valid, "thin chamber wall fails the stress check");

			EngineDesign aluminiumChamber = base;
			aluminiumChamber.chamber.materialId = "al2219";
			aluminiumChamber.chamber.wallThickness = 0.05;
			expect(!evaluateEngine(aluminiumChamber).valid, "aluminium chamber fails the heat check");

			EngineDesign weakPump = base;
			weakPump.pump.ratedMassFlow = 100.0;
			expect(!evaluateEngine(weakPump).valid, "undersized turbopump fails");
		}},

		{"ship: mass, balance and delta-v", [] {
			const ShipStats stats = evaluateShip(makeSampleShip());
			expect(stats.valid, "sample ship is valid");
			for (const std::string& issue : stats.issues) std::printf("    issue: %s\n", issue.c_str());
			expectNear(stats.wetMass, stats.dryMass + stats.propellantMass, 1e-6, "wet = dry + propellant");
			expectNear(stats.thrustTorqueVacuum.length(), 0.0, 1e-6, "centred engine makes no torque");
			expectNear(stats.thrustMisalignmentDeg, 0.0, 1e-9, "thrust along +Z");

			// Single propellant: delta-v must equal the rocket equation exactly.
			const double expected = stats.ispVacuum * kStandardGravity * std::log(stats.wetMass / stats.dryMass);
			expectNear(stats.deltaVVacuum, expected, 1e-6, "rocket equation");
			expect(stats.thrustToWeight(*findBody("earth")) > 1.0, "lifts off Earth");
			expect(stats.thrustToWeight(*findBody("moon")) > stats.thrustToWeight(*findBody("earth")), "Moon TWR higher");
		}},

		{"ship: off-centre engine makes torque", [] {
			ShipDesign ship = makeSampleShip();
			ship.engines.front().position = {0.5, 0.0, 0.0};
			const ShipStats stats = evaluateShip(ship);
			expect(stats.thrustTorqueVacuum.length() > 1e5, "torque from 0.5 m offset");
			expect(!stats.warnings.empty(), "warns about the offset");
		}},

		{"ship: propellant mismatch", [] {
			ShipDesign ship = makeSampleShip();
			ship.tanks.front().propellantId = "hydrolox";
			const ShipStats stats = evaluateShip(ship);
			expect(!stats.valid, "kerosene engine with a hydrogen tank is invalid");
		}},

		{"flight: free fall matches physics", [] {
			// No thrust: the ship should sit on the pad.
			ShipStats stats = evaluateShip(makeSampleShip());
			FlightSim sim(stats, *findBody("moon"));
			sim.setThrottle(0.0);
			sim.step(10.0);
			expect(!sim.hasLaunched(), "stays on the pad without thrust");
			expectNear(sim.altitude(), 0.0, 1e-6, "still at the surface");
		}},

		{"flight: same ship, Earth vs Moon", [] {
			const ShipStats stats = evaluateShip(makeSampleShip());
			const Body& earth = *findBody("earth");
			const Body& moon = *findBody("moon");

			const FlightReport fromMoon = runAutopilotAscent(stats, moon, defaultAscentProfile(moon));
			std::printf("    Moon:  %s\n", fromMoon.outcome.c_str());
			expect(fromMoon.reachedOrbit, "reaches lunar orbit");
			expect(fromMoon.periapsisAltitude >= moon.minStableOrbitAlt, "periapsis above lunar minimum");

			const FlightReport fromEarth = runAutopilotAscent(stats, earth, defaultAscentProfile(earth));
			std::printf("    Earth: %s\n", fromEarth.outcome.c_str());
			expect(!fromEarth.reachedOrbit, "cannot reach Earth orbit");
		}},
	};

	for (const TestCase& test : tests)
	{
		g_current = test.name;
		const int before = g_failures;
		test.body();
		std::printf("%s %s\n", g_failures == before ? "PASS" : "FAIL", test.name);
	}
	std::printf("\n%d failure(s)\n", g_failures);
	return g_failures == 0 ? 0 : 1;
}
