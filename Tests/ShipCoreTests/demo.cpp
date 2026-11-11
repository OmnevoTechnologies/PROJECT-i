// Prints the sample ship's engineering readout and test-flies it from each body.
#include "ShipCore/Catalog.h"
#include "ShipCore/FlightSim.h"
#include "ShipCore/ShipDesign.h"

#include <cstdio>

using namespace shipcore;

int main()
{
	const ShipDesign ship = makeSampleShip();
	const ShipStats stats = evaluateShip(ship);

	std::printf("== %s ==\n", ship.name.c_str());
	for (size_t i = 0; i < ship.engineDesigns.size(); ++i)
	{
		const EnginePerformance& e = stats.enginePerformance[i];
		std::printf("Engine %-14s thrust %.0f kN (SL) / %.0f kN (vac), Isp %.0f s (SL) / %.0f s (vac), %.0f kg/s, mass %.0f kg\n",
			ship.engineDesigns[i].name.c_str(), e.thrustAt(101325.0) / 1e3, e.thrustVacuum / 1e3,
			e.ispAt(101325.0), e.ispVacuum, e.massFlow, e.mass.total);
	}
	std::printf("Mass: structure %.0f kg, tanks %.0f kg, engines %.0f kg, payload %.0f kg\n",
		stats.structureMass, stats.tankMass, stats.engineMass, stats.payloadMass);
	std::printf("Dry %.1f t, propellant %.1f t, wet %.1f t\n", stats.dryMass / 1e3, stats.propellantMass / 1e3, stats.wetMass / 1e3);
	std::printf("Centre of mass (wet) z = %.2f m, (dry) z = %.2f m\n", stats.centerOfMassWet.z, stats.centerOfMassDry.z);
	std::printf("Delta-v (vacuum): %.0f m/s, burn time %.0f s\n", stats.deltaVVacuum, stats.burnTime);
	for (const std::string& w : stats.warnings) std::printf("Warning: %s\n", w.c_str());
	for (const std::string& i : stats.issues) std::printf("Issue: %s\n", i.c_str());

	std::printf("\nTest flights:\n");
	for (const Body& body : bodyCatalog())
	{
		const FlightReport report = runAutopilotAscent(stats, body, defaultAscentProfile(body));
		std::printf("  %-6s TWR %.2f  %s\n", body.name.c_str(), stats.thrustToWeight(body), report.outcome.c_str());
	}
	return 0;
}
