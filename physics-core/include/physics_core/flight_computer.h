#pragma once

// The flight computer: estimator + controller. It never touches the true state.
//
//   sensor readings -> StateEstimator -> Controller -> swivel commands for the engines
//
// The pilot (a player, an AI or a flight plan) does not steer the ship. The pilot gives the
// computer a command: "point this way, at this throttle". The computer does the steering.
#include "physics_core/math.h"
#include "physics_core/rigid_body.h"
#include "physics_core/sensors.h"

namespace physics_core
{
	// What the pilot asks for.
	struct FlightCommand
	{
		double throttle = 0.0;  // 0 to 1
		Quat targetOrientation; // where the ship should point (body frame -> world frame)
	};

	struct FlightComputerSettings
	{
		int loopRateHz = 100; // the computer thinks this many times a second
		// Controller gains, the same for both steering axes.
		//   gainP: radians of engine swivel per radian the ship is pointing wrong.
		//   gainD: radians of engine swivel per radian-per-second the ship is turning (seconds).
		double gainP = 0.0;
		double gainD = 0.0;
	};

	// Keeps the computer's BELIEF about which way the ship points, by adding up gyro readings:
	// each tick it turns its estimate by (turn rate x time). It starts from a known orientation
	// (on the pad, the ship knows which way is up).
	class AttitudeEstimator
	{
	public:
		explicit AttitudeEstimator(Quat initialOrientation) : m_orientation(normalized(initialOrientation)) {}
		void update(const ImuReading& reading, double dt);
		Quat orientation() const { return m_orientation; }
		Vec3 angularVelocity() const { return m_angularVelocity; }

	private:
		Quat m_orientation;
		Vec3 m_angularVelocity;
	};

	class FlightComputer
	{
	public:
		// `physicsTimeStep`: the simulation's fixed step. The loop rate must divide into it evenly.
		// `engineLeverArmX`: where the engines are along the ship's X axis, relative to the centre
		//   of mass (negative = behind it). The computer needs it to know which way to swivel.
		FlightComputer(const FlightComputerSettings& settings, double physicsTimeStep,
		               Quat initialOrientation, double engineLeverArmX);

		void setCommand(const FlightCommand& command) { m_command = command; }
		const FlightCommand& command() const { return m_command; }

		// Call once per physics step with the latest sensor reading. The computer only "thinks"
		// on its own ticks; in between, it holds its last output.
		ControlInput update(const ImuReading& reading);

		Quat estimatedOrientation() const { return m_estimator.orientation(); }
		// How far, in radians about each body axis, the computer believes the ship is from target.
		Vec3 attitudeError() const { return m_error; }
		const FlightComputerSettings& settings() const { return m_settings; }

	private:
		FlightComputerSettings m_settings;
		AttitudeEstimator m_estimator;
		FlightCommand m_command;
		int m_stepsPerTick = 1;
		int m_stepsUntilTick = 0;
		double m_tickSeconds = 0.0;
		double m_swivelSign = 1.0;
		Vec3 m_error;
		ControlInput m_output;
	};
}
