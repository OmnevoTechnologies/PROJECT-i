#pragma once

// Flight: one ship flying under its own flight computer. This is what the game talks to.
//
//   command in -> flight computer -> engines -> physics -> sensors -> back to the computer
//
// The game gives commands and reads results. It never sets the ship's attitude or swivels an
// engine itself.
#include "physics_core/flight_computer.h"
#include "physics_core/rigid_body.h"
#include "physics_core/sensors.h"
#include "physics_core/ship.h"

#include <optional>

namespace physics_core
{
	class Flight
	{
	public:
		// The flight computer's settings come from the ship's flight_computer part. A ship
		// without one has no steering: throttle still works, the engines stay centred.
		Flight(const Ship& ship, const ShipSimulationConfig& config, const RigidBodyState& initialState);

		void setCommand(const FlightCommand& command);
		const FlightCommand& command() const { return m_command; }

		// Advance one fixed time step. `loads` are outside pushes such as wind.
		void step(const ExternalLoads& loads = {});

		// The true state. For displays, recording and tests; the flight computer cannot see it.
		const Simulation& truth() const { return m_simulation; }
		bool hasFlightComputer() const { return m_computer.has_value(); }
		const FlightComputer& computer() const { return *m_computer; }
		// What the computer asked of the engines on the latest step.
		const ControlInput& lastControl() const { return m_lastControl; }

	private:
		Simulation m_simulation;
		ImuSensor m_imu;
		std::optional<FlightComputer> m_computer;
		FlightCommand m_command;
		ControlInput m_lastControl;
	};
}
