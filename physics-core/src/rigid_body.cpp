#include "physics_core/rigid_body.h"

#include "physics_core/constants.h"

#include <algorithm>
#include <cmath>

namespace physics_core
{
	namespace
	{
		// Rate of change of every state variable.
		struct Derivative
		{
			Vec3 velocity;
			Vec3 acceleration;
			Quat orientationRate;
			Vec3 angularAcceleration;
			double propellantRate = 0.0;
		};

		// Everything held constant across one time step.
		struct StepInputs
		{
			double dryMass = 0.0;    // kg, everything except the firing stage's propellant
			Vec3 thrustForce;        // N, body frame, all engines together
			Vec3 thrustTorque;       // N m, body frame, about the centre of mass
			double massFlow = 0.0;   // kg/s of propellant leaving
			Mat3 inertia;            // kg m^2
			Mat3 inertiaInverse;
			bool canRotate = true;
			ExternalLoads loads;
			double gravitationalParameter = 0.0;
		};

		Derivative evaluate(const RigidBodyState& s, const StepInputs& in)
		{
			const double mass = in.dryMass + s.propellantMass;
			const Vec3 thrustWorld = rotate(s.orientation, in.thrustForce);

			Derivative d;
			d.velocity = s.velocity;
			d.acceleration = gravityAcceleration(s.position, in.gravitationalParameter)
			                 + (thrustWorld + in.loads.force) / mass;

			// Orientation changes with spin: dq/dt = 1/2 * q * (0, spin).
			const Vec3 w = s.angularVelocity;
			d.orientationRate = (s.orientation * Quat{0.0, w.x, w.y, w.z}) * 0.5;

			// Euler's equations for a spinning body: I * dw/dt = torque - w x (I * w).
			if (in.canRotate)
			{
				const Vec3 net = in.thrustTorque + in.loads.torque - cross(w, in.inertia * w);
				d.angularAcceleration = in.inertiaInverse * net;
			}

			d.propellantRate = -in.massFlow;
			return d;
		}

		RigidBodyState advanced(const RigidBodyState& s, const Derivative& d, double dt)
		{
			RigidBodyState r;
			r.position = s.position + d.velocity * dt;
			r.velocity = s.velocity + d.acceleration * dt;
			r.orientation = s.orientation + d.orientationRate * dt;
			r.angularVelocity = s.angularVelocity + d.angularAcceleration * dt;
			r.propellantMass = s.propellantMass + d.propellantRate * dt;
			return r;
		}
	}

	ExternalLoads forceAtBodyPoint(Vec3 forceBody, Vec3 pointBody, Quat orientation)
	{
		return {rotate(orientation, forceBody), cross(pointBody, forceBody)};
	}

	Vec3 gravityAcceleration(Vec3 position, double gravitationalParameter)
	{
		if (gravitationalParameter == 0.0)
		{
			return {};
		}
		const double r = length(position);
		return position * (-gravitationalParameter / (r * r * r));
	}

	Simulation::Simulation(const SimulationConfig& config, const RigidBodyState& initialState)
		: m_config(config), m_dryMass(config.mass.dryMass), m_fullPropellant(initialState.propellantMass), m_state(initialState)
	{
		m_state.orientation = normalized(m_state.orientation);
		// One fixed engine at the centre of mass, pushing along body +X.
		m_engines.push_back({Vec3{}, Quat{}, config.engine.maxThrust, config.engine.specificImpulse,
		                     GimbalActuator(GimbalLimits{}, config.timeStep)});
	}

	Simulation::Simulation(const Ship& ship, const ShipSimulationConfig& config, const RigidBodyState& initialState)
		: m_fromShip(true), m_ship(ship), m_firingStage(config.firingStage), m_state(initialState)
	{
		m_config.timeStep = config.timeStep;
		m_config.gravitationalParameter = config.gravitationalParameter;
		m_state.orientation = normalized(m_state.orientation);

		const double full = computeFlightMassSummary(m_ship, m_firingStage, 1.0).mass;
		m_dryMass = computeFlightMassSummary(m_ship, m_firingStage, 0.0).mass;
		m_fullPropellant = full - m_dryMass;
		m_state.propellantMass = m_fullPropellant;

		for (const Part& part : m_ship.parts)
		{
			if (part.type == PartType::Engine && part.stage == m_firingStage)
			{
				m_engines.push_back({part.position, normalized(part.orientation), part.thrust, part.specificImpulse,
				                     GimbalActuator(GimbalLimits{part.gimbalRange, part.gimbalRate, part.gimbalDelay}, config.timeStep)});
			}
		}
	}

