#include "physics_core/telemetry.h"

namespace physics_core
{
	namespace
	{
		constexpr std::size_t kNone = static_cast<std::size_t>(-1);
	}

	int channelIndex(const TelemetryStream& stream, std::string_view channel)
	{
		for (std::size_t i = 0; i < stream.channels.size(); ++i)
		{
			if (stream.channels[i].name == channel) return static_cast<int>(i);
		}
		return -1;
	}

	std::size_t TelemetryBus::indexOf(int streamId) const
	{
		for (std::size_t i = 0; i < m_streams.size(); ++i)
		{
			if (m_streams[i].id == streamId) return i;
		}
		return kNone;
	}

	bool TelemetryBus::addStream(const TelemetryStream& stream)
	{
		if (indexOf(stream.id) != kNone)
		{
			return false;
		}
		m_streams.push_back(stream);
		TelemetryPacket empty;
		empty.streamId = stream.id;
		m_latest.push_back(empty);
		m_hasPublished.push_back(false);
		return true;
	}

	void TelemetryBus::publish(int streamId, double time, const std::vector<double>& values)
	{
		const std::size_t index = indexOf(streamId);
		if (index == kNone || values.size() != m_streams[index].channels.size())
		{
			return; // unknown stream or wrong number of values: nothing is published
		}
		TelemetryPacket& packet = m_latest[index];
		packet.count = m_hasPublished[index] ? packet.count + 1 : 0;
		packet.time = time;
		packet.values = values;
		m_hasPublished[index] = true;
		m_fresh.push_back(packet);
	}

	const TelemetryStream* TelemetryBus::findStream(int streamId) const
	{
		const std::size_t index = indexOf(streamId);
		return index == kNone ? nullptr : &m_streams[index];
	}

	const TelemetryStream* TelemetryBus::findStream(std::string_view name) const
	{
		for (const TelemetryStream& stream : m_streams)
		{
			if (stream.name == name) return &stream;
		}
		return nullptr;
	}

	const TelemetryPacket* TelemetryBus::latest(int streamId) const
	{
		const std::size_t index = indexOf(streamId);
		return (index == kNone || !m_hasPublished[index]) ? nullptr : &m_latest[index];
	}

	double TelemetryBus::latestValue(int streamId, std::string_view channel, double fallback) const
	{
		const std::size_t index = indexOf(streamId);
		if (index == kNone || !m_hasPublished[index]) return fallback;
		const int at = channelIndex(m_streams[index], channel);
		return at < 0 ? fallback : m_latest[index].values[static_cast<std::size_t>(at)];
	}
}
