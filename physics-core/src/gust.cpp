#include "physics_core/gust.h"

#include <cmath>

namespace physics_core
{
	namespace
	{
		constexpr double kPi = 3.14159265358979323846;
	}

	Vec3 gustForce(const Gust& gust, double time)
	{
		const double into = time - gust.startTime;
		if (gust.duration <= 0.0 || into <= 0.0 || into >= gust.duration)
		{
			return {};
		}
		const double strength = 0.5 * (1.0 - std::cos(2.0 * kPi * into / gust.duration));
		return gust.peakForce * strength;
	}

	std::uint64_t SeededRandom::next()
	{
		// SplitMix64. The constants are part of the published algorithm.
		m_state += 0x9E3779B97F4A7C15ULL;
		std::uint64_t z = m_state;
		z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
		z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
		return z ^ (z >> 31);
	}

	double SeededRandom::unit()
	{
		// Top 53 bits become a double in [0, 1): exact, with no rounding surprises.
		return static_cast<double>(next() >> 11) * (1.0 / 9007199254740992.0);
	}

	Gust makeGust(std::uint64_t seed, const GustRange& range)
	{
		SeededRandom random(seed);
		Gust gust;
		gust.startTime = random.between(range.earliestStart, range.latestStart);
		gust.duration = random.between(range.shortest, range.longest);
		gust.point = range.point;
		const double strength = random.between(range.weakest, range.strongest);
		const double bearing = random.between(0.0, 2.0 * kPi);

		// Two directions at right angles to "up" and to each other, to aim the gust sideways.
		const Vec3 up = range.up / length(range.up);
		const Vec3 helper = std::abs(up.x) < 0.9 ? Vec3{1.0, 0.0, 0.0} : Vec3{0.0, 1.0, 0.0};
		Vec3 east = cross(up, helper);
		east = east / length(east);
		const Vec3 north = cross(up, east);
		gust.peakForce = (east * std::cos(bearing) + north * std::sin(bearing)) * strength;
		return gust;
	}
}
