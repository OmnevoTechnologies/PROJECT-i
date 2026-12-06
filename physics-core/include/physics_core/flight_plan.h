#pragma once

// Flight plan and guidance.
//
//   FlightPlan -> Guidance -> FlightComputer (controller) -> engines
//
// A flight plan is a list of phases flown one after another, for example "rise straight up",
// "lean over gradually", "engine off". Guidance reads the clock, works out where the plan says the
// ship should be pointing right now, and hands that to the flight computer as a command.
// Guidance uses only the clock: it never looks at the ship's true state.
//
// Pitch is measured from straight up: 0 = vertical, pi/2 (90 degrees) = horizontal.
#include "physics_core/flight_computer.h"
#include "physics_core/math.h"

#include <string>
#include <string_view>
#include <vector>

namespace physics_core
{
	inline constexpr int kFlightPlanFormatVersion = 1;
	inline constexpr const char* kFlightPlanFormatName = "projecti-flight-plan";

	struct FlightPhase
	{
		std::string name;
		double duration = 0.0;   // s
		double throttle = 0.0;   // 0 to 1, held for the whole phase
		double pitchStart = 0.0; // rad from vertical at the start of the phase
		double pitchEnd = 0.0;   // rad from vertical at the end; the lean changes steadily between
	};

	struct FlightPlan
	{
		std::string name;
		std::vector<FlightPhase> phases;
	};

	double totalDuration(const FlightPlan& plan);

	// Problems found in a plan, in plain language. Empty means the plan is valid.
	std::vector<std::string> validateFlightPlan(const FlightPlan& plan);

	struct FlightPlanLoadResult
	{
		bool ok = false;
		FlightPlan plan;
		std::vector<std::string> errors;
	};

	// Read and write plans as JSON text (docs/flight-plan-format.md). Never throws.
	FlightPlanLoadResult loadFlightPlanFromJson(std::string_view jsonText);
	std::string flightPlanToJson(const FlightPlan& plan);

	// What the plan asks for at one moment.
	struct GuidanceTarget
	{
		int phaseIndex = -1;   // which phase is flying; -1 once the plan is over
		double throttle = 0.0;
		double pitch = 0.0;    // rad from vertical
	};

	class Guidance
	{
	public:
		// `launchOrientation`: how the ship sits at the start (its nose should point along `up`).
		// `up`: straight up at the launch site, world frame.
		// `downrange`: the compass direction to lean towards, world frame, at right angles to up.
		Guidance(const FlightPlan& plan, Quat launchOrientation, Vec3 up, Vec3 downrange);

		// `time`: seconds since the plan started.
		GuidanceTarget targetAt(double time) const;
		FlightCommand commandAt(double time) const;

		const FlightPlan& plan() const { return m_plan; }

	private:
		FlightPlan m_plan;
		Quat m_launchOrientation;
		Vec3 m_pitchAxis; // world frame: turning about this leans the nose from up towards downrange
	};
}
