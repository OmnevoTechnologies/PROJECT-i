#include "physics_core/gimbal.h"

#include <algorithm>
#include <cmath>

namespace physics_core
{
	namespace
	{
		double moveTowards(double current, double target, double maxStep)
		{
			return current + std::clamp(target - current, -maxStep, maxStep);
		}
	}

	GimbalActuator::GimbalActuator(const GimbalLimits& limits, double timeStep)
		: m_limits(limits)
	{
		m_limits.range = std::max(limits.range, 0.0);
		m_limits.rate = std::max(limits.rate, 0.0);
		m_limits.delay = std::max(limits.delay, 0.0);
		m_maxStep = m_limits.rate * timeStep;
		// The delay is a whole number of time steps: commands queue up and come out later.
		const auto delaySteps = static_cast<std::size_t>(std::llround(m_limits.delay / timeStep));
		m_pipeline.assign(delaySteps, Command{});
	}

	void GimbalActuator::update(double commandY, double commandZ)
	{
		Command command{commandY, commandZ};
		if (!m_pipeline.empty())
		{
			// Swap the new command for the one issued `delay` seconds ago.
			std::swap(command, m_pipeline[m_next]);
			m_next = (m_next + 1) % m_pipeline.size();
		}
		const double targetY = std::clamp(command.y, -m_limits.range, m_limits.range);
		const double targetZ = std::clamp(command.z, -m_limits.range, m_limits.range);
		m_angleY = moveTowards(m_angleY, targetY, m_maxStep);
		m_angleZ = moveTowards(m_angleZ, targetZ, m_maxStep);
	}

	Vec3 GimbalActuator::thrustDirection() const
	{
		return {std::cos(m_angleY) * std::cos(m_angleZ), std::cos(m_angleY) * std::sin(m_angleZ), -std::sin(m_angleY)};
	}
}
