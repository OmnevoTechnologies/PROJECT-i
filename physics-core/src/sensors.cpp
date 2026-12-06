#include "physics_core/sensors.h"

#include <algorithm>
#include <cmath>

namespace physics_core
{
	namespace
	{
		constexpr double kPi = 3.14159265358979323846;
	}

	ImuSensor::ImuSensor(const ImuSettings& settings, double physicsTimeStep, std::uint64_t seed)
		: m_settings(settings), m_random(seed)
	{
		const double physicsRate = 1.0 / physicsTimeStep;
		if (settings.sampleRateHz > 0.0)
		{
			m_stepsPerSample = std::max(1, static_cast<int>(std::llround(physicsRate / settings.sampleRateHz)));
		}
		m_sampleSeconds = m_stepsPerSample * physicsTimeStep;
		// White noise of a given density, averaged over one sample period, has this spread.
		m_noiseSigma = settings.noiseDensity / std::sqrt(m_sampleSeconds);
		// The constant part of the bias: unknown to the computer, fixed for this flight.
		m_bias = {settings.biasSigma * gaussian(), settings.biasSigma * gaussian(), settings.biasSigma * gaussian()};
	}

	double ImuSensor::gaussian()
	{
		// Box-Muller: turns two evenly spread random numbers into one bell-curve number.
		const double u1 = 1.0 - m_random.unit(); // (0, 1], so the logarithm is safe
		const double u2 = m_random.unit();
		return std::sqrt(-2.0 * std::log(u1)) * std::cos(2.0 * kPi * u2);
	}

	ImuReading ImuSensor::read(const RigidBodyState& truth)
	{
		if (m_stepsUntilSample > 0)
		{
			--m_stepsUntilSample;
			return m_reading; // between samples: repeat the last report
		}
		m_stepsUntilSample = m_stepsPerSample - 1;

		if (m_settings.biasWalk > 0.0)
		{
			const double wander = m_settings.biasWalk * std::sqrt(m_sampleSeconds);
			m_bias = m_bias + Vec3{wander * gaussian(), wander * gaussian(), wander * gaussian()};
		}

		auto measure = [&](double trueRate, double bias) {
			double value = trueRate + bias;
			if (m_noiseSigma > 0.0) value += m_noiseSigma * gaussian();
			if (m_settings.range > 0.0) value = std::clamp(value, -m_settings.range, m_settings.range);
			if (m_settings.resolution > 0.0) value = std::round(value / m_settings.resolution) * m_settings.resolution;
			return value;
		};
		m_reading.angularVelocity = {measure(truth.angularVelocity.x, m_bias.x),
		                             measure(truth.angularVelocity.y, m_bias.y),
		                             measure(truth.angularVelocity.z, m_bias.z)};
		return m_reading;
	}
}
