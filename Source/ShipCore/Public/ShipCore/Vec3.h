#pragma once

#include <cmath>

namespace shipcore
{
	// Plain 3D vector in SI units (metres, newtons, ...). Ship space: +Z is "up" along the ship's long axis.
	struct Vec3
	{
		double x = 0.0;
		double y = 0.0;
		double z = 0.0;

		constexpr Vec3() = default;
		constexpr Vec3(double inX, double inY, double inZ) : x(inX), y(inY), z(inZ) {}

		constexpr Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
		constexpr Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
		constexpr Vec3 operator*(double s) const { return {x * s, y * s, z * s}; }
		constexpr Vec3 operator/(double s) const { return {x / s, y / s, z / s}; }
		Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }

		double length() const { return std::sqrt(x * x + y * y + z * z); }
		Vec3 normalized() const
		{
			const double len = length();
			return len > 0.0 ? *this / len : Vec3{};
		}
	};

	inline constexpr double dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
	inline constexpr Vec3 cross(const Vec3& a, const Vec3& b)
	{
		return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
	}
}
