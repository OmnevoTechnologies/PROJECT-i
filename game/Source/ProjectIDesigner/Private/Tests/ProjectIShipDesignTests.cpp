// Automated tests for the designer's data (docs/b4-ship-designer.md, stage 1).
// Run in the editor: Tools > Session Frontend > Automation, tick ProjectI > Designer.

#include "ProjectIShipDesign.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags DesignerTestFlags =
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	FString ExampleShipPath()
	{
		return FPaths::ConvertRelativePathToFull(FPaths::Combine(
			FPaths::ProjectDir(), TEXT(".."), TEXT("physics-core"), TEXT("examples"), TEXT("two-stage-test-ship.json")));
	}

	bool LoadCatalogue(FAutomationTestBase& Test, FProjectIPartsCatalogue& Catalogue)
	{
		TArray<FString> Errors;
		const bool bOk = Catalogue.LoadFromFile(FProjectIPartsCatalogue::DefaultPath(), Errors);
		for (const FString& Error : Errors)
		{
			Test.AddError(Error);
		}
		return bOk;
	}

	// Every field of a part except its id (and position, which the caller checks separately).
	bool SameStats(const physics_core::Part& A, const physics_core::Part& B)
	{
		return A.type == B.type && A.stage == B.stage && A.dryMass == B.dryMass && A.length == B.length
			&& A.radius == B.radius && A.propellantMass == B.propellantMass && A.thrust == B.thrust
			&& A.specificImpulse == B.specificImpulse && A.gimbalRange == B.gimbalRange
			&& A.gimbalRate == B.gimbalRate && A.gimbalDelay == B.gimbalDelay && A.payloadMass == B.payloadMass
			&& A.loopRateHz == B.loopRateHz && A.gainP == B.gainP && A.gainD == B.gainD
			&& A.sampleRateHz == B.sampleRateHz && A.noiseDensity == B.noiseDensity && A.biasSigma == B.biasSigma
			&& A.biasWalk == B.biasWalk && A.resolution == B.resolution && A.range == B.range
			&& A.orientation.w == B.orientation.w && A.orientation.x == B.orientation.x
			&& A.orientation.y == B.orientation.y && A.orientation.z == B.orientation.z;
	}

	bool SamePosition(const physics_core::Part& A, const physics_core::Part& B)
	{
		return FMath::Abs(A.position.x - B.position.x) <= 1e-9 && FMath::Abs(A.position.y - B.position.y) <= 1e-9
			&& FMath::Abs(A.position.z - B.position.z) <= 1e-9;
	}

	// The physics core's example ship, rebuilt from the catalogue: bottom first, with its stages.
	struct FExampleStep { const TCHAR* CatalogueId; int32 Stage; };
	const FExampleStep ExampleStack[] = {
		{TEXT("test-engine-large"), 1},
		{TEXT("test-tank-large"), 1},
		{TEXT("test-engine-small"), 2},
		{TEXT("test-tank-small"), 2},
		{TEXT("test-flight-computer"), 2},
		{TEXT("test-gyro-perfect"), 2},
		{TEXT("test-payload-bay"), 2},
		{TEXT("test-nose-cone"), 2},
	};

	bool BuildExample(FAutomationTestBase& Test, const FProjectIPartsCatalogue& Catalogue, FProjectIShipDesign& Design)
	{
		for (const FExampleStep& Step : ExampleStack)
		{
			const FProjectICatalogueEntry* Entry = Catalogue.Find(Step.CatalogueId);
			if (!Entry)
			{
				Test.AddError(FString::Printf(TEXT("catalogue has no %s"), Step.CatalogueId));
				return false;
			}
			Design.SetStage(Design.AddPart(*Entry), Step.Stage);
		}
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProjectIDesignerCatalogueTest,
	"ProjectI.Designer.Catalogue", DesignerTestFlags)
