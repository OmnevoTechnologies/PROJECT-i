#pragma once

// Small 3D maths types used throughout the physics core. Double precision, SI units.
#include <cmath>

namespace physics_core
{
	struct Vec3
	{
		double x = 0.0;
		double y = 0.0;
		double z = 0.0;
	};

	constexpr Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
	constexpr Vec3 operator-(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
	constexpr Vec3 operator-(Vec3 a) { return {-a.x, -a.y, -a.z}; }
	constexpr Vec3 operator*(Vec3 a, double s) { return {a.x * s, a.y * s, a.z * s}; }
	constexpr Vec3 operator*(double s, Vec3 a) { return a * s; }
	constexpr Vec3 operator/(Vec3 a, double s) { return {a.x / s, a.y / s, a.z / s}; }

	constexpr double dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
	constexpr Vec3 cross(Vec3 a, Vec3 b)
	{
		return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
	}
	inline double length(Vec3 a) { return std::sqrt(dot(a, a)); }

	// Orientation as a unit quaternion (w + xi + yj + zk). It rotates directions from the ship's
	// own frame ("body frame") into the world frame.
	struct Quat
	{
		double w = 1.0;
		double x = 0.0;
		double y = 0.0;
		double z = 0.0;
	};

	constexpr Quat operator+(Quat a, Quat b) { return {a.w + b.w, a.x + b.x, a.y + b.y, a.z + b.z}; }
	constexpr Quat operator*(Quat a, double s) { return {a.w * s, a.x * s, a.y * s, a.z * s}; }
	constexpr Quat operator*(Quat a, Quat b)
	{
		return {a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z,
		        a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
		        a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
		        a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w};
	}

	inline double length(Quat q) { return std::sqrt(q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z); }
	inline Quat normalized(Quat q)
	{
		const double n = length(q);
		return {q.w / n, q.x / n, q.y / n, q.z / n};
	}

	// Rotation of `angleRadians` about `axis` (which must have length 1).
	inline Quat quatFromAxisAngle(Vec3 axis, double angleRadians)
	{
		const double s = std::sin(0.5 * angleRadians);
		return {std::cos(0.5 * angleRadians), axis.x * s, axis.y * s, axis.z * s};
	}

	// Turn a body-frame direction into a world-frame direction.
	constexpr Vec3 rotate(Quat q, Vec3 v)
	{
		const Vec3 u{q.x, q.y, q.z};
		const Vec3 t = 2.0 * cross(u, v);
		return v + q.w * t + cross(u, t);
	}

	// Turn a world-frame direction into a body-frame direction.
	constexpr Vec3 rotateInverse(Quat q, Vec3 v) { return rotate(Quat{q.w, -q.x, -q.y, -q.z}, v); }

	// A 3x3 matrix, used for the moment-of-inertia tensor. m[row][column].
	struct Mat3
	{
		double m[3][3] = {{0.0, 0.0, 0.0}, {0.0, 0.0, 0.0}, {0.0, 0.0, 0.0}};
	};
}
