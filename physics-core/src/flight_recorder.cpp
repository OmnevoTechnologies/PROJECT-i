#include "physics_core/flight_recorder.h"

#include "json.hpp"

namespace physics_core
{
	namespace
	{
		using Json = nlohmann::ordered_json;

		Json parse(std::string_view text)
		{
			return Json::parse(text.begin(), text.end(), nullptr, /*allow_exceptions*/ false);
		}
	}

	const TelemetryStream* FlightRecording::findStream(std::string_view name) const
	{
		for (const TelemetryStream& stream : streams)
		{
			if (stream.name == name) return &stream;
		}
		return nullptr;
	}

	std::vector<double> FlightRecording::series(std::string_view streamName, std::string_view channel) const
	{
		std::vector<double> out;
		const TelemetryStream* stream = findStream(streamName);
		if (!stream) return out;
		const int at = channelIndex(*stream, channel);
		if (at < 0) return out;
		for (const TelemetryPacket& packet : packets)
		{
			if (packet.streamId == stream->id) out.push_back(packet.values[static_cast<std::size_t>(at)]);
		}
		return out;
	}

	std::vector<double> FlightRecording::times(std::string_view streamName) const
	{
		std::vector<double> out;
		const TelemetryStream* stream = findStream(streamName);
		if (!stream) return out;
		for (const TelemetryPacket& packet : packets)
		{
			if (packet.streamId == stream->id) out.push_back(packet.time);
		}
		return out;
	}

	// File layout: one JSON object per line. Line 1 is the header; every later line is a packet.
	std::string flightRecordingToText(const FlightRecording& recording)
	{
		Json header;
		header["format"] = kFlightRecordingFormatName;
		header["version"] = kFlightRecordingFormatVersion;
		header["core_version"] = recording.coreVersion;
		header["time_step_s"] = recording.timeStep;
		header["telemetry_rate_hz"] = recording.telemetryRateHz;
		header["seed"] = recording.seed;
		header["gravitational_parameter_m3_per_s2"] = recording.gravitationalParameter;
		header["firing_stage"] = recording.firingStage;
		header["ship"] = parse(shipToJson(recording.ship));
		if (recording.hasPlan)
		{
			header["plan"] = parse(flightPlanToJson(recording.plan));
		}
		Json streams = Json::array();
		for (const TelemetryStream& stream : recording.streams)
		{
			Json item;
			item["id"] = stream.id;
			item["name"] = stream.name;
			Json channels = Json::array();
			for (const TelemetryChannel& channel : stream.channels)
			{
				channels.push_back({{"name", channel.name}, {"unit", channel.unit}});
			}
			item["channels"] = std::move(channels);
			streams.push_back(std::move(item));
		}
		header["streams"] = std::move(streams);

		std::string text = header.dump() + "\n";
		for (const TelemetryPacket& packet : recording.packets)
		{
			Json line;
			line["s"] = packet.streamId; // stream id
			line["n"] = packet.count;    // packet count
			line["t"] = packet.time;     // time, s
			line["d"] = packet.values;   // data
			text += line.dump();
			text += '\n';
		}
		return text;
	}

