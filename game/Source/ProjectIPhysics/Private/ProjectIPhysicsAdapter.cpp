#include "ProjectIPhysicsAdapter.h"

THIRD_PARTY_INCLUDES_START
#include "physics_core/constants.h"
THIRD_PARTY_INCLUDES_END

namespace ProjectIPhysics
{
	namespace
	{
		// Definitions, not measurements: 1 m = 100 cm; 180 degrees = pi radians.
		constexpr double CentimetresPerMetre = 100.0;
		constexpr double DegreesPerRadian = 180.0 / UE_DOUBLE_PI;
	}

	double CentimetresToMetres(double Centimetres) { return Centimetres / CentimetresPerMetre; }
	double MetresToCentimetres(double Metres) { return Metres * CentimetresPerMetre; }
	double DegreesToRadians(double Degrees) { return Degrees / DegreesPerRadian; }
	double RadiansToDegrees(double Radians) { return Radians * DegreesPerRadian; }

	physics_core::Vec3 SiteOriginInCore()
	{
		// The radius figure comes from the core (cited there); the game never repeats it.
		return {0.0, 0.0, physics_core::kEarthEquatorialRadius};
	}

	physics_core::Vec3 ToCoreDirection(const FVector& UnrealDirection)
	{
		return {UnrealDirection.X, -UnrealDirection.Y, UnrealDirection.Z};
	}

	FVector FromCoreDirection(const physics_core::Vec3& CoreDirection)
	{
		return FVector(CoreDirection.x, -CoreDirection.y, CoreDirection.z);
	}

	physics_core::Vec3 ToCoreVector(const FVector& UnrealVectorCm)
	{
		return ToCoreDirection(UnrealVectorCm) / CentimetresPerMetre;
	}

	FVector FromCoreVector(const physics_core::Vec3& CoreVectorM)
	{
		return FromCoreDirection(CoreVectorM) * CentimetresPerMetre;
	}

	physics_core::Vec3 ToCorePosition(const FVector& UnrealPositionCm)
	{
		return SiteOriginInCore() + ToCoreVector(UnrealPositionCm);
	}

	FVector FromCorePosition(const physics_core::Vec3& CorePositionM)
	{
		return FromCoreVector(CorePositionM - SiteOriginInCore());
	}

	physics_core::Quat ToCoreRotation(const FQuat& UnrealRotation)
	{
		return {UnrealRotation.W, -UnrealRotation.X, UnrealRotation.Y, -UnrealRotation.Z};
	}

	FQuat FromCoreRotation(const physics_core::Quat& CoreRotation)
	{
		return FQuat(-CoreRotation.x, CoreRotation.y, -CoreRotation.z, CoreRotation.w);
	}

	physics_core::Quat ShipUprightInCore()
	{
		// A quarter turn about the core's Y axis takes the ship's +X (nose) to the core's +Z (up).
		return physics_core::quatFromAxisAngle({0.0, 1.0, 0.0}, -0.5 * UE_DOUBLE_PI);
	}

	FVector UprightShipPointToUnreal(const physics_core::Vec3& ShipPointM, const FVector& ShipOriginUnrealCm)
	{
		const physics_core::Vec3 InCore =
			ToCorePosition(ShipOriginUnrealCm) + physics_core::rotate(ShipUprightInCore(), ShipPointM);
		return FromCorePosition(InCore);
	}

	FQuat UprightShipPartRotationToUnreal(const physics_core::Quat& PartToShip)
	{
		return FromCoreRotation(ShipUprightInCore() * PartToShip);
	}
}
