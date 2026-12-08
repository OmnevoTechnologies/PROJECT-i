// Automated tests for saved ships (docs/b4-ship-designer.md, stage 4).
// Run in the editor: Tools > Session Frontend > Automation, tick ProjectI > Designer.
// They use a scratch folder, never the player's own saved ships.

#include "ProjectIShipLibrary.h"
#include "ProjectIShipOnPad.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags ShipLibraryTestFlags =
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	// An empty scratch folder for one test.
	FString FreshScratchFolder(const TCHAR* TestName)
	{
		const FString Folder = FPaths::ConvertRelativePathToFull(
			FPaths::Combine(FPaths::AutomationTransientDir(), TEXT("ShipLibrary"), TestName));
		IFileManager::Get().DeleteDirectory(*Folder, false, true);
		return Folder;
	}

	bool BuildTestShip(FAutomationTestBase& Test, FProjectIPartsCatalogue& Catalogue, FProjectIShipDesign& Design)
	{
		TArray<FString> Errors;
		const bool bOk = Catalogue.LoadFromFile(FProjectIPartsCatalogue::DefaultPath(), Errors)
			&& ProjectIDesigner::BuildTestDesign(Catalogue, Design, Errors);
		for (const FString& Error : Errors)
		{
			Test.AddError(Error);
		}
		return bOk;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProjectIShipLibraryFileNameTest,
	"ProjectI.Designer.ShipLibrary.FileNames", ShipLibraryTestFlags)
bool FProjectIShipLibraryFileNameTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("plain name kept"), FProjectIShipLibrary::FileNameForShip(TEXT("My ship-2_b")), FString(TEXT("My ship-2_b")));
	TestEqual(TEXT("spaces at the ends trimmed"), FProjectIShipLibrary::FileNameForShip(TEXT("  Rocket  ")), FString(TEXT("Rocket")));
	TestEqual(TEXT("unsafe characters replaced"), FProjectIShipLibrary::FileNameForShip(TEXT("a/b\\c:d*e?")), FString(TEXT("a_b_c_d_e_")));
	TestEqual(TEXT("going up a folder is not possible"), FProjectIShipLibrary::FileNameForShip(TEXT("../x")), FString(TEXT("___x")));
	TestTrue(TEXT("empty name refused"), FProjectIShipLibrary::FileNameForShip(TEXT("   ")).IsEmpty());
	TestTrue(TEXT("name of only symbols refused"), FProjectIShipLibrary::FileNameForShip(TEXT("..//")).IsEmpty());
	return true;
}

// A ship saved and loaded back is the same ship, and shows in the list of saved ships.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProjectIShipLibrarySaveLoadTest,
	"ProjectI.Designer.ShipLibrary.SaveAndLoad", ShipLibraryTestFlags)
bool FProjectIShipLibrarySaveLoadTest::RunTest(const FString& Parameters)
{
	FProjectIPartsCatalogue Catalogue;
	FProjectIShipDesign Design;
	if (!BuildTestShip(*this, Catalogue, Design))
	{
		return false;
	}
	Design.Name = TEXT("Library test");

	const FProjectIShipLibrary Library(FreshScratchFolder(TEXT("SaveAndLoad")));
	TestEqual(TEXT("no ships saved at the start"), Library.SavedShipNames().Num(), 0);

	TArray<FString> Messages;
	TestTrue(TEXT("saves"), Library.Save(Design, Messages));
	TestTrue(TEXT("file exists"), Library.Exists(TEXT("Library test")));
	TestEqual(TEXT("listed"), Library.SavedShipNames(), TArray<FString>{TEXT("Library test")});

	FProjectIShipDesign Loaded;
	TestTrue(TEXT("loads"), Library.Load(TEXT("Library test"), &Catalogue, Loaded, Messages));
	TestEqual(TEXT("nothing moved on load"), Messages.Num(), 0);
	TestEqual(TEXT("same name"), Loaded.Name, Design.Name);
	TestEqual(TEXT("same file text"), Loaded.ToJson(), Design.ToJson());
	if (TestEqual(TEXT("same number of parts"), Loaded.Num(), Design.Num()))
	{
		for (int32 Index = 0; Index < Design.Num(); ++Index)
		{
			TestEqual(TEXT("display name from the catalogue"), Loaded.Parts()[Index].DisplayName, Design.Parts()[Index].DisplayName);
		}
	}
	return true;
}

// A ship the physics core does not accept is not saved, and the core's reasons are given.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProjectIShipLibraryRefusesTest,
	"ProjectI.Designer.ShipLibrary.RefusesBadShips", ShipLibraryTestFlags)
bool FProjectIShipLibraryRefusesTest::RunTest(const FString& Parameters)
{
	const FString Folder = FreshScratchFolder(TEXT("Refuses"));
	const FProjectIShipLibrary Library(Folder);

	// An empty ship.
	FProjectIShipDesign Empty;
	Empty.Name = TEXT("Empty");
	TArray<FString> Messages;
	TestFalse(TEXT("empty ship not saved"), Library.Save(Empty, Messages));
	TestTrue(TEXT("reasons given"), Messages.Num() > 1);
	TestFalse(TEXT("no file written"), Library.Exists(TEXT("Empty")));

	// No usable name.
	FProjectIPartsCatalogue Catalogue;
	FProjectIShipDesign Design;
	if (!BuildTestShip(*this, Catalogue, Design))
	{
		return false;
	}
	Design.Name = TEXT("  ");
	Messages.Reset();
	TestFalse(TEXT("ship without a name not saved"), Library.Save(Design, Messages));
	TestEqual(TEXT("one reason"), Messages.Num(), 1);

	// A broken file is refused on load, with the core's reasons.
	IFileManager::Get().MakeDirectory(*Folder, true);
	FFileHelper::SaveStringToFile(TEXT("{ \"format\": \"projecti-ship\", \"version\": 3, \"parts\": [ { \"id\": \"x\" } ] }"),
		*Library.PathForShip(TEXT("Broken")));
	FProjectIShipDesign Loaded;
	Messages.Reset();
	TestFalse(TEXT("broken file refused"), Library.Load(TEXT("Broken"), &Catalogue, Loaded, Messages));
	TestTrue(TEXT("core gives reasons"), Messages.Num() > 0);

	// A ship that is not saved.
	Messages.Reset();
	TestFalse(TEXT("missing ship refused"), Library.Load(TEXT("Not saved"), &Catalogue, Loaded, Messages));
	TestEqual(TEXT("one reason"), Messages.Num(), 1);
	return true;
}

#endif
