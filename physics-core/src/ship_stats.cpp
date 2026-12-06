#include "physics_core/ship_stats.h"

#include <algorithm>
#include <cmath>
#include <set>

namespace physics_core
{
	namespace
	{
		// Mass a part carries besides itself, with tanks at the given fill.
		double contentsMass(const Part& part, double propellantFraction)
		{
			switch (part.type)
			{
			case PartType::Tank: return part.propellantMass * propellantFraction;
			case PartType::PayloadBay: return part.payloadMass;
			default: return 0.0;
			}
		}

		// Inertia of a uniform solid cylinder of mass `m` lying along its own X axis, about its
		// centre: (1/2) m r^2 along the axis, (1/12) m (3 r^2 + L^2) across it.
		Mat3 cylinderInertia(double m, double length, double radius)
		{
			Mat3 I;
			I.m[0][0] = 0.5 * m * radius * radius;
			I.m[1][1] = I.m[2][2] = m * (3.0 * radius * radius + length * length) / 12.0;
			return I;
		}

		// Re-express a part's inertia along the ship's axes: R * I * R-transpose.
		Mat3 rotateInertia(const Mat3& I, Quat q)
		{
			const Vec3 columns[3] = {rotate(q, {1, 0, 0}), rotate(q, {0, 1, 0}), rotate(q, {0, 0, 1})};
			double R[3][3];
			for (int c = 0; c < 3; ++c)
			{
				R[0][c] = columns[c].x;
				R[1][c] = columns[c].y;
				R[2][c] = columns[c].z;
			}
			Mat3 out;
			for (int i = 0; i < 3; ++i)
				for (int j = 0; j < 3; ++j)
					for (int k = 0; k < 3; ++k)
						for (int l = 0; l < 3; ++l)
							out.m[i][j] += R[i][k] * I.m[k][l] * R[j][l];
			return out;
		}
	}

	namespace
	{
		// `fill(part)` says how full each tank is (0 to 1).
		template <typename Fill>
		MassSummary summarise(const Ship& ship, int fromStage, Fill fill)
		{
			MassSummary summary;
			Vec3 weighted;
			for (const Part& part : ship.parts)
			{
				if (part.stage < fromStage) continue;
				const double m = part.dryMass + contentsMass(part, fill(part));
				summary.mass += m;
				weighted = weighted + part.position * m;
			}
			if (summary.mass <= 0.0)
			{
				return summary;
			}
			summary.centreOfMass = weighted / summary.mass;

			for (const Part& part : ship.parts)
			{
				if (part.stage < fromStage) continue;
				const double m = part.dryMass + contentsMass(part, fill(part));
				const Mat3 own = rotateInertia(cylinderInertia(m, part.length, part.radius), normalized(part.orientation));
				// Parallel-axis theorem: a mass away from the centre of mass adds m * (d^2 - d d^T).
				const Vec3 d = part.position - summary.centreOfMass;
				const double dd = dot(d, d);
				const double dv[3] = {d.x, d.y, d.z};
				for (int i = 0; i < 3; ++i)
				{
					for (int j = 0; j < 3; ++j)
					{
						summary.inertia.m[i][j] += own.m[i][j] + m * ((i == j ? dd : 0.0) - dv[i] * dv[j]);
					}
				}
			}
			return summary;
		}
	}

	MassSummary computeMassSummary(const Ship& ship, int fromStage, double propellantFraction)
	{
		return summarise(ship, fromStage, [=](const Part&) { return propellantFraction; });
	}

	MassSummary computeFlightMassSummary(const Ship& ship, int firingStage, double propellantFraction)
	{
		return summarise(ship, firingStage, [=](const Part& part) {
			return part.stage == firingStage ? propellantFraction : 1.0;
		});
	}

	ShipStats computeShipStats(const Ship& ship, double referenceGravity)
	{
		ShipStats stats;
		stats.loaded = computeMassSummary(ship, 1, 1.0);
		stats.empty = computeMassSummary(ship, 1, 0.0);
		stats.totalMass = stats.loaded.mass;
		stats.dryMass = stats.empty.mass;
		stats.propellantMass = stats.totalMass - stats.dryMass;

		std::set<int> stageNumbers;
		for (const Part& part : ship.parts)
		{
			stageNumbers.insert(part.stage);
			if (part.type == PartType::PayloadBay) stats.payloadMass += part.payloadMass;
		}

		for (int stage : stageNumbers)
		{
			StageStats s;
			s.stage = stage;
			double massFlowPerG0 = 0.0; // sum of thrust / Isp
			for (const Part& part : ship.parts)
			{
				if (part.stage != stage) continue;
				if (part.type == PartType::Tank) s.propellantMass += part.propellantMass;
				if (part.type == PartType::Engine)
				{
					s.thrust += part.thrust;
					massFlowPerG0 += part.thrust / part.specificImpulse;
				}
			}
			s.startMass = computeMassSummary(ship, stage, 1.0).mass;
			s.endMass = s.startMass - s.propellantMass;
			if (s.thrust > 0.0)
			{
				// Engines with different efficiencies combine as total thrust / total mass flow.
				s.specificImpulse = s.thrust / massFlowPerG0;
				s.burnTime = s.propellantMass / (massFlowPerG0 / kStandardGravity);
				if (s.propellantMass > 0.0 && s.endMass > 0.0)
				{
					// Tsiolkovsky rocket equation.
					s.deltaV = s.specificImpulse * kStandardGravity * std::log(s.startMass / s.endMass);
				}
				if (s.startMass > 0.0 && referenceGravity > 0.0)
				{
					s.thrustToWeight = s.thrust / (s.startMass * referenceGravity);
				}
			}
			stats.totalDeltaV += s.deltaV;
			stats.stages.push_back(s);
		}
		if (!stats.stages.empty())
		{
			stats.thrustToWeight = stats.stages.front().thrustToWeight;
		}
		return stats;
	}
}
