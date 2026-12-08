#pragma once

// Saved ships (B4 stage 4). Each ship is one ship file, `<name>.ship.json`, in game/Saved/Ships/
// (each player's own; not in git). The files are written and read by the physics core, so the
// core can fly exactly what was saved. See docs/b4-ship-designer.md.
#include "CoreMinimal.h"
#include "ProjectIShipDesign.h"

class PROJECTIDESIGNER_API FProjectIShipLibrary
{
public:
	// game/Saved/Ships/
	static FString DefaultFolder();

	explicit FProjectIShipLibrary(const FString& InFolder = DefaultFolder()) : Folder(InFolder) {}

	// The file name for a ship name, without the folder: letters, digits, spaces, '-' and '_' are
	// kept, anything else becomes '_'. Empty if the name has nothing usable in it.
	static FString FileNameForShip(const FString& ShipName);

	// Names of the saved ships (file names without ".ship.json"), sorted.
	TArray<FString> SavedShipNames() const;

	bool Exists(const FString& ShipName) const;

	// Writes the design if the physics core accepts it. Returns false, with reasons, if not.
	bool Save(const FProjectIShipDesign& Design, TArray<FString>& OutMessages) const;

	// Reads a saved ship through the core. Returns false, with the core's reasons, if refused.
	// Notes about parts moved to sit in the stack are added to OutMessages on success too.
	bool Load(const FString& ShipName, const FProjectIPartsCatalogue* Catalogue,
		FProjectIShipDesign& OutDesign, TArray<FString>& OutMessages) const;

	FString PathForShip(const FString& ShipName) const;

	static const TCHAR* Extension() { return TEXT(".ship.json"); }

private:
	FString Folder;
};
