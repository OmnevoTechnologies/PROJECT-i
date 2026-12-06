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
	}

	void Flight::setCommand(const FlightCommand& command)
	{
		m_command = command;
		if (m_computer)
		{
			m_computer->setCommand(command);
		}
	}

	void Flight::step(const ExternalLoads& loads)
	{
		if (m_computer)
		{
			// The computer sees only the sensor's report of the state.
			m_lastControl = m_computer->update(m_imu.read(m_simulation.state()));
		}
		else
		{
			m_lastControl = ControlInput{m_command.throttle, 0.0, 0.0};
		}
		m_simulation.step(m_lastControl, loads);
	}
}
