#pragma once

// The adapter: the ONLY place the game converts between its own numbers and the physics core's.
// It converts units and axes and nothing else. No physics happens here.
//
//                   Physics core                      Unreal
//   Length          metres                            centimetres
//   Angles          radians                           degrees
//   Axes            right-handed                      left-handed (X forward, Y right, Z up)
//   Origin          centre of the Earth               the hangar floor centre
//
// Axes: X and Z are shared; Unreal's Y is the core's -Y. That single flip turns one handedness
// into the other.
// Origin: the hangar floor centre sits on the core's Earth surface at
// (0, 0, kEarthEquatorialRadius), so "up" in the hangar is the core's +Z.
//
// See docs/b3-physics-adapter.md.
#include "CoreMinimal.h"

THIRD_PARTY_INCLUDES_START
#include "physics_core/math.h"
THIRD_PARTY_INCLUDES_END

namespace ProjectIPhysics
{
	// Lengths and angles.
	PROJECTIPHYSICS_API double CentimetresToMetres(double Centimetres);
	PROJECTIPHYSICS_API double MetresToCentimetres(double Metres);
	PROJECTIPHYSICS_API double DegreesToRadians(double Degrees);
	PROJECTIPHYSICS_API double RadiansToDegrees(double Radians);

	// Where the Unreal world origin (the hangar floor centre) is in the core's world, metres.
	PROJECTIPHYSICS_API physics_core::Vec3 SiteOriginInCore();

	// A point in the world: Unreal centimetres <-> core metres from the Earth's centre.
	PROJECTIPHYSICS_API physics_core::Vec3 ToCorePosition(const FVector& UnrealPositionCm);
	PROJECTIPHYSICS_API FVector FromCorePosition(const physics_core::Vec3& CorePositionM);

	// Something with a direction and a size in length units (a displacement, a velocity in cm/s,
	// an acceleration in cm/s^2). Scaled and axis-flipped; no origin shift.
	PROJECTIPHYSICS_API physics_core::Vec3 ToCoreVector(const FVector& UnrealVectorCm);
	PROJECTIPHYSICS_API FVector FromCoreVector(const physics_core::Vec3& CoreVectorM);

	// A pure direction (length has no units). Axis-flipped only.
	PROJECTIPHYSICS_API physics_core::Vec3 ToCoreDirection(const FVector& UnrealDirection);
	PROJECTIPHYSICS_API FVector FromCoreDirection(const physics_core::Vec3& CoreDirection);

	// An orientation. Mirroring the Y axis turns Unreal's (X, Y, Z, W) into the core's
	// (W, -X, Y, -Z), so both rotate a converted vector to the same converted result.
	PROJECTIPHYSICS_API physics_core::Quat ToCoreRotation(const FQuat& UnrealRotation);
	PROJECTIPHYSICS_API FQuat FromCoreRotation(const physics_core::Quat& CoreRotation);

	// A ship standing upright at the site. The ship frame has +X out of the nose (ship file
	// format); standing on the pad, the nose points up, the core's +Z at the site. This is the
	// turn from the ship frame into the core's world for an upright ship.
	PROJECTIPHYSICS_API physics_core::Quat ShipUprightInCore();

	// A point given in an upright ship's frame (metres), with the ship's origin at
	// `ShipOriginUnrealCm` in the Unreal world. Returns where that point is in Unreal (cm).
	PROJECTIPHYSICS_API FVector UprightShipPointToUnreal(const physics_core::Vec3& ShipPointM, const FVector& ShipOriginUnrealCm);

	// The Unreal rotation of a part of an upright ship. `PartToShip` is the part's `orientation`
	// from the ship file. The part's own +X (its length axis) comes out pointing where the
	// returned rotation sends Unreal's +X.
	PROJECTIPHYSICS_API FQuat UprightShipPartRotationToUnreal(const physics_core::Quat& PartToShip);
}
