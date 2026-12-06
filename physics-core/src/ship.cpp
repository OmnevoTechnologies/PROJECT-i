#include "physics_core/ship.h"

#include "physics_core/version.h"

#include "json.hpp"

#include <array>
#include <cmath>
#include <set>

namespace physics_core
{
	namespace
	{
		using Json = nlohmann::ordered_json;

		struct TypeName
		{
			PartType type;
			const char* name;
		};
		constexpr std::array<TypeName, 6> kTypeNames{{
			{PartType::Structure, "structure"},
			{PartType::Tank, "tank"},
			{PartType::Engine, "engine"},
			{PartType::PayloadBay, "payload_bay"},
			{PartType::FlightComputer, "flight_computer"},
			{PartType::Imu, "imu"},
		}};

		// Reads fields from one JSON object, collecting plain-language errors as it goes.
		class Reader
		{
		public:
			Reader(const Json& object, std::string where, std::vector<std::string>& errors)
				: m_object(object), m_where(std::move(where)), m_errors(errors) {}

			void fail(const std::string& message) { m_errors.push_back(m_where + ": " + message); }

			bool number(const char* key, double& out, bool required)
			{
				const auto it = m_object.find(key);
				if (it == m_object.end())
				{
					if (required) fail(std::string("missing \"") + key + "\"");
					return false;
				}
				if (!it->is_number())
				{
					fail(std::string("\"") + key + "\" must be a number");
					return false;
				}
				out = it->get<double>();
				return true;
			}

			bool integer(const char* key, int& out, bool required)
			{
				const auto it = m_object.find(key);
				if (it == m_object.end())
				{
					if (required) fail(std::string("missing \"") + key + "\"");
					return false;
				}
				if (!it->is_number_integer())
				{
					fail(std::string("\"") + key + "\" must be a whole number");
					return false;
				}
				out = it->get<int>();
				return true;
			}

			bool text(const char* key, std::string& out, bool required)
			{
				const auto it = m_object.find(key);
				if (it == m_object.end())
				{
					if (required) fail(std::string("missing \"") + key + "\"");
					return false;
				}
				if (!it->is_string())
				{
					fail(std::string("\"") + key + "\" must be text");
					return false;
				}
				out = it->get<std::string>();
				return true;
			}

			template <std::size_t N>
			bool numbers(const char* key, std::array<double, N>& out, bool required)
			{
				const auto it = m_object.find(key);
				if (it == m_object.end())
				{
					if (required) fail(std::string("missing \"") + key + "\"");
					return false;
				}
				bool good = it->is_array() && it->size() == N;
				for (std::size_t i = 0; good && i < N; ++i)
				{
					good = (*it)[i].is_number();
				}
				if (!good)
				{
					fail(std::string("\"") + key + "\" must be a list of " + std::to_string(N) + " numbers");
					return false;
				}
				for (std::size_t i = 0; i < N; ++i)
				{
					out[i] = (*it)[i].get<double>();
				}
				return true;
			}

		private:
			const Json& m_object;
			std::string m_where;
			std::vector<std::string>& m_errors;
		};

		bool finiteAndNotNegative(double v) { return std::isfinite(v) && v >= 0.0; }
	}

	const char* partTypeName(PartType type)
	{
		for (const TypeName& entry : kTypeNames)
		{
			if (entry.type == type) return entry.name;
		}
		return "structure";
	}