	MassSummary Simulation::massSummary() const
	{
		if (m_fromShip)
		{
			const double fraction = m_fullPropellant > 0.0 ? m_state.propellantMass / m_fullPropellant : 0.0;
			return computeFlightMassSummary(m_ship, m_firingStage, fraction);
		}
		MassSummary summary;
		summary.mass = totalMass();
		summary.inertia.m[0][0] = m_config.mass.principalInertia.x;
		summary.inertia.m[1][1] = m_config.mass.principalInertia.y;
		summary.inertia.m[2][2] = m_config.mass.principalInertia.z;
		return summary;
	}

	void Simulation::step(double throttle, const ExternalLoads& loads)
	{
		step(ControlInput{throttle, 0.0, 0.0}, loads);
	}

	void Simulation::step(const ControlInput& input, const ExternalLoads& loads)
	{
		const double dt = m_config.timeStep;
		const double throttle = std::clamp(input.throttle, 0.0, 1.0);

		// Mass properties as they are at the start of this step.
		const MassSummary mass = massSummary();

		StepInputs in;
		in.dryMass = m_dryMass;
		in.loads = loads;
		in.gravitationalParameter = m_config.gravitationalParameter;
		in.inertia = mass.inertia;
		// A ship with no size (every part a point on one line) cannot be turned.
		const double det = determinant(mass.inertia);
		in.canRotate = std::isfinite(det) && det > 0.0;
		if (in.canRotate)
		{
			in.inertiaInverse = inverse(mass.inertia);
		}

		// Each engine: move its nozzle (within its limits), then push at its own position.
		for (EngineUnit& engine : m_engines)
		{
			engine.actuator.update(input.gimbalY, input.gimbalZ);
			const double thrust = throttle * engine.maxThrust;
			if (thrust <= 0.0) continue;
			const Vec3 force = rotate(engine.orientation, engine.actuator.thrustDirection()) * thrust;
			in.thrustForce = in.thrustForce + force;
			// Torque = lever arm x force. The lever arm runs from the centre of mass to the engine.
			in.thrustTorque = in.thrustTorque + cross(engine.position - mass.centreOfMass, force);
			// Propellant use follows from thrust: mass flow = thrust / (Isp x g0).
			in.massFlow += thrust / (engine.specificImpulse * kStandardGravity);
		}

		// If the tanks would run dry part-way through this step, deliver only the push the
		// remaining propellant can give, spread over the step. Total impulse stays exact.
		const double wanted = in.massFlow * dt;
		if (wanted > m_state.propellantMass)
		{
			const double fraction = wanted > 0.0 ? m_state.propellantMass / wanted : 0.0;
			in.thrustForce = in.thrustForce * fraction;
			in.thrustTorque = in.thrustTorque * fraction;
			in.massFlow *= fraction;
		}
		m_lastThrust = length(in.thrustForce);

		// Classic fourth-order Runge-Kutta: sample the rates four times across the step and
		// blend them. Far more accurate than a single sample, and stable at 400 Hz.
		const Derivative k1 = evaluate(m_state, in);
		const Derivative k2 = evaluate(advanced(m_state, k1, 0.5 * dt), in);
		const Derivative k3 = evaluate(advanced(m_state, k2, 0.5 * dt), in);
		const Derivative k4 = evaluate(advanced(m_state, k3, dt), in);

		Derivative blend;
		blend.velocity = (k1.velocity + 2.0 * k2.velocity + 2.0 * k3.velocity + k4.velocity) / 6.0;
		blend.acceleration = (k1.acceleration + 2.0 * k2.acceleration + 2.0 * k3.acceleration + k4.acceleration) / 6.0;
		blend.orientationRate = (k1.orientationRate + k2.orientationRate * 2.0 + k3.orientationRate * 2.0 + k4.orientationRate) * (1.0 / 6.0);
		blend.angularAcceleration = (k1.angularAcceleration + 2.0 * k2.angularAcceleration + 2.0 * k3.angularAcceleration + k4.angularAcceleration) / 6.0;
		blend.propellantRate = -in.massFlow;

		m_state = advanced(m_state, blend, dt);
		m_state.orientation = normalized(m_state.orientation);
		m_state.propellantMass = std::max(m_state.propellantMass, 0.0);
		++m_stepCount;
	}
}
