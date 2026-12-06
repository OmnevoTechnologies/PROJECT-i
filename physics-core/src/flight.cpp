#include "physics_core/flight.h"

#include "physics_core/ship_stats.h"
#include "physics_core/version.h"

#include <algorithm>
#include <cmath>

namespace physics_core
{
	Flight::Flight(const Ship& ship, const ShipSimulationConfig& config, const RigidBodyState& initialState)
		: m_simulation(ship, config, initialState), m_ship(ship), m_config(config)
	{
		m_command.targetOrientation = m_simulation.state().orientation;

		// Where the firing stage's engines sit relative to the centre of mass (thrust-weighted).
		double thrust = 0.0;
		double weightedX = 0.0;
		for (const Part& part : ship.parts)
		{
			if (part.type == PartType::Engine && part.stage == config.firingStage)
			{
				thrust += part.thrust;
				weightedX += part.thrust * part.position.x;
			}
		}
		const double leverArmX = thrust > 0.0
			? weightedX / thrust - m_simulation.massSummary().centreOfMass.x
			: -1.0;

		for (const Part& part : ship.parts)
		{
			if (part.type == PartType::FlightComputer && part.stage >= config.firingStage)
			{
				FlightComputerSettings settings;
				settings.loopRateHz = part.loopRateHz;
				settings.gainP = part.gainP;
				settings.gainD = part.gainD;
				m_computer.emplace(settings, config.timeStep, m_simulation.state().orientation, leverArmX);
				break; // the first flight computer is in charge
			}
		}

		for (const Part& part : ship.parts)
		{
			if (part.type == PartType::Imu && part.stage >= config.firingStage)
			{
				ImuSettings settings;
				settings.sampleRateHz = part.sampleRateHz;
				settings.noiseDensity = part.noiseDensity;
				settings.biasSigma = part.biasSigma;
				settings.biasWalk = part.biasWalk;
				settings.resolution = part.resolution;
				settings.range = part.range;
				m_imu.emplace(settings, config.timeStep, config.seed);
				break; // the first gyro is the one the computer listens to
			}
		}

		// Telemetry: one stream per subsystem this ship actually has.
		const double physicsRate = 1.0 / config.timeStep;
		m_stepsPerPacket = std::max(1, static_cast<int>(std::llround(physicsRate / std::max(1, config.telemetryRateHz))));

		m_bus.addStream({stream::kVehicle, "vehicle", {
			{"position_x", "m"}, {"position_y", "m"}, {"position_z", "m"},
			{"velocity_x", "m/s"}, {"velocity_y", "m/s"}, {"velocity_z", "m/s"},
			{"orientation_w", ""}, {"orientation_x", ""}, {"orientation_y", ""}, {"orientation_z", ""},
			{"turn_rate_x", "rad/s"}, {"turn_rate_y", "rad/s"}, {"turn_rate_z", "rad/s"},
			{"mass", "kg"}, {"propellant", "kg"},
			{"distance_from_centre", "m"}, {"speed", "m/s"}, {"turn_rate", "rad/s"},
			{"tilt_from_vertical", "rad"}}});

		TelemetryStream engines{stream::kEngines, "engines", {{"thrust", "N"}}};
		for (std::size_t i = 0; i < m_simulation.engineCount(); ++i)
		{
			const std::string prefix = "engine_" + std::to_string(i + 1);
			engines.channels.push_back({prefix + "_gimbal_y", "rad"});
			engines.channels.push_back({prefix + "_gimbal_z", "rad"});
		}
		m_bus.addStream(engines);

		if (m_imu)
		{
			m_bus.addStream({stream::kImu, "imu", {
				{"turn_rate_x", "rad/s"}, {"turn_rate_y", "rad/s"}, {"turn_rate_z", "rad/s"}}});
		}
		if (m_computer)
		{
			m_bus.addStream({stream::kFlightComputer, "flight_computer", {
				{"believed_orientation_w", ""}, {"believed_orientation_x", ""},
				{"believed_orientation_y", ""}, {"believed_orientation_z", ""},
				{"error_x", "rad"}, {"error_y", "rad"}, {"error_z", "rad"},
				{"command_throttle", ""}, {"command_gimbal_y", "rad"}, {"command_gimbal_z", "rad"}}});
		}
		m_bus.addStream({stream::kGuidance, "guidance", {
			{"phase", ""}, {"throttle", ""}, {"pitch", "rad"}}});
		m_bus.addStream({stream::kEnvironment, "environment", {
			{"gust_force_x", "N"}, {"gust_force_y", "N"}, {"gust_force_z", "N"}}});

		publishTelemetry(); // the state on the pad, at time zero
	}

