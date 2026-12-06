#pragma once

// Wind gusts: a sideways shove on the ship that builds up, peaks and dies away.
//
// The core has no atmosphere yet, so a gust is described directly as a force (newtons) acting at
// a point on the ship, not as a wind speed. When the atmosphere work is done, that force will be
// worked out from wind speed and the ship's shape; the rest of this file stays the same.
//
// Gusts can be made from a seed number. The same seed always gives exactly the same gust, on any
// computer, so two ships (or two controller settings) can be tested against identical weather.
#include "physics_core/math.h"

#include <cstdint>

namespace physics_core
{
	struct Gust
	{
		double startTime = 0.0; // s after the flight starts
		double duration = 0.0;  // s from first breath to calm again
		Vec3 peakForce;         // N, world frame, at the gust's strongest moment
		Vec3 point;             // m, ship frame: where on the ship the gust pushes
	};

	// Force of the gust at `time`, world frame. Zero outside the gust. The strength follows the
	// smooth "one-minus-cosine" bump commonly used for design gusts: 0 -> peak -> 0.
	Vec3 gustForce(const Gust& gust, double time);

	// The range a random gust is drawn from.
	struct GustRange
	{
		double earliestStart = 0.0; // s
		double latestStart = 0.0;   // s
		double shortest = 1.0;      // s
		double longest = 1.0;       // s
		double weakest = 0.0;       // N at the peak
		double strongest = 0.0;     // N at the peak
		Vec3 point;                 // m, ship frame
		Vec3 up{1.0, 0.0, 0.0};     // world frame; gusts blow sideways, at right angles to this
	};

	// A gust drawn from `range`, decided entirely by `seed`.
	Gust makeGust(std::uint64_t seed, const GustRange& range);

	// Small, fully specified random number generator (SplitMix64, by Sebastiano Vigna, public
	// domain). Used instead of the C++ library's distributions, whose results may differ between
	// compilers, because flights must replay identically everywhere.
	class SeededRandom
	{
	public:
		explicit SeededRandom(std::uint64_t seed) : m_state(seed) {}
		std::uint64_t next();
		// Evenly spread in [0, 1).
		double unit();
		// Evenly spread in [low, high).
		double between(double low, double high) { return low + (high - low) * unit(); }

	private:
		std::uint64_t m_state;
	};
}
