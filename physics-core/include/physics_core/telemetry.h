#pragma once

// Telemetry bus: the one place every subsystem publishes its numbers, at a fixed rate.
// Displays (HUD, stats panel, Mission Control) and the flight recorder read from here. They do not
// reach into the simulation.
//
// Numbers travel in packets. Every packet has a small header (which stream it belongs to, and a
// running count so a missing packet can be noticed), a time stamp, then the data: one number per
// channel of that stream.
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace physics_core
{
	struct TelemetryChannel
	{
		std::string name; // e.g. "gimbal_z"
		std::string unit; // e.g. "rad"
	};

	// A stream is one subsystem's set of channels.
	struct TelemetryStream
	{
		int id = 0;
		std::string name;
		std::vector<TelemetryChannel> channels;
	};

	struct TelemetryPacket
	{
		int streamId = 0;
		std::uint32_t count = 0;    // 0, 1, 2, ... per stream
		double time = 0.0;          // s since the flight started
		std::vector<double> values; // one per channel, in the stream's channel order
	};

	// Stream ids used by Flight. A stream exists only if the ship has that subsystem.
	namespace stream
	{
		inline constexpr int kVehicle = 1;        // the true state of the ship
		inline constexpr int kEngines = 2;        // thrust and where each nozzle really points
		inline constexpr int kImu = 3;            // what the gyro reports
		inline constexpr int kFlightComputer = 4; // what the computer believes and commands
		inline constexpr int kGuidance = 5;       // what the flight plan is asking for
		inline constexpr int kEnvironment = 6;    // outside forces such as gusts
	}

	class TelemetryBus
	{
	public:
		// Returns false (and changes nothing) if the id is already taken.
		bool addStream(const TelemetryStream& stream);

		// Publish one packet. `values` must have one number per channel of the stream.
		void publish(int streamId, double time, const std::vector<double>& values);

		const std::vector<TelemetryStream>& streams() const { return m_streams; }
		const TelemetryStream* findStream(int streamId) const;
		const TelemetryStream* findStream(std::string_view name) const;

		// The most recent packet of a stream, or nullptr if it has not published yet.
		const TelemetryPacket* latest(int streamId) const;
		// The most recent value of one channel; `fallback` if the stream or channel is missing.
		double latestValue(int streamId, std::string_view channel, double fallback = 0.0) const;

		// Packets published since the last clearFresh(). Flight clears these at the start of each
		// physics step, so after a step this holds exactly that step's packets (often none).
		const std::vector<TelemetryPacket>& fresh() const { return m_fresh; }
		void clearFresh() { m_fresh.clear(); }

	private:
		std::size_t indexOf(int streamId) const;

		std::vector<TelemetryStream> m_streams;
		std::vector<TelemetryPacket> m_latest;   // one per stream, same order as m_streams
		std::vector<bool> m_hasPublished;
		std::vector<TelemetryPacket> m_fresh;
	};

	// Position of `channel` in a stream's channel list, or -1.
	int channelIndex(const TelemetryStream& stream, std::string_view channel);
}