	std::vector<std::string> validateShip(const Ship& ship)
	{
		std::vector<std::string> errors;
		if (ship.parts.empty())
		{
			errors.push_back("the ship has no parts");
		}
		std::set<std::string> seen;
		for (const Part& part : ship.parts)
		{
			const std::string where = "part \"" + part.id + "\"";
			auto fail = [&](const std::string& message) { errors.push_back(where + ": " + message); };
			auto needNonNegative = [&](double v, const char* what) {
				if (!finiteAndNotNegative(v)) fail(std::string(what) + " must be zero or more");
			};

			if (part.id.empty()) fail("every part needs an id");
			if (!seen.insert(part.id).second) fail("another part already uses this id");
			if (part.stage < 1) fail("stage must be 1 or more");
			needNonNegative(part.dryMass, "dry mass");
			needNonNegative(part.length, "length");
			needNonNegative(part.radius, "radius");
			if (!std::isfinite(part.position.x) || !std::isfinite(part.position.y) || !std::isfinite(part.position.z))
			{
				fail("position must be three ordinary numbers");
			}
			const double q = length(part.orientation);
			if (!std::isfinite(q) || std::abs(q - 1.0) > 1e-6)
			{
				fail("orientation must be a unit quaternion (its four numbers squared must add up to 1)");
			}

			switch (part.type)
			{
			case PartType::Tank:
				needNonNegative(part.propellantMass, "propellant mass");
				break;
			case PartType::Engine:
				if (!(std::isfinite(part.thrust) && part.thrust > 0.0)) fail("thrust must be more than zero");
				if (!(std::isfinite(part.specificImpulse) && part.specificImpulse > 0.0)) fail("specific impulse must be more than zero");
				needNonNegative(part.gimbalRange, "gimbal range");
				needNonNegative(part.gimbalRate, "gimbal rate");
				needNonNegative(part.gimbalDelay, "gimbal delay");
				// Actuators always have limits: an engine that can swivel must have a top speed.
				if (part.gimbalRange > 0.0 && !(part.gimbalRate > 0.0)) fail("an engine with a gimbal range needs a gimbal rate above zero");
				break;
			case PartType::PayloadBay:
				needNonNegative(part.payloadMass, "payload mass");
				break;
			case PartType::FlightComputer:
				// The computer must tick on a whole number of physics steps.
				if (part.loopRateHz < 1 || kDefaultPhysicsRateHz % part.loopRateHz != 0)
				{
					fail("loop rate must divide evenly into the physics rate of " + std::to_string(kDefaultPhysicsRateHz) + " Hz (for example 20, 100 or 400)");
				}
				needNonNegative(part.gainP, "gain P");
				needNonNegative(part.gainD, "gain D");
				break;
			case PartType::Imu:
				needNonNegative(part.sampleRateHz, "sample rate");
				needNonNegative(part.noiseDensity, "noise density");
				needNonNegative(part.biasSigma, "bias");
				needNonNegative(part.biasWalk, "bias walk");
				needNonNegative(part.resolution, "resolution");
				needNonNegative(part.range, "range");
				break;
			case PartType::Structure:
				break;
			}
		}
		return errors;
	}

