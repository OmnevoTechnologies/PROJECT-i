// Automated tests for the ship drawn on the pad (docs/b4-ship-designer.md, stage 2).
// Run in the editor: Tools > Session Frontend > Automation, tick ProjectI > Designer.

#include "ProjectIShipOnPad.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags ShipOnPadTestFlags =
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
}

// The built-in test design is the physics core's example ship: same parts, stages and places.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProjectIShipOnPadTestDesignTest,
	"ProjectI.Designer.ShipOnPad.TestDesignIsCoreExample", ShipOnPadTestFlags)
bool FProjectIShipOnPadTestDesignTest::RunTest(const FString& Parameters)
{
	TArray<FString> Errors;
	FProjectIPartsCatalogue Catalogue;
	FProjectIShipDesign Design;
	TestTrue(TEXT("catalogue loads"), Catalogue.LoadFromFile(FProjectIPartsCatalogue::DefaultPath(), Errors));
	TestTrue(TEXT("test design builds"), ProjectIDesigner::BuildTestDesign(Catalogue, Design, Errors));
	for (const FString& Error : Errors)
	{
		AddError(Error);
	}

	const FString ExamplePath = FPaths::ConvertRelativePathToFull(FPaths::Combine(
		FPaths::ProjectDir(), TEXT(".."), TEXT("physics-core"), TEXT("examples"), TEXT("two-stage-test-ship.json")));
	FString ExampleText;
	if (!TestTrue(TEXT("example ship file reads"), FFileHelper::LoadFileToString(ExampleText, *ExamplePath)))
	{
		return false;
	}
	const physics_core::ShipLoadResult Example = physics_core::loadShipFromJson(ProjectIDesigner::ToCoreText(ExampleText));
	if (!TestTrue(TEXT("core reads the example ship"), Example.ok))
	{
		return false;
	}

	const physics_core::Ship Built = Design.ToCoreShip();
	if (!TestEqual(TEXT("same number of parts"), static_cast<int32>(Built.parts.size()), static_cast<int32>(Example.ship.parts.size())))
	{
		return false;
	}
	for (size_t Index = 0; Index < Built.parts.size(); ++Index)
	{
		const physics_core::Part& A = Built.parts[Index];
		const physics_core::Part& B = Example.ship.parts[Index];
		const FString What = ProjectIDesigner::FromCoreText(B.id);
		TestEqual(What + TEXT(" type"), static_cast<int32>(A.type), static_cast<int32>(B.type));
		TestEqual(What + TEXT(" stage"), A.stage, B.stage);
		TestEqual(What + TEXT(" position along the ship"), A.position.x, B.position.x, 1e-9);
	}
	TestEqual(TEXT("core accepts the test design"), Design.Validate().Num(), 0);
	return true;
}

// Each part is drawn where it sits in the stack, at its size, standing upright.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProjectIShipOnPadDrawingTest,
	"ProjectI.Designer.ShipOnPad.Drawing", ShipOnPadTestFlags)
bool FProjectIShipOnPadDrawingTest::RunTest(const FString& Parameters)
{
	TArray<FString> Errors;
	FProjectIPartsCatalogue Catalogue;
	FProjectIShipDesign Design;
	Catalogue.LoadFromFile(FProjectIPartsCatalogue::DefaultPath(), Errors);
	if (!TestTrue(TEXT("test design builds"), ProjectIDesigner::BuildTestDesign(Catalogue, Design, Errors)))
	{
		return false;
	}
	const auto& Parts = Design.Parts();

	// Large engine: 2 m long, 1 m radius, at the bottom: centre 1 m up, a cylinder 2 m across.
	const FProjectIPartDrawing Engine = ProjectIDesigner::DrawingForPart(Parts[0].Part);
	TestTrue(TEXT("engine is a cylinder"), Engine.Shape == EProjectIPartShape::Cylinder);
	TestTrue(TEXT("engine centre 100 cm up"), Engine.Transform.GetLocation().Equals(FVector(0, 0, 100), 1e-6));
	TestTrue(TEXT("engine scale 2 x 2 x 2"), Engine.Transform.GetScale3D().Equals(FVector(2, 2, 2), 1e-9));
	// The shape's own Z (its length) points straight up.
	TestTrue(TEXT("engine stands upright"),
		Engine.Transform.GetRotation().RotateVector(FVector::UpVector).Equals(FVector::UpVector, 1e-9));

	// Large tank: 20 m long, 1.5 m radius, on top of the engine: centre 12 m up.
	const FProjectIPartDrawing Tank = ProjectIDesigner::DrawingForPart(Parts[1].Part);
	TestTrue(TEXT("tank centre 1200 cm up"), Tank.Transform.GetLocation().Equals(FVector(0, 0, 1200), 1e-6));
	TestTrue(TEXT("tank scale 3 x 3 x 20"), Tank.Transform.GetScale3D().Equals(FVector(3, 3, 20), 1e-9));

	// Gyro: a point part, a small box at the flight computer's centre (30.25 m up).
	const FProjectIPartDrawing Gyro = ProjectIDesigner::DrawingForPart(Parts[5].Part);
	TestTrue(TEXT("gyro is a box"), Gyro.Shape == EProjectIPartShape::Box);
	TestTrue(TEXT("gyro at the flight computer's centre"), Gyro.Transform.GetLocation().Equals(FVector(0, 0, 3025), 1e-6));

	// Nose: a cone, the top of the stack at 36.5 m.
	const FProjectIPartDrawing Nose = ProjectIDesigner::DrawingForPart(Parts[7].Part);
	TestTrue(TEXT("nose is a cone"), Nose.Shape == EProjectIPartShape::Cone);
	const double NoseTopCm = Nose.Transform.GetLocation().Z + 0.5 * Nose.Transform.GetScale3D().Z * 100.0;
	TestEqual(TEXT("top of the nose at 3650 cm"), NoseTopCm, 3650.0, 1e-6);
	return true;
}

#endif