	void Flight::publishTelemetry()
	{
		const double time = m_simulation.time();
		const RigidBodyState& s = m_simulation.state();
		const double distance = length(s.position);
		const Vec3 nose = rotate(s.orientation, {1.0, 0.0, 0.0});
		// Lean of the nose away from "straight up" (directly away from the planet's centre).
		const double tilt = distance > 0.0 ? std::acos(std::clamp(dot(nose, s.position) / distance, -1.0, 1.0)) : 0.0;

		m_bus.publish(stream::kVehicle, time, {
			s.position.x, s.position.y, s.position.z,
			s.velocity.x, s.velocity.y, s.velocity.z,
			s.orientation.w, s.orientation.x, s.orientation.y, s.orientation.z,
			s.angularVelocity.x, s.angularVelocity.y, s.angularVelocity.z,
			m_simulation.totalMass(), s.propellantMass,
			distance, length(s.velocity), length(s.angularVelocity), tilt});

		std::vector<double> engines{m_simulation.lastThrust()};
		for (std::size_t i = 0; i < m_simulation.engineCount(); ++i)
		{
			engines.push_back(m_simulation.gimbal(i).angleY());
			engines.push_back(m_simulation.gimbal(i).angleZ());
		}
		m_bus.publish(stream::kEngines, time, engines);

		if (m_imu)
		{
			const Vec3 r = m_imu->lastReading().angularVelocity;
			m_bus.publish(stream::kImu, time, {r.x, r.y, r.z});
		}
		if (m_computer)
		{
			const Quat q = m_computer->estimatedOrientation();
			const Vec3 e = m_computer->attitudeError();
			m_bus.publish(stream::kFlightComputer, time, {
				q.w, q.x, q.y, q.z, e.x, e.y, e.z,
				m_lastControl.throttle, m_lastControl.gimbalY, m_lastControl.gimbalZ});
		}
		// The plan's request for the step that has just been flown, so it lines up with the thrust
		// and lean published alongside it.
		const GuidanceTarget target = m_guidance ? m_lastPlanTarget : GuidanceTarget{};
		m_bus.publish(stream::kGuidance, time, {
			static_cast<double>(target.phaseIndex), m_guidance ? target.throttle : m_command.throttle, target.pitch});
		m_bus.publish(stream::kEnvironment, time, {m_lastGustForce.x, m_lastGustForce.y, m_lastGustForce.z});

		if (m_recording)
		{
			m_recording->packets.insert(m_recording->packets.end(), m_bus.fresh().begin(), m_bus.fresh().end());
		}
	}

	void Flight::startRecording()
	{
		FlightRecording recording;
		recording.coreVersion = version();
		recording.ship = m_ship;
		recording.timeStep = m_config.timeStep;
		recording.telemetryRateHz = m_config.telemetryRateHz;
		recording.seed = m_config.seed;
		recording.gravitationalParameter = m_config.gravitationalParameter;
		recording.firingStage = m_config.firingStage;
		recording.streams = m_bus.streams();
		if (m_guidance)
		{
			recording.plan = m_guidance->plan();
			recording.hasPlan = true;
		}
		// Begin with the latest packet of every stream, so the recording starts with a full picture.
		for (const TelemetryStream& stream : m_bus.streams())
		{
			if (const TelemetryPacket* packet = m_bus.latest(stream.id)) recording.packets.push_back(*packet);
		}
		m_recording = std::move(recording);
	}

	void Flight::setCommand(const FlightCommand& command)
	{
		if (m_guidance)
		{
			return; // a plan is flying the ship
		}
		m_command = command;
		if (m_computer)
		{
			m_computer->setCommand(command);
		}
	}

	void Flight::setPlan(const FlightPlan& plan, Vec3 downrange)
	{
		const Vec3 position = m_simulation.state().position;
		const double distance = length(position);
		// Straight up is directly away from the centre of the planet. In empty space with no
		// planet, use the way the nose is pointing.
		const Vec3 up = distance > 0.0 ? position / distance : rotate(m_simulation.state().orientation, {1.0, 0.0, 0.0});
		m_guidance.emplace(plan, m_simulation.state().orientation, up, downrange);
		m_planStartTime = m_simulation.time();
		if (m_recording)
		{
			m_recording->plan = plan;
			m_recording->hasPlan = true;
		}
	}

	GuidanceTarget Flight::planTarget() const
	{
		return m_guidance ? m_guidance->targetAt(m_simulation.time() - m_planStartTime) : GuidanceTarget{};
	}

	void Flight::step(const ExternalLoads& loads)
	{
		m_bus.clearFresh();
		if (m_guidance)
		{
			// Guidance turns the plan and the clock into this step's command.
			m_lastPlanTarget = m_guidance->targetAt(m_simulation.time() - m_planStartTime);
			m_command = m_guidance->commandAt(m_simulation.time() - m_planStartTime);
			if (m_computer)
			{
				m_computer->setCommand(m_command);
			}
		}

		if (m_computer)
		{
			// The computer sees only the sensor's report of the state.
			// With no gyro fitted, it is told the ship is not turning at all.
			const ImuReading reading = m_imu ? m_imu->read(m_simulation.state()) : ImuReading{};
			m_lastControl = m_computer->update(reading);
		}
		else
		{
			m_lastControl = ControlInput{m_command.throttle, 0.0, 0.0};
		}
		// Gusts: each pushes at its own point on the ship, so it has a lever arm about the centre
		// of mass and twists the ship as well as shoving it.
		ExternalLoads total = loads;
		m_lastGustForce = {};
		if (!m_gusts.empty())
		{
			const double time = m_simulation.time();
			const Quat orientation = m_simulation.state().orientation;
			const Vec3 centreOfMass = m_simulation.massSummary().centreOfMass;
			for (const Gust& gust : m_gusts)
			{
				const Vec3 force = gustForce(gust, time);
				m_lastGustForce = m_lastGustForce + force;
				total.force = total.force + force;
				total.torque = total.torque + cross(gust.point - centreOfMass, rotateInverse(orientation, force));
			}
		}
		m_simulation.step(m_lastControl, total);

		if (m_simulation.stepCount() % m_stepsPerPacket == 0)
		{
			publishTelemetry();
		}
	}
}
