// Automated tests for the adapter (docs/b3-physics-adapter.md, stage 3).
// Run in the editor: Tools > Test Automation, then tick ProjectI > Physics > Adapter.

#include "ProjectIPhysicsAdapter.h"
#include "Misc/AutomationTest.h"

THIRD_PARTY_INCLUDES_START
#include "physics_core/constants.h"
#include "physics_core/rigid_body.h"
THIRD_PARTY_INCLUDES_END

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags AdapterTestFlags =
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	bool NearlyEqual(const physics_core::Vec3& A, const physics_core::Vec3& B, double Tolerance)
	{
		return FMath::Abs(A.x - B.x) <= Tolerance && FMath::Abs(A.y - B.y) <= Tolerance
			&& FMath::Abs(A.z - B.z) <= Tolerance;
	}

	// A few points and directions with no special symmetry, so a wrong sign cannot hide.
	const FVector SamplePoints[] = {
		FVector(0.0, 0.0, 0.0),
		FVector(123.4, -567.8, 910.1),
		FVector(-5000.0, 4999.5, 15000.0),
		FVector(3000.0, 0.0, 92.0),
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProjectIPhysicsAdapterUnitsTest,
	"ProjectI.Physics.Adapter.Units", AdapterTestFlags)
bool FProjectIPhysicsAdapterUnitsTest::RunTest(const FString& Parameters)
{
	using namespace ProjectIPhysics;
	TestEqual(TEXT("100 cm is 1 m"), CentimetresToMetres(100.0), 1.0);
	TestEqual(TEXT("1 m is 100 cm"), MetresToCentimetres(1.0), 100.0);
	TestEqual(TEXT("180 degrees is pi radians"), DegreesToRadians(180.0), UE_DOUBLE_PI, 1e-15);
	TestEqual(TEXT("pi radians is 180 degrees"), RadiansToDegrees(UE_DOUBLE_PI), 180.0, 1e-12);
	TestEqual(TEXT("Angle round trip"), RadiansToDegrees(DegreesToRadians(37.25)), 37.25, 1e-12);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProjectIPhysicsAdapterAxesTest,
	"ProjectI.Physics.Adapter.Axes", AdapterTestFlags)
bool FProjectIPhysicsAdapterAxesTest::RunTest(const FString& Parameters)
{
	using namespace ProjectIPhysics;

	// X and Z are shared, Y flips, and centimetres become metres.
	const physics_core::Vec3 Core = ToCoreVector(FVector(100.0, 200.0, 300.0));
	TestTrue(TEXT("Unreal (100, 200, 300) cm is core (1, -2, 3) m"),
		NearlyEqual(Core, physics_core::Vec3{1.0, -2.0, 3.0}, 1e-12));

	for (const FVector& P : SamplePoints)
	{
		TestTrue(FString::Printf(TEXT("Vector round trip %s"), *P.ToString()),
			FromCoreVector(ToCoreVector(P)).Equals(P, 1e-9));
		TestTrue(FString::Printf(TEXT("Direction round trip %s"), *P.ToString()),
			FromCoreDirection(ToCoreDirection(P)).Equals(P, 1e-9));
	}

	// The flip must turn Unreal's left-handed axes into the core's right-handed ones:
	// in the core, X cross Y must give +Z.
	const physics_core::Vec3 X = ToCoreDirection(FVector::ForwardVector);
	const physics_core::Vec3 Y = ToCoreDirection(FVector::RightVector);
	const physics_core::Vec3 Z = ToCoreDirection(FVector::UpVector);
	const physics_core::Vec3 XCrossY = physics_core::cross(X, Y);
	// Unreal's right (+Y) is the core's -Y, so core X cross core(+Y_unreal) = -Z.
	TestTrue(TEXT("Handedness flips: core X x core(Unreal right) = -core Z"),
		NearlyEqual(XCrossY, physics_core::Vec3{-Z.x, -Z.y, -Z.z}, 1e-15));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProjectIPhysicsAdapterPositionTest,
	"ProjectI.Physics.Adapter.Position", AdapterTestFlags)
