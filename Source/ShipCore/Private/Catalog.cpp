#include "ShipCore/Catalog.h"

#include <cmath>

namespace shipcore
{
	double Body::pressureAt(double altitude) const
	{
		if (surfacePressure <= 0.0) return 0.0;
		return surfacePressure * std::exp(-(altitude > 0.0 ? altitude : 0.0) / scaleHeight);
	}

	double Body::airDensityAt(double altitude) const
	{
		if (surfaceAirDensity <= 0.0) return 0.0;
		return surfaceAirDensity * std::exp(-(altitude > 0.0 ? altitude : 0.0) / scaleHeight);
	}

	const std::vector<Material>& materialCatalog()
	{
		// id, name, density, yield, max service temp, cost/kg
		static const std::vector<Material> catalog = {
			{"al2219", "Aluminium 2219-T87", 2840.0, 395e6, 450.0, 12.0},
			{"ti64", "Titanium Ti-6Al-4V", 4430.0, 880e6, 670.0, 45.0},
			{"ss304l", "Stainless steel 304L", 7900.0, 210e6, 1100.0, 5.0},
			{"cfrp", "Carbon-fibre composite", 1600.0, 600e6, 420.0, 70.0},
			{"inconel718", "Inconel 718", 8190.0, 1030e6, 970.0, 55.0},
			{"grcop42", "GRCop-42 copper alloy", 8790.0, 190e6, 1000.0, 90.0},
			{"c103", "Niobium alloy C-103", 8850.0, 290e6, 1600.0, 400.0},
		};
		return catalog;
	}

	const std::vector<Propellant>& propellantCatalog()
	{
		// id, name, c*, gamma, O/F, bulk density
		static const std::vector<Propellant> catalog = {
			{"kerolox", "RP-1 / liquid oxygen", 1780.0, 1.22, 2.56, 1023.0},
			{"methalox", "Liquid methane / liquid oxygen", 1840.0, 1.20, 3.6, 833.0},
			{"hydrolox", "Liquid hydrogen / liquid oxygen", 2330.0, 1.20, 6.0, 362.0},
		};
		return catalog;
	}

	const std::vector<Body>& bodyCatalog()
	{
		// id, name, mu, radius, surface pressure, surface density, scale height, min stable orbit altitude
		static const std::vector<Body> catalog = {
			{"earth", "Earth", 3.986004418e14, 6371.0e3, 101325.0, 1.225, 8500.0, 140.0e3},
			{"moon", "Moon", 4.9048695e12, 1737.4e3, 0.0, 0.0, 1.0, 15.0e3},
			{"mars", "Mars", 4.282837e13, 3389.5e3, 610.0, 0.020, 11100.0, 120.0e3},
		};
		return catalog;
	}

	namespace
	{
		template <typename T>
		const T* findById(const std::vector<T>& items, const std::string& id)
		{
			for (const T& item : items)
			{
				if (item.id == id) return &item;
			}
			return nullptr;
		}
	}

	const Material* findMaterial(const std::string& id) { return findById(materialCatalog(), id); }
	const Propellant* findPropellant(const std::string& id) { return findById(propellantCatalog(), id); }
	const Body* findBody(const std::string& id) { return findById(bodyCatalog(), id); }
}
