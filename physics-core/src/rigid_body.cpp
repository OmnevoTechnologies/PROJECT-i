#include "physics_core/rigid_body.h"

#include "physics_core/constants.h"

#include <algorithm>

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

		struct StepInputs
		{
			double thrust = 0.0;   // N along body +X
			double massFlow = 0.0; // kg/s of propellant leaving
			ExternalLoads loads;
		};

		Derivative evaluate(const SimulationConfig& config, const RigidBodyState& s, const StepInputs& in)
		{
			const double mass = config.mass.dryMass + s.propellantMass;
			const Vec3 thrustWorld = rotate(s.orientation, Vec3{in.thrust, 0.0, 0.0});

			Derivative d;
			d.velocity = s.velocity;
			d.acceleration = gravityAcceleration(s.position, config.gravitationalParameter)
			                 + (thrustWorld + in.loads.force) / mass;

			// Orientation changes with spin: dq/dt = 1/2 * q * (0, spin).
			const Vec3 w = s.angularVelocity;
			d.orientationRate = (s.orientation * Quat{0.0, w.x, w.y, w.z}) * 0.5;

			// Euler's equations for a spinning body: I * dw/dt = torque - w x (I * w).
			const Vec3 inertia = config.mass.principalInertia;
			const Vec3 angularMomentum{inertia.x * w.x, inertia.y * w.y, inertia.z * w.z};
			const Vec3 net = in.loads.torque - cross(w, angularMomentum);
			d.angularAcceleration = {net.x / inertia.x, net.y / inertia.y, net.z / inertia.z};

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
		: m_config(config), m_state(initialState)
	{
		m_state.orientation = normalized(m_state.orientation);
	}

	void Simulation::step(double throttle, const ExternalLoads& loads)
	{
		const double dt = m_config.timeStep;

		StepInputs in;
		in.loads = loads;
		in.thrust = std::clamp(throttle, 0.0, 1.0) * m_config.engine.maxThrust;
		// Propellant use follows from thrust: mass flow = thrust / (Isp x g0).
		in.massFlow = in.thrust / (m_config.engine.specificImpulse * kStandardGravity);

		// If the tanks would run dry part-way through this step, deliver only the push the
		// remaining propellant can give, spread over the step. Total impulse stays exact.
		const double wanted = in.massFlow * dt;
		if (wanted > m_state.propellantMass)
		{
			const double fraction = wanted > 0.0 ? m_state.propellantMass / wanted : 0.0;
			in.thrust *= fraction;
			in.massFlow *= fraction;
		}
		m_lastThrust = in.thrust;

		// Classic fourth-order Runge-Kutta: sample the rates four times across the step and
		// blend them. Far more accurate than a single sample, and stable at 400 Hz.
		const Derivative k1 = evaluate(m_config, m_state, in);
		const Derivative k2 = evaluate(m_config, advanced(m_state, k1, 0.5 * dt), in);
		const Derivative k3 = evaluate(m_config, advanced(m_state, k2, 0.5 * dt), in);
		const Derivative k4 = evaluate(m_config, advanced(m_state, k3, dt), in);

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
