#include "physics_core/flight_plan.h"

#include "json.hpp"

#include <cmath>

namespace physics_core
{
	namespace
	{
		using Json = nlohmann::ordered_json;
		constexpr double kPi = 3.14159265358979323846;

		bool readNumber(const Json& object, const char* key, double& out, const std::string& where,
		                std::vector<std::string>& errors)
		{
			const auto it = object.find(key);
			if (it == object.end())
			{
				errors.push_back(where + ": missing \"" + key + "\"");
				return false;
			}
			if (!it->is_number())
			{
				errors.push_back(where + ": \"" + key + "\" must be a number");
				return false;
			}
			out = it->get<double>();
			return true;
		}
	}

	double totalDuration(const FlightPlan& plan)
	{
		double total = 0.0;
		for (const FlightPhase& phase : plan.phases) total += phase.duration;
		return total;
	}

	std::vector<std::string> validateFlightPlan(const FlightPlan& plan)
	{
		std::vector<std::string> errors;
		if (plan.phases.empty())
		{
			errors.push_back("the flight plan has no phases");
		}
		int number = 0;
		for (const FlightPhase& phase : plan.phases)
		{
			++number;
			const std::string where = "phase " + std::to_string(number) + " (\"" + phase.name + "\")";
			if (!(std::isfinite(phase.duration) && phase.duration > 0.0))
			{
				errors.push_back(where + ": duration must be more than zero");
			}
			if (!(std::isfinite(phase.throttle) && phase.throttle >= 0.0 && phase.throttle <= 1.0))
			{
				errors.push_back(where + ": throttle must be between 0 and 1");
			}
			for (double pitch : {phase.pitchStart, phase.pitchEnd})
			{
				if (!(std::isfinite(pitch) && pitch >= 0.0 && pitch <= kPi))
				{
					errors.push_back(where + ": pitch must be between 0 (straight up) and pi (straight down)");
					break;
				}
			}
		}
		return errors;
	}

	FlightPlanLoadResult loadFlightPlanFromJson(std::string_view jsonText)
	{
		FlightPlanLoadResult result;
		const Json root = Json::parse(jsonText.begin(), jsonText.end(), nullptr, /*allow_exceptions*/ false);
		if (root.is_discarded() || !root.is_object())
		{
			result.errors.push_back("this is not a readable JSON flight plan file");
			return result;
		}
		const auto format = root.find("format");
		const auto version = root.find("version");
		if (format == root.end() || !format->is_string() || format->get<std::string>() != kFlightPlanFormatName)
		{
			result.errors.push_back(std::string("flight plan file: \"format\" must be \"") + kFlightPlanFormatName + "\"");
			return result;
		}
		if (version == root.end() || !version->is_number_integer() || version->get<int>() != kFlightPlanFormatVersion)
		{
			result.errors.push_back("flight plan file: this physics core reads flight plan version " + std::to_string(kFlightPlanFormatVersion));
			return result;
		}
		const auto name = root.find("name");
		if (name != root.end() && name->is_string())
		{
			result.plan.name = name->get<std::string>();
		}
		const auto phases = root.find("phases");
		if (phases == root.end() || !phases->is_array())
		{
			result.errors.push_back("flight plan file: missing the \"phases\" list");
			return result;
		}
		int number = 0;
		for (const Json& item : *phases)
		{
			++number;
			const std::string where = "phase " + std::to_string(number);
			if (!item.is_object())
			{
				result.errors.push_back(where + " is not an object");
				continue;
			}
			FlightPhase phase;
			const auto phaseName = item.find("name");
			if (phaseName != item.end() && phaseName->is_string())
			{
				phase.name = phaseName->get<std::string>();
			}
			readNumber(item, "duration_s", phase.duration, where, result.errors);
			readNumber(item, "throttle", phase.throttle, where, result.errors);
			readNumber(item, "pitch_start_rad", phase.pitchStart, where, result.errors);
			readNumber(item, "pitch_end_rad", phase.pitchEnd, where, result.errors);
			result.plan.phases.push_back(phase);
		}
		if (result.errors.empty())
		{
			result.errors = validateFlightPlan(result.plan);
		}
		result.ok = result.errors.empty();
		return result;
	}

	std::string flightPlanToJson(const FlightPlan& plan)
	{
		Json root;
		root["format"] = kFlightPlanFormatName;
		root["version"] = kFlightPlanFormatVersion;
		root["name"] = plan.name;
		Json phases = Json::array();
		for (const FlightPhase& phase : plan.phases)
		{
			Json item;
			item["name"] = phase.name;
			item["duration_s"] = phase.duration;
			item["throttle"] = phase.throttle;
			item["pitch_start_rad"] = phase.pitchStart;
			item["pitch_end_rad"] = phase.pitchEnd;
			phases.push_back(std::move(item));
		}
		root["phases"] = std::move(phases);
		return root.dump(2) + "\n";
	}

	Guidance::Guidance(const FlightPlan& plan, Quat launchOrientation, Vec3 up, Vec3 downrange)
		: m_plan(plan), m_launchOrientation(normalized(launchOrientation))
	{
		const Vec3 axis = cross(up, downrange);
		const double size = length(axis);
		m_pitchAxis = size > 0.0 ? axis / size : Vec3{0.0, 0.0, 1.0};
	}

	GuidanceTarget Guidance::targetAt(double time) const
	{
		GuidanceTarget target;
		double phaseStart = 0.0;
		double lastPitch = 0.0;
		for (std::size_t i = 0; i < m_plan.phases.size(); ++i)
		{
			const FlightPhase& phase = m_plan.phases[i];
			if (time < phaseStart + phase.duration)
			{
				const double through = time <= phaseStart ? 0.0 : (time - phaseStart) / phase.duration;
				target.phaseIndex = static_cast<int>(i);
				target.throttle = phase.throttle;
				target.pitch = phase.pitchStart + (phase.pitchEnd - phase.pitchStart) * through;
				return target;
			}
			phaseStart += phase.duration;
			lastPitch = phase.pitchEnd;
		}
		// Plan over: engine off, keep pointing where the last phase ended.
		target.pitch = lastPitch;
		return target;
	}

	FlightCommand Guidance::commandAt(double time) const
	{
		const GuidanceTarget target = targetAt(time);
		FlightCommand command;
		command.throttle = target.throttle;
		// Lean the launch orientation over by the pitch angle, about the pitch axis.
		command.targetOrientation = normalized(quatFromAxisAngle(m_pitchAxis, target.pitch) * m_launchOrientation);
		return command;
	}
}