	FlightRecordingLoadResult loadFlightRecordingFromText(std::string_view text)
	{
		FlightRecordingLoadResult result;
		FlightRecording& rec = result.recording;
		auto fail = [&](const std::string& message) {
			result.errors.push_back(message);
			return result;
		};

		std::size_t lineStart = 0;
		auto nextLine = [&](std::string_view& line) {
			while (lineStart < text.size())
			{
				std::size_t end = text.find('\n', lineStart);
				if (end == std::string_view::npos) end = text.size();
				line = text.substr(lineStart, end - lineStart);
				lineStart = end + 1;
				if (!line.empty() && line != "\r") return true;
			}
			return false;
		};

		std::string_view line;
		if (!nextLine(line)) return fail("the recording file is empty");
		const Json header = parse(line);
		if (header.is_discarded() || !header.is_object()) return fail("this is not a readable flight recording");
		if (!header.contains("format") || !header["format"].is_string() || header["format"].get<std::string>() != kFlightRecordingFormatName)
		{
			return fail(std::string("recording file: \"format\" must be \"") + kFlightRecordingFormatName + "\"");
		}
		if (!header.contains("version") || !header["version"].is_number_integer() || header["version"].get<int>() != kFlightRecordingFormatVersion)
		{
			return fail("recording file: this physics core reads flight recording version " + std::to_string(kFlightRecordingFormatVersion));
		}
		const bool headerComplete =
			header.contains("core_version") && header["core_version"].is_string()
			&& header.contains("time_step_s") && header["time_step_s"].is_number()
			&& header.contains("telemetry_rate_hz") && header["telemetry_rate_hz"].is_number_integer()
			&& header.contains("seed") && header["seed"].is_number_unsigned()
			&& header.contains("gravitational_parameter_m3_per_s2") && header["gravitational_parameter_m3_per_s2"].is_number()
			&& header.contains("firing_stage") && header["firing_stage"].is_number_integer()
			&& header.contains("ship") && header["ship"].is_object()
			&& header.contains("streams") && header["streams"].is_array();
		if (!headerComplete) return fail("recording file: the header is incomplete");

		rec.coreVersion = header["core_version"].get<std::string>();
		rec.timeStep = header["time_step_s"].get<double>();
		rec.telemetryRateHz = header["telemetry_rate_hz"].get<int>();
		rec.seed = header["seed"].get<std::uint64_t>();
		rec.gravitationalParameter = header["gravitational_parameter_m3_per_s2"].get<double>();
		rec.firingStage = header["firing_stage"].get<int>();

		const ShipLoadResult ship = loadShipFromJson(header["ship"].dump());
		if (!ship.ok)
		{
			for (const std::string& error : ship.errors) result.errors.push_back("recorded ship: " + error);
			return result;
		}
		rec.ship = ship.ship;
		if (header.contains("plan"))
		{
			const FlightPlanLoadResult plan = loadFlightPlanFromJson(header["plan"].dump());
			if (!plan.ok)
			{
				for (const std::string& error : plan.errors) result.errors.push_back("recorded plan: " + error);
				return result;
			}
			rec.plan = plan.plan;
			rec.hasPlan = true;
		}

		for (const Json& item : header["streams"])
		{
			const bool good = item.is_object() && item.contains("id") && item["id"].is_number_integer()
				&& item.contains("name") && item["name"].is_string()
				&& item.contains("channels") && item["channels"].is_array();
			if (!good) return fail("recording file: a stream description is damaged");
			TelemetryStream stream;
			stream.id = item["id"].get<int>();
			stream.name = item["name"].get<std::string>();
			for (const Json& channel : item["channels"])
			{
				if (!channel.is_object() || !channel.contains("name") || !channel["name"].is_string()
				    || !channel.contains("unit") || !channel["unit"].is_string())
				{
					return fail("recording file: a channel description is damaged");
				}
				stream.channels.push_back({channel["name"].get<std::string>(), channel["unit"].get<std::string>()});
			}
			rec.streams.push_back(std::move(stream));
		}

		std::size_t lineNumber = 1;
		while (nextLine(line))
		{
			++lineNumber;
			const std::string where = "recording file, line " + std::to_string(lineNumber);
			const Json item = parse(line);
			const bool good = item.is_object() && item.contains("s") && item["s"].is_number_integer()
				&& item.contains("n") && item["n"].is_number_unsigned()
				&& item.contains("t") && item["t"].is_number()
				&& item.contains("d") && item["d"].is_array();
			if (!good) return fail(where + ": not a readable packet");
			TelemetryPacket packet;
			packet.streamId = item["s"].get<int>();
			packet.count = item["n"].get<std::uint32_t>();
			packet.time = item["t"].get<double>();
			const TelemetryStream* stream = nullptr;
			for (const TelemetryStream& candidate : rec.streams)
			{
				if (candidate.id == packet.streamId) stream = &candidate;
			}
			if (!stream) return fail(where + ": packet for a stream the header does not describe");
			if (item["d"].size() != stream->channels.size()) return fail(where + ": wrong number of values for stream \"" + stream->name + "\"");
			for (const Json& value : item["d"])
			{
				if (!value.is_number()) return fail(where + ": a value is not a number");
				packet.values.push_back(value.get<double>());
			}
			rec.packets.push_back(std::move(packet));
		}
		result.ok = true;
		return result;
	}
}
