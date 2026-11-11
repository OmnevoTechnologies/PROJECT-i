#include "ShipCore/ShipDesign.h"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace shipcore
{
	namespace ship_detail
	{
		constexpr double kPi = 3.14159265358979323846;
		constexpr double kTankSafetyFactor = 1.4;

		// Adds a body's own inertia (diagonal, in ship axes) plus the parallel-axis term about `origin`.
		void addInertia(double inertia[3][3], double mass, const Vec3& position, const Vec3& origin,
			double ownXX, double ownYY, double ownZZ)
		{
			const Vec3 d = position - origin;
			const double dd = dot(d, d);
			const double c[3] = {d.x, d.y, d.z};
			for (int i = 0; i < 3; ++i)
			{
				for (int j = 0; j < 3; ++j)
				{
					inertia[i][j] += mass * ((i == j ? dd : 0.0) - c[i] * c[j]);
				}
			}
			inertia[0][0] += ownXX;
			inertia[1][1] += ownYY;
			inertia[2][2] += ownZZ;
		}

		struct MassItem
		{
			double mass;
			Vec3 position;
			double ixx, iyy, izz; // own inertia about its centre
		};

		double tankVolume(const TankPart& t)
		{
			return kPi * t.radius * t.radius * t.cylinderLength + (4.0 / 3.0) * kPi * t.radius * t.radius * t.radius;
		}

		double tankShellArea(const TankPart& t)
		{
			return 2.0 * kPi * t.radius * t.cylinderLength + 4.0 * kPi * t.radius * t.radius;
		}

		std::string fmt(double value, int precision = 3)
		{
			std::ostringstream out;
			out.precision(precision);
			out << value;
			return out.str();
		}
	}

	double ShipStats::thrustAt(double ambientPressure) const
	{
		const double vac = thrustVacuum.length();
		if (vac <= 0.0) return 0.0;
		// Pressure loss acts against each engine's exit area; approximate along the net axis.
		const double thrust = vac - ambientPressure * totalExitArea;
		return thrust > 0.0 ? thrust : 0.0;
	}

	double ShipStats::thrustToWeight(const Body& body) const
	{
		if (wetMass <= 0.0) return 0.0;
		return thrustAt(body.surfacePressure) / (wetMass * body.surfaceGravity());
	}

	ShipStats evaluateShip(const ShipDesign& design)
	{
		using namespace ship_detail;
		ShipStats stats;

		for (const EngineDesign& ed : design.engineDesigns)
		{
			stats.enginePerformance.push_back(evaluateEngine(ed));
			const EnginePerformance& perf = stats.enginePerformance.back();
			for (const std::string& issue : perf.issues)
			{
				stats.issues.push_back("Engine design '" + ed.name + "': " + issue);
			}
		}

		std::vector<MassItem> dryItems;
		std::vector<MassItem> propItems;

		// --- Structure ---
		for (const StructurePart& part : design.structures)
		{
			const Material* mat = findMaterial(part.materialId);
			if (!mat)
			{
				stats.issues.push_back("Structure '" + part.label + "' uses unknown material '" + part.materialId + "'.");
				continue;
			}
			const Vec3& s = part.size;
			const double mass = mat->density * s.x * s.y * s.z * part.solidFraction;
			stats.structureMass += mass;
			dryItems.push_back({mass, part.position,
				mass / 12.0 * (s.y * s.y + s.z * s.z),
				mass / 12.0 * (s.x * s.x + s.z * s.z),
				mass / 12.0 * (s.x * s.x + s.y * s.y)});
			stats.maxRadius = (std::max)(stats.maxRadius, 0.5 * std::sqrt(s.x * s.x + s.y * s.y));
		}

		// --- Tanks ---
		for (const TankPart& tank : design.tanks)
		{
			const Material* mat = findMaterial(tank.materialId);
			const Propellant* prop = findPropellant(tank.propellantId);
			if (!mat || !prop)
			{
				stats.issues.push_back("Tank '" + tank.label + "' has an unknown material or propellant.");
				continue;
			}
			if (tank.radius <= 0.0 || tank.cylinderLength < 0.0 || tank.wallThickness <= 0.0)
			{
				stats.issues.push_back("Tank '" + tank.label + "' has invalid dimensions.");
				continue;
			}
			const double shellMass = tankShellArea(tank) * tank.wallThickness * mat->density;
			const double capacity = tankVolume(tank) * prop->bulkDensity;
			const double fill = (std::min)((std::max)(tank.fillFraction, 0.0), 1.0);
			const double loaded = capacity * fill;

			const double hoop = tank.pressure * tank.radius / tank.wallThickness;
			if (hoop * kTankSafetyFactor > mat->yieldStrength)
			{
				stats.issues.push_back("Tank '" + tank.label + "' wall too thin: hoop stress " + fmt(hoop / 1e6) +
					" MPa x1.4 safety exceeds " + mat->name + " yield " + fmt(mat->yieldStrength / 1e6) + " MPa.");
			}

			stats.tankMass += shellMass;
			const double r = tank.radius;
			const double h = tank.cylinderLength + 2.0 * r;
			// Thin cylindrical shell for the tank, solid cylinder for the propellant.
			dryItems.push_back({shellMass, tank.position,
				shellMass * (6.0 * r * r + h * h) / 12.0, shellMass * (6.0 * r * r + h * h) / 12.0, shellMass * r * r});
			propItems.push_back({loaded, tank.position,
				loaded * (3.0 * r * r + h * h) / 12.0, loaded * (3.0 * r * r + h * h) / 12.0, loaded * r * r / 2.0});

			auto it = std::find_if(stats.propellant.begin(), stats.propellant.end(),
				[&](const PropellantLoad& p) { return p.propellantId == prop->id; });
			if (it == stats.propellant.end())
			{
				stats.propellant.push_back({prop->id, 0.0, 0.0});
				it = stats.propellant.end() - 1;
			}
			it->mass += loaded;
			it->capacity += capacity;
			stats.maxRadius = (std::max)(stats.maxRadius, r);
		}

		// --- Engines ---
		struct ActiveEngine
		{
			const EnginePerformance* perf;
			Vec3 position;
			Vec3 direction;
		};
		std::vector<ActiveEngine> active;
		for (const EnginePart& part : design.engines)
		{
			if (part.engineDesignIndex < 0 || part.engineDesignIndex >= static_cast<int>(stats.enginePerformance.size()))
			{
				stats.issues.push_back("Engine '" + part.label + "' refers to a missing engine design.");
				continue;
			}
			const EnginePerformance& perf = stats.enginePerformance[static_cast<size_t>(part.engineDesignIndex)];
			stats.engineMass += perf.mass.total;
			dryItems.push_back({perf.mass.total, part.position, 0.0, 0.0, 0.0});
			if (perf.valid)
			{
				active.push_back({&perf, part.position, part.thrustDirection.normalized()});
				stats.maxRadius = (std::max)(stats.maxRadius, std::sqrt(perf.exitArea / kPi));
			}
		}
		if (design.engines.empty()) stats.issues.push_back("The ship has no engines.");

		// --- Payload ---
		for (const PayloadPart& part : design.payloads)
		{
			stats.payloadMass += part.mass;
			dryItems.push_back({part.mass, part.position, 0.0, 0.0, 0.0});
		}

		// --- Mass properties ---
		stats.dryMass = stats.structureMass + stats.tankMass + stats.engineMass + stats.payloadMass;
		for (const PropellantLoad& p : stats.propellant) stats.propellantMass += p.mass;
		stats.wetMass = stats.dryMass + stats.propellantMass;
		if (stats.wetMass <= 0.0)
		{
			stats.issues.push_back("The ship has no mass.");
			return stats;
		}

		Vec3 dryMoment, propMoment;
		for (const MassItem& m : dryItems) dryMoment += m.position * m.mass;
		for (const MassItem& m : propItems) propMoment += m.position * m.mass;
		stats.centerOfMassDry = stats.dryMass > 0.0 ? dryMoment / stats.dryMass : Vec3{};
		stats.centerOfMassWet = (dryMoment + propMoment) / stats.wetMass;

		for (const MassItem& m : dryItems) addInertia(stats.inertiaWet, m.mass, m.position, stats.centerOfMassWet, m.ixx, m.iyy, m.izz);
		for (const MassItem& m : propItems) addInertia(stats.inertiaWet, m.mass, m.position, stats.centerOfMassWet, m.ixx, m.iyy, m.izz);

		// --- Thrust and balance ---
		for (const ActiveEngine& e : active)
		{
			const Vec3 force = e.direction * e.perf->thrustVacuum;
			stats.thrustVacuum += force;
			stats.thrustTorqueVacuum += cross(e.position - stats.centerOfMassWet, force);
			stats.totalMassFlow += e.perf->massFlow;
			stats.totalExitArea += e.perf->exitArea;
		}
		const double thrustMag = stats.thrustVacuum.length();
		if (thrustMag > 0.0)
		{
			const double cosAngle = (std::min)(1.0, (std::max)(-1.0, stats.thrustVacuum.z / thrustMag));
			stats.thrustMisalignmentDeg = std::acos(cosAngle) * 180.0 / kPi;
			stats.ispVacuum = thrustMag / (stats.totalMassFlow * kStandardGravity);
		}
		const double torqueMag = stats.thrustTorqueVacuum.length();
		if (thrustMag > 0.0 && torqueMag / thrustMag > 0.05)
		{
			stats.warnings.push_back("Thrust is off-centre by " + fmt(torqueMag / thrustMag) +
				" m from the centre of mass: the ship will spin unless it gimbals.");
		}

		// --- Propellant compatibility ---
		for (const ActiveEngine& e : active)
		{
			const bool fed = std::any_of(stats.propellant.begin(), stats.propellant.end(),
				[&](const PropellantLoad& p) { return p.propellantId == e.perf->propellantId && p.capacity > 0.0; });
			if (!fed)
			{
				stats.issues.push_back("No tank holds " + e.perf->propellantId + " for an engine that burns it.");
			}
		}
		for (const PropellantLoad& p : stats.propellant)
		{
			const bool used = std::any_of(active.begin(), active.end(),
				[&](const ActiveEngine& e) { return e.perf->propellantId == p.propellantId; });
			if (!used) stats.warnings.push_back("No engine burns " + p.propellantId + ": that tank is dead weight.");
		}

		// --- Delta-v: piecewise exact rocket equation as propellant groups run dry ---
		struct Group
		{
			double remaining;
			double massFlow;
			double thrust;
		};
		std::vector<Group> groups;
		for (const PropellantLoad& p : stats.propellant)
		{
			Group g{p.mass, 0.0, 0.0};
			PropellantEngineGroup engineGroup;
			engineGroup.propellantId = p.propellantId;
			for (const ActiveEngine& e : active)
			{
				if (e.perf->propellantId == p.propellantId)
				{
					g.massFlow += e.perf->massFlow;
					g.thrust += dot(e.direction * e.perf->thrustVacuum, stats.thrustVacuum.normalized());
					engineGroup.exitArea += e.perf->exitArea;
				}
			}
			engineGroup.thrustVacuum = g.thrust;
			engineGroup.massFlow = g.massFlow;
			stats.engineGroups.push_back(engineGroup);
			if (g.massFlow > 0.0 && g.remaining > 0.0) groups.push_back(g);
		}
		double mass = stats.wetMass;
		while (!groups.empty())
		{
			double interval = 1e300;
			double flow = 0.0;
			double thrust = 0.0;
			for (const Group& g : groups)
			{
				interval = (std::min)(interval, g.remaining / g.massFlow);
				flow += g.massFlow;
				thrust += g.thrust;
			}
			const double endMass = mass - flow * interval;
			stats.deltaVVacuum += (thrust / flow) * std::log(mass / endMass);
			stats.burnTime += interval;
			mass = endMass;
			for (Group& g : groups) g.remaining -= g.massFlow * interval;
			groups.erase(std::remove_if(groups.begin(), groups.end(), [](const Group& g) { return g.remaining <= 1e-9; }), groups.end());
		}

		stats.valid = stats.issues.empty();
		return stats;
	}

	ShipDesign makeSampleShip()
	{
		ShipDesign ship;
		ship.name = "Selene Hopper";

		EngineDesign engine;
		engine.name = "K-1 kerolox";
		engine.injector = {"kerolox", "inconel718", 0.97};
		engine.chamber.materialId = "grcop42";
		engine.chamber.throatRadius = 0.13;
		engine.chamber.chamberPressure = 9.7e6;
		engine.chamber.wallThickness = 0.02;
		engine.nozzle.materialId = "inconel718";
		engine.nozzle.expansionRatio = 16.0;
		engine.nozzle.halfAngleDeg = 15.0;
		engine.pump.ratedMassFlow = 330.0;
		engine.pump.ratedDischargePressure = 14e6;
		ship.engineDesigns.push_back(engine);

		ship.engines.push_back({"Main engine", 0, {0.0, 0.0, 0.0}, {0.0, 0.0, 1.0}});

		ship.structures.push_back({"Thrust structure", "ti64", {0.0, 0.0, 1.2}, {3.0, 3.0, 1.0}, 0.04});
		ship.structures.push_back({"Inter-tank truss", "al2219", {0.0, 0.0, 9.2}, {3.0, 3.0, 1.5}, 0.03});
		ship.structures.push_back({"Hull skin", "al2219", {0.0, 0.0, 6.0}, {3.2, 3.2, 10.0}, 0.0025});

		TankPart tank;
		tank.label = "Main tank";
		tank.materialId = "al2219";
		tank.propellantId = "kerolox";
		tank.position = {0.0, 0.0, 5.5};
		tank.radius = 1.5;
		tank.cylinderLength = 4.7;
		tank.wallThickness = 0.004;
		ship.tanks.push_back(tank);

		ship.payloads.push_back({"Crew module", 5000.0, {0.0, 0.0, 11.5}});
		return ship;
	}
}