bool FProjectIDesignerCatalogueTest::RunTest(const FString& Parameters)
{
	FProjectIPartsCatalogue Catalogue;
	if (!LoadCatalogue(*this, Catalogue))
	{
		return false;
	}

	TestEqual(TEXT("Catalogue has the example ship's 8 parts"), static_cast<int32>(Catalogue.Entries().size()), 8);
	TSet<int32> Types;
	for (const FProjectICatalogueEntry& Entry : Catalogue.Entries())
	{
		TestTrue(FString::Printf(TEXT("%s is labelled made-up"), *Entry.CatalogueId), Entry.bMadeUp);
		TestFalse(FString::Printf(TEXT("%s has a display name"), *Entry.CatalogueId), Entry.DisplayName.IsEmpty());
		Types.Add(static_cast<int32>(Entry.Template.type));
	}
	TestEqual(TEXT("All six part types are offered (engine, tank, payload, structure, flight computer, gyro)"), Types.Num(), 6);

	const FProjectICatalogueEntry* Engine = Catalogue.Find(TEXT("test-engine-large"));
	TestTrue(TEXT("The large engine can swivel (gimbal)"), Engine && Engine->Template.gimbalRange > 0.0 && Engine->Template.gimbalRate > 0.0);
	const FProjectICatalogueEntry* Computer = Catalogue.Find(TEXT("test-flight-computer"));
	TestTrue(TEXT("The flight computer carries its gains"), Computer && Computer->Template.gainP > 0.0 && Computer->Template.gainD > 0.0);

	TArray<FString> Errors;
	FProjectIPartsCatalogue Bad;
	TestFalse(TEXT("A catalogue the core refuses is refused"), Bad.LoadFromText(TEXT("not json"), Errors));
	TestTrue(TEXT("...with a reason"), Errors.Num() > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProjectIDesignerStackingTest,
	"ProjectI.Designer.Stacking", DesignerTestFlags)
bool FProjectIDesignerStackingTest::RunTest(const FString& Parameters)
{
	FProjectIPartsCatalogue Catalogue;
	FProjectIShipDesign Design;
	if (!LoadCatalogue(*this, Catalogue) || !BuildExample(*this, Catalogue, Design))
	{
		return false;
	}

	TestEqual(TEXT("Stack height is 36.5 m"), Design.TotalLengthM(), 36.5, 1e-9);

	// Each part with length starts where the last one ended; the gyro sits inside the computer.
	double Top = 0.0;
	const physics_core::Part* LastWithLength = nullptr;
	for (const FProjectIDesignPart& DesignPart : Design.Parts())
	{
		const physics_core::Part& Part = DesignPart.Part;
		if (Part.length > 0.0)
		{
			TestEqual(FString::Printf(TEXT("%hs sits on the part below"), Part.id.c_str()),
				Part.position.x - 0.5 * Part.length, Top, 1e-9);
			Top = Part.position.x + 0.5 * Part.length;
			LastWithLength = &Part;
		}
		else
		{
			TestTrue(FString::Printf(TEXT("%hs is mounted inside the part below"), Part.id.c_str()),
				LastWithLength && Part.position.x == LastWithLength->position.x);
		}
		TestTrue(FString::Printf(TEXT("%hs is on the ship's axis"), Part.id.c_str()),
			Part.position.y == 0.0 && Part.position.z == 0.0);
	}

	const TArray<FString> Problems = Design.Validate();
	for (const FString& Problem : Problems)
	{
		AddError(FString::Printf(TEXT("core refused the ship: %s"), *Problem));
	}
	TestEqual(TEXT("The physics core accepts the ship"), Problems.Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProjectIDesignerMatchesExampleTest,
	"ProjectI.Designer.RebuildsCoreExample", DesignerTestFlags)
bool FProjectIDesignerMatchesExampleTest::RunTest(const FString& Parameters)
{
	FProjectIPartsCatalogue Catalogue;
	FProjectIShipDesign Design;
	if (!LoadCatalogue(*this, Catalogue) || !BuildExample(*this, Catalogue, Design))
	{
		return false;
	}

	FString ExampleText;
	if (!FFileHelper::LoadFileToString(ExampleText, *ExampleShipPath()))
	{
		AddError(FString::Printf(TEXT("could not read %s"), *ExampleShipPath()));
		return false;
	}
	const physics_core::ShipLoadResult Example = physics_core::loadShipFromJson(ProjectIDesigner::ToCoreText(ExampleText));
	TestTrue(TEXT("The core reads its example ship"), Example.ok);

	const physics_core::Ship Built = Design.ToCoreShip();
	if (!TestEqual(TEXT("Same number of parts"), static_cast<int32>(Built.parts.size()), static_cast<int32>(Example.ship.parts.size())))
	{
		return false;
	}
	for (size_t Index = 0; Index < Built.parts.size(); ++Index)
	{
		TestTrue(FString::Printf(TEXT("Part %d has the example's numbers"), static_cast<int32>(Index)),
			SameStats(Built.parts[Index], Example.ship.parts[Index]));
		TestTrue(FString::Printf(TEXT("Part %d is where the example puts it"), static_cast<int32>(Index)),
			SamePosition(Built.parts[Index], Example.ship.parts[Index]));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProjectIDesignerSaveLoadTest,
	"ProjectI.Designer.SaveAndLoad", DesignerTestFlags)
bool FProjectIDesignerSaveLoadTest::RunTest(const FString& Parameters)
{
	FProjectIPartsCatalogue Catalogue;
	FProjectIShipDesign Design;
	if (!LoadCatalogue(*this, Catalogue) || !BuildExample(*this, Catalogue, Design))
	{
		return false;
	}
	Design.Name = TEXT("Round trip test");

	const FString Text = Design.ToJson();
	TestFalse(TEXT("The core writes a ship file"), Text.IsEmpty());

	FProjectIShipDesign Loaded;
	TArray<FString> Messages;
	TestTrue(TEXT("The saved file loads"), FProjectIShipDesign::LoadFromJson(Text, &Catalogue, Loaded, Messages));
	TestEqual(TEXT("Nothing had to be moved"), Messages.Num(), 0);
	TestEqual(TEXT("Name kept"), Loaded.Name, Design.Name);
	if (!TestEqual(TEXT("Same number of parts"), Loaded.Num(), Design.Num()))
	{
		return false;
	}
	for (int32 Index = 0; Index < Design.Num(); ++Index)
	{
		const FProjectIDesignPart& A = Design.Parts()[Index];
		const FProjectIDesignPart& B = Loaded.Parts()[Index];
		TestTrue(FString::Printf(TEXT("Part %d: same id"), Index), A.Part.id == B.Part.id);
		TestTrue(FString::Printf(TEXT("Part %d: same numbers"), Index), SameStats(A.Part, B.Part));
		TestTrue(FString::Printf(TEXT("Part %d: same place"), Index), SamePosition(A.Part, B.Part));
		TestEqual(FString::Printf(TEXT("Part %d: display name found again"), Index), B.DisplayName, A.DisplayName);
	}

	// The core's own example file also loads, unmoved, with names for parts it does not know.
	FString ExampleText;
	FFileHelper::LoadFileToString(ExampleText, *ExampleShipPath());
	FProjectIShipDesign Example;
	TArray<FString> ExampleMessages;
	TestTrue(TEXT("The core's example ship loads"), FProjectIShipDesign::LoadFromJson(ExampleText, &Catalogue, Example, ExampleMessages));
	TestEqual(TEXT("The example ship already sits as a stack"), ExampleMessages.Num(), 0);
	TestEqual(TEXT("Example ship has 8 parts"), Example.Num(), 8);

	// A file the core refuses is refused, with its reasons.
	FProjectIShipDesign Refused;
	TArray<FString> Reasons;
	TestFalse(TEXT("Not JSON is refused"), FProjectIShipDesign::LoadFromJson(TEXT("not json"), &Catalogue, Refused, Reasons));
	TestTrue(TEXT("...with a reason"), Reasons.Num() > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProjectIDesignerEditingTest,
	"ProjectI.Designer.Editing", DesignerTestFlags)
bool FProjectIDesignerEditingTest::RunTest(const FString& Parameters)
{
	FProjectIPartsCatalogue Catalogue;
	if (!LoadCatalogue(*this, Catalogue))
	{
		return false;
	}
	const FProjectICatalogueEntry& Engine = *Catalogue.Find(TEXT("test-engine-large"));
	const FProjectICatalogueEntry& Tank = *Catalogue.Find(TEXT("test-tank-large"));
	const FProjectICatalogueEntry& Nose = *Catalogue.Find(TEXT("test-nose-cone"));

	FProjectIShipDesign Design;
	Design.AddPart(Engine);
	Design.AddPart(Tank);
	Design.AddPart(Tank);
	TestTrue(TEXT("Two of the same part get different ids"), Design.Parts()[1].Part.id != Design.Parts()[2].Part.id);

	TestTrue(TEXT("Stage can be set"), Design.SetStage(2, 2));
	TestFalse(TEXT("Stage 0 is refused"), Design.SetStage(2, 0));
	Design.AddPart(Nose);
	TestEqual(TEXT("A new part takes the stage of the part below"), Design.Parts()[3].Part.stage, 2);

	// Move the nose down one place: it swaps with the tank below and the stack is restacked.
	TestTrue(TEXT("Move down works"), Design.MovePartDown(3));
	TestEqual(TEXT("Nose is now third"), Design.Parts()[2].CatalogueId, FString(TEXT("test-nose-cone")));
	TestEqual(TEXT("Nose now sits on the first tank"), Design.Parts()[2].Part.position.x, 2.0 + 20.0 + 1.0, 1e-9);
	TestEqual(TEXT("The tank above it moved up"), Design.Parts()[3].Part.position.x, 2.0 + 20.0 + 2.0 + 10.0, 1e-9);
	TestFalse(TEXT("The top part cannot move up"), Design.MovePartUp(3));
	TestFalse(TEXT("The bottom part cannot move down"), Design.MovePartDown(0));

	TestTrue(TEXT("Remove works"), Design.RemovePart(0));
	TestEqual(TEXT("Three parts left"), Design.Num(), 3);
	TestEqual(TEXT("The stack drops to the pad"), Design.Parts()[0].Part.position.x, 10.0, 1e-9);
	TestFalse(TEXT("Removing a part that is not there is refused"), Design.RemovePart(7));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
