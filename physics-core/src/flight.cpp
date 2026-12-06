#include "physics_core/flight.h"

#include "physics_core/ship_stats.h"

namespace physics_core
{
	Flight::Flight(const Ship& ship, const ShipSimulationConfig& config, const RigidBodyState& initialState)
		: m_simulation(ship, config, initialState)
	{
		m_command.targetOrientation = m_simulation.state().orientation;

		// Where the firing stage's engines sit relative to the centre of mass (thrust-weighted).
		double thrust = 0.0;
		double weightedX = 0.0;
		for (const Part& part : ship.parts)
		{
			if (part.type == PartType::Engine && part.stage == config.firingStage)
			{
				thrust += part.thrust;
				weightedX += part.thrust * part.position.x;
			}
		}
		const double leverArmX = thrust > 0.0
			? weightedX / thrust - m_simulation.massSummary().centreOfMass.x
			: -1.0;

		for (const Part& part : ship.parts)
		{
			if (part.type == PartType::FlightComputer && part.stage >= config.firingStage)
			{
				FlightComputerSettings settings;
				settings.loopRateHz = part.loopRateHz;
				settings.gainP = part.gainP;
				settings.gainD = part.gainD;
				m_computer.emplace(settings, config.timeStep, m_simulation.state().orientation, leverArmX);
				break; // the first flight computer is in charge
			}
		}

		for (const Part& part : ship.parts)
		{
			if (part.type == PartType::Imu && part.stage >= config.firingStage)
			{
				ImuSettings settings;
				settings.sampleRateHz = part.sampleRateHz;
				settings.noiseDensity = part.noiseDensity;
				settings.biasSigma = part.biasSigma;
				settings.biasWalk = part.biasWalk;
				settings.resolution = part.resolution;
				settings.range = part.range;
				m_imu.emplace(settings, config.timeStep, config.seed);
				break; // the first gyro is the one the computer listens to
			}
		}
	}

	void Flight::setCommand(const FlightCommand& command)
	{
		if (m_guidance)
		{
			return; // a plan is flying the ship
		}
		m_command = command;
		if (m_computer)
		{
			m_computer->setCommand(command);
		}
	}

	void Flight::setPlan(const FlightPlan& plan, Vec3 downrange)
	{
		const Vec3 position = m_simulation.state().position;
		const double distance = length(position);
		// Straight up is directly away from the centre of the planet. In empty space with no
		// planet, use the way the nose is pointing.
		const Vec3 up = distance > 0.0 ? position / distance : rotate(m_simulation.state().orientation, {1.0, 0.0, 0.0});
		m_guidance.emplace(plan, m_simulation.state().orientation, up, downrange);
		m_planStartTime = m_simulation.time();
	}

	GuidanceTarget Flight::planTarget() const
	{
		return m_guidance ? m_guidance->targetAt(m_simulation.time() - m_planStartTime) : GuidanceTarget{};
	}

	void Flight::step(const ExternalLoads& loads)
	{
		if (m_guidance)
		{
			// Guidance turns the plan and the clock into this step's command.
			m_command = m_guidance->commandAt(m_simulation.time() - m_planStartTime);
			if (m_computer)
			{
				m_computer->setCommand(m_command);
			}
		}

		if (m_computer)
		{
			// The computer sees only the sensor's report of the state.
			// With no gyro fitted, it is told the ship is not turning at all.
			const ImuReading reading = m_imu ? m_imu->read(m_simulation.state()) : ImuReading{};
			m_lastControl = m_computer->update(reading);
		}
		else
		{
			m_lastControl = ControlInput{m_command.throttle, 0.0, 0.0};
		}
		// Gusts: each pushes at its own point on the ship, so it has a lever arm about the centre
		// of mass and twists the ship as well as shoving it.
		ExternalLoads total = loads;
		m_lastGustForce = {};
		if (!m_gusts.empty())
		{
			const double time = m_simulation.time();
			const Quat orientation = m_simulation.state().orientation;
			const Vec3 centreOfMass = m_simulation.massSummary().centreOfMass;
			for (const Gust& gust : m_gusts)
			{
				const Vec3 force = gustForce(gust, time);
				m_lastGustForce = m_lastGustForce + force;
				total.force = total.force + force;
				total.torque = total.torque + cross(gust.point - centreOfMass, rotateInverse(orientation, force));
			}
		}
		m_simulation.step(m_lastControl, total);
	}
}