	ShipLoadResult loadShipFromJson(std::string_view jsonText)
	{
		ShipLoadResult result;
		const Json root = Json::parse(jsonText.begin(), jsonText.end(), nullptr, /*allow_exceptions*/ false);
		if (root.is_discarded() || !root.is_object())
		{
			result.errors.push_back("this is not a readable JSON ship file");
			return result;
		}

		Reader top(root, "ship file", result.errors);
		std::string format;
		int version = 0;
		top.text("format", format, true);
		top.integer("version", version, true);
		if (!result.errors.empty()) return result;
		if (format != kShipFormatName)
		{
			top.fail(std::string("\"format\" must be \"") + kShipFormatName + "\"");
			return result;
		}
		if (version < kOldestReadableShipFormatVersion || version > kShipFormatVersion)
		{
			top.fail("this file is format version " + std::to_string(version) + "; this physics core reads versions "
			         + std::to_string(kOldestReadableShipFormatVersion) + " to " + std::to_string(kShipFormatVersion));
			return result;
		}
		top.text("name", result.ship.name, true);

		const auto partsIt = root.find("parts");
		if (partsIt == root.end() || !partsIt->is_array())
		{
			top.fail("missing the \"parts\" list");
			return result;
		}

		std::size_t index = 0;
		for (const Json& item : *partsIt)
		{
			++index;
			if (!item.is_object())
			{
				result.errors.push_back("part number " + std::to_string(index) + " is not an object");
				continue;
			}
			Part part;
			{
				Reader idReader(item, "part number " + std::to_string(index), result.errors);
				idReader.text("id", part.id, true);
			}
			Reader in(item, "part \"" + part.id + "\"", result.errors);

			std::string typeText;
			if (in.text("type", typeText, true))
			{
				bool known = false;
				for (const TypeName& entry : kTypeNames)
				{
					if (typeText == entry.name)
					{
						part.type = entry.type;
						known = true;
					}
				}
				if (!known)
				{
					in.fail("unknown part type \"" + typeText + "\"");
					continue;
				}
			}
			in.integer("stage", part.stage, true);
			std::array<double, 3> position{};
			if (in.numbers("position_m", position, true))
			{
				part.position = {position[0], position[1], position[2]};
			}
			std::array<double, 4> orientation{};
			if (in.numbers("orientation", orientation, false))
			{
				part.orientation = {orientation[0], orientation[1], orientation[2], orientation[3]};
			}
			in.number("dry_mass_kg", part.dryMass, true);
			in.number("length_m", part.length, true);
			in.number("radius_m", part.radius, true);

			switch (part.type)
			{
			case PartType::Tank:
				in.number("propellant_mass_kg", part.propellantMass, true);
				break;
			case PartType::Engine:
				in.number("thrust_n", part.thrust, true);
				in.number("specific_impulse_s", part.specificImpulse, true);
				in.number("gimbal_range_rad", part.gimbalRange, false);
				in.number("gimbal_rate_rad_per_s", part.gimbalRate, false);
				in.number("gimbal_delay_s", part.gimbalDelay, false);
				break;
			case PartType::PayloadBay:
				in.number("payload_mass_kg", part.payloadMass, true);
				break;
			case PartType::FlightComputer:
				in.integer("loop_rate_hz", part.loopRateHz, false);
				in.number("gain_p", part.gainP, false);   // added in version 2
				in.number("gain_d_s", part.gainD, false); // added in version 2
				break;
			case PartType::Imu: // all added in version 3
				in.number("sample_rate_hz", part.sampleRateHz, false);
				in.number("noise_density_rad_per_s_per_rthz", part.noiseDensity, false);
				in.number("bias_rad_per_s", part.biasSigma, false);
				in.number("bias_walk_rad_per_s_per_rts", part.biasWalk, false);
				in.number("resolution_rad_per_s", part.resolution, false);
				in.number("range_rad_per_s", part.range, false);
				break;
			case PartType::Structure:
				break;
			}
			result.ship.parts.push_back(part);
		}

		if (result.errors.empty())
		{
			result.errors = validateShip(result.ship);
		}
		result.ok = result.errors.empty();
		return result;
	}

	std::string shipToJson(const Ship& ship)
	{
		Json root;
		root["format"] = kShipFormatName;
		root["version"] = kShipFormatVersion;
		root["name"] = ship.name;
		Json parts = Json::array();
		for (const Part& part : ship.parts)
		{
			Json item;
			item["id"] = part.id;
			item["type"] = partTypeName(part.type);
			item["stage"] = part.stage;
			item["position_m"] = {part.position.x, part.position.y, part.position.z};
			item["orientation"] = {part.orientation.w, part.orientation.x, part.orientation.y, part.orientation.z};
			item["dry_mass_kg"] = part.dryMass;
			item["length_m"] = part.length;
			item["radius_m"] = part.radius;
			switch (part.type)
			{
			case PartType::Tank:
				item["propellant_mass_kg"] = part.propellantMass;
				break;
			case PartType::Engine:
				item["thrust_n"] = part.thrust;
				item["specific_impulse_s"] = part.specificImpulse;
				item["gimbal_range_rad"] = part.gimbalRange;
				item["gimbal_rate_rad_per_s"] = part.gimbalRate;
				item["gimbal_delay_s"] = part.gimbalDelay;
				break;
			case PartType::PayloadBay:
				item["payload_mass_kg"] = part.payloadMass;
				break;
			case PartType::FlightComputer:
				item["loop_rate_hz"] = part.loopRateHz;
				item["gain_p"] = part.gainP;
				item["gain_d_s"] = part.gainD;
				break;
			case PartType::Imu:
				item["sample_rate_hz"] = part.sampleRateHz;
				item["noise_density_rad_per_s_per_rthz"] = part.noiseDensity;
				item["bias_rad_per_s"] = part.biasSigma;
				item["bias_walk_rad_per_s_per_rts"] = part.biasWalk;
				item["resolution_rad_per_s"] = part.resolution;
				item["range_rad_per_s"] = part.range;
				break;
			case PartType::Structure:
				break;
			}
			parts.push_back(std::move(item));
		}
		root["parts"] = std::move(parts);
		return root.dump(2) + "\n";
	}
}
