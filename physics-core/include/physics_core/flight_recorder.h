#pragma once

// Flight recorder: every telemetry packet of a flight, kept in order, with enough information to
// know exactly what was flown. A recording can be written to text and read back with every number
// identical (docs/flight-recording-format.md).
#include "physics_core/flight_plan.h"
#include "physics_core/ship.h"
#include "physics_core/telemetry.h"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace physics_core
{
	inline constexpr int kFlightRecordingFormatVersion = 1;
	inline constexpr const char* kFlightRecordingFormatName = "projecti-flight-recording";

	struct FlightRecording
	{
		// What was flown.
		std::string coreVersion;      // version of the physics core that made the recording
		Ship ship;
		bool hasPlan = false;
		FlightPlan plan;
		double timeStep = 0.0;        // s
		int telemetryRateHz = 0;
		std::uint64_t seed = 0;
		double gravitationalParameter = 0.0;
		int firingStage = 1;

		// What happened.
		std::vector<TelemetryStream> streams;
		std::vector<TelemetryPacket> packets; // in the order they were published

		const TelemetryStream* findStream(std::string_view name) const;
		// Every recorded value of one channel, oldest first. Empty if there is no such channel.
		std::vector<double> series(std::string_view streamName, std::string_view channel) const;
		// The time stamps that go with series() for that stream.
		std::vector<double> times(std::string_view streamName) const;
	};

	struct FlightRecordingLoadResult
	{
		bool ok = false;
		FlightRecording recording;
		std::vector<std::string> errors;
	};

	std::string flightRecordingToText(const FlightRecording& recording);
	// Never throws.
	FlightRecordingLoadResult loadFlightRecordingFromText(std::string_view text);
}
