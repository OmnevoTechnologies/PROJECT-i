#pragma once

// Flight: one ship flying under its own flight computer. This is what the game talks to.
//
//   command in -> flight computer -> engines -> physics -> sensors -> back to the computer
//
// The game gives commands and reads results. It never sets the ship's attitude or swivels an
// engine itself.
#include "physics_core/flight_computer.h"
#include "physics_core/flight_plan.h"
#include "physics_core/flight_recorder.h"
#include "physics_core/gust.h"
#include "physics_core/rigid_body.h"
#include "physics_core/sensors.h"
#include "physics_core/ship.h"
#include "physics_core/telemetry.h"

#include <optional>
#include <vector>

namespace physics_core
{
	class Flight
	{
	public:
		// The flight computer's settings come from the ship's flight_computer part, and its gyro
		// from the ship's imu part. A ship without a flight computer has no steering: throttle
		// still works, the engines stay centred. A flight computer without a gyro is blind: it
		// believes the ship never turns.
		Flight(const Ship& ship, const ShipSimulationConfig& config, const RigidBodyState& initialState);

		void setCommand(const FlightCommand& command);
		const FlightCommand& command() const { return m_command; }

		// Hand the flight to a plan, starting now. "Up" is taken from where the ship is; the ship
		// leans towards `downrange` (world frame). While a plan is flying, guidance issues the
		// commands and setCommand is ignored. clearPlan() returns control to the pilot.
		void setPlan(const FlightPlan& plan, Vec3 downrange);
		void clearPlan() { m_guidance.reset(); }
		bool hasPlan() const { return m_guidance.has_value(); }
		// What the plan is asking for right now (phase, throttle, pitch).
		GuidanceTarget planTarget() const;

		// Schedule a gust. It pushes on the ship at its own point, so it both shoves and twists.
		void addGust(const Gust& gust) { m_gusts.push_back(gust); }
		// Total gust force on the ship during the latest step, N, world frame.
		Vec3 lastGustForce() const { return m_lastGustForce; }

		// Advance one fixed time step. `loads` are outside pushes such as wind.
		void step(const ExternalLoads& loads = {});

		// The telemetry bus. Displays read their numbers from here: telemetry().latestValue(...).
		const TelemetryBus& telemetry() const { return m_bus; }

		// Start keeping every telemetry packet from now on. recording() is the result so far.
		void startRecording();
		bool isRecording() const { return m_recording.has_value(); }
		const FlightRecording& recording() const { return *m_recording; }

		// The true state. For tests and for building new displays; the flight computer cannot see it.
		const Simulation& truth() const { return m_simulation; }
		bool hasFlightComputer() const { return m_computer.has_value(); }
		const FlightComputer& computer() const { return *m_computer; }
		bool hasImu() const { return m_imu.has_value(); }
		const ImuSensor& imu() const { return *m_imu; }
		// What the computer asked of the engines on the latest step.
		const ControlInput& lastControl() const { return m_lastControl; }

	private:
		Simulation m_simulation;
		std::optional<ImuSensor> m_imu;
		std::optional<FlightComputer> m_computer;
		FlightCommand m_command;
		ControlInput m_lastControl;
		std::optional<Guidance> m_guidance;
		double m_planStartTime = 0.0;
		GuidanceTarget m_lastPlanTarget; // what the plan asked for during the latest step
		std::vector<Gust> m_gusts;
		Ship m_ship;
		ShipSimulationConfig m_config;
		TelemetryBus m_bus;
		int m_stepsPerPacket = 8;
		std::optional<FlightRecording> m_recording;

		void publishTelemetry();
		Vec3 m_lastGustForce;
	};
}