bool FProjectIPhysicsAdapterPositionTest::RunTest(const FString& Parameters)
{
	using namespace ProjectIPhysics;

	const physics_core::Vec3 Surface{0.0, 0.0, physics_core::kEarthEquatorialRadius};
	TestTrue(TEXT("Hangar floor centre is on the core's Earth surface"),
		NearlyEqual(ToCorePosition(FVector::ZeroVector), Surface, 0.0));

	const physics_core::Vec3 Roof = ToCorePosition(FVector(0.0, 0.0, 15000.0));
	TestEqual(TEXT("150 m up in the hangar is 150 m further from the Earth's centre"),
		Roof.z - physics_core::kEarthEquatorialRadius, 150.0, 1e-6);

	// Positions sit 6378 km from the core's origin, so allow for double-precision rounding
	// at that distance (about a nanometre); 1e-6 cm is far below anything visible.
	for (const FVector& P : SamplePoints)
	{
		TestTrue(FString::Printf(TEXT("Position round trip %s"), *P.ToString()),
			FromCorePosition(ToCorePosition(P)).Equals(P, 1e-6));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProjectIPhysicsAdapterGravityTest,
	"ProjectI.Physics.Adapter.GravityPointsDown", AdapterTestFlags)
bool FProjectIPhysicsAdapterGravityTest::RunTest(const FString& Parameters)
{
	using namespace ProjectIPhysics;

	// Ask the core for gravity at the hangar floor and bring it back into Unreal.
	const physics_core::Vec3 CoreGravity = physics_core::gravityAcceleration(
		ToCorePosition(FVector::ZeroVector), physics_core::kEarthGravitationalParameter);
	const FVector UnrealGravity = FromCoreVector(CoreGravity); // cm/s^2

	TestEqual(TEXT("No sideways pull (X)"), UnrealGravity.X, 0.0, 1e-9);
	TestEqual(TEXT("No sideways pull (Y)"), UnrealGravity.Y, 0.0, 1e-9);
	TestTrue(TEXT("Gravity points down in the hangar"), UnrealGravity.Z < 0.0);

	// GM / R^2 from the core's cited constants: about 979.8 cm/s^2 (9.798 m/s^2), the figure in
	// the physics core roadmap's step 2 notes.
	const double R = physics_core::kEarthEquatorialRadius;
	const double ExpectedCm = physics_core::kEarthGravitationalParameter / (R * R) * 100.0;
	TestEqual(TEXT("Strength matches GM / R^2"), -UnrealGravity.Z, ExpectedCm, 1e-9);
	TestEqual(TEXT("About 979.8 cm/s^2"), -UnrealGravity.Z, 979.8, 0.1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProjectIPhysicsAdapterRotationTest,
	"ProjectI.Physics.Adapter.Rotation", AdapterTestFlags)
bool FProjectIPhysicsAdapterRotationTest::RunTest(const FString& Parameters)
{
	using namespace ProjectIPhysics;

	const FQuat Rotations[] = {
		FQuat::Identity,
		FRotator(30.0, 0.0, 0.0).Quaternion(),
		FRotator(0.0, 45.0, 0.0).Quaternion(),
		FRotator(0.0, 0.0, -60.0).Quaternion(),
		FRotator(12.5, -73.0, 141.0).Quaternion(),
	};

	for (const FQuat& Q : Rotations)
	{
		const physics_core::Quat CoreQ = ToCoreRotation(Q);

		// Turning a vector in Unreal, then converting, must match converting, then turning in the core.
		for (const FVector& V : SamplePoints)
		{
			const physics_core::Vec3 TurnedThenConverted = ToCoreDirection(Q.RotateVector(V));
			const physics_core::Vec3 ConvertedThenTurned = physics_core::rotate(CoreQ, ToCoreDirection(V));
			TestTrue(FString::Printf(TEXT("Same turn in both worlds: %s on %s"), *Q.Rotator().ToString(), *V.ToString()),
				NearlyEqual(TurnedThenConverted, ConvertedThenTurned, 1e-9));
		}

		const FQuat Back = FromCoreRotation(CoreQ);
		TestTrue(FString::Printf(TEXT("Rotation round trip %s"), *Q.Rotator().ToString()),
			Back.Equals(Q, 1e-12));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProjectIPhysicsAdapterUprightShipTest,
	"ProjectI.Physics.Adapter.UprightShip", AdapterTestFlags)
bool FProjectIPhysicsAdapterUprightShipTest::RunTest(const FString& Parameters)
{
	using namespace ProjectIPhysics;

	// The ship's base sits on top of the build pad, 0.5 m above the floor at the hangar centre.
	const FVector PadTop(0.0, 0.0, 50.0);

	TestTrue(TEXT("The ship's origin is where it is put"),
		UprightShipPointToUnreal({0.0, 0.0, 0.0}, PadTop).Equals(PadTop, 1e-6));
	TestTrue(TEXT("10 m along the ship's +X (towards the nose) is 10 m straight up"),
		UprightShipPointToUnreal({10.0, 0.0, 0.0}, PadTop).Equals(FVector(0.0, 0.0, 1050.0), 1e-6));
	TestTrue(TEXT("The top of the 36.5 m example ship is 36.5 m above the pad"),
		UprightShipPointToUnreal({36.5, 0.0, 0.0}, PadTop).Equals(FVector(0.0, 0.0, 3700.0), 1e-6));

	// Sideways stays sideways and keeps its length (a turn, not a stretch).
	const FVector Side = UprightShipPointToUnreal({0.0, 3.0, 0.0}, PadTop) - PadTop;
	TestEqual(TEXT("A sideways offset stays level"), Side.Z, 0.0, 1e-6);
	TestEqual(TEXT("A sideways offset keeps its length"), Side.Size(), 300.0, 1e-6);

	// A part that is not turned in the ship has its length axis (+X) pointing straight up.
	const FQuat PartRotation = UprightShipPartRotationToUnreal(physics_core::Quat{});
	TestTrue(TEXT("An unturned part's length axis points up in Unreal"),
		PartRotation.RotateVector(FVector::ForwardVector).Equals(FVector::UpVector, 1e-9));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
