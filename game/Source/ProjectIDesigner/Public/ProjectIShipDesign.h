#pragma once

// The ship designer's data: the parts catalogue and the design being built.
// No physics here. Numbers that describe a part (mass, thrust, ...) are the physics core's
// `physics_core::Part`, read and checked by the core; the designer only arranges parts.
// See docs/b4-ship-designer.md.
#include "CoreMinimal.h"

THIRD_PARTY_INCLUDES_START
#include "physics_core/ship.h"
THIRD_PARTY_INCLUDES_END

#include <string>
#include <vector>

// Lists that hold physics_core::Part use std::vector, not TArray: a Part contains std::string,
// which TArray would move by copying raw memory.

// One part the player can pick.
struct PROJECTIDESIGNER_API FProjectICatalogueEntry
{
	FString CatalogueId;          // e.g. "test-engine-large"
	FString DisplayName;          // shown to the player
	bool bMadeUp = true;          // figures are made up, not real hardware
	physics_core::Part Template;  // the part's numbers, as the core read them
};

// The parts catalogue (game/Data/parts-catalogue.json). The file is written as a ship file, so
// the physics core reads and checks every part; the game adds display names.
class PROJECTIDESIGNER_API FProjectIPartsCatalogue
{
public:
	// game/Data/parts-catalogue.json
	static FString DefaultPath();

	bool LoadFromFile(const FString& Path, TArray<FString>& OutErrors);
	bool LoadFromText(const FString& JsonText, TArray<FString>& OutErrors);

	const std::vector<FProjectICatalogueEntry>& Entries() const { return EntryList; }
	const FProjectICatalogueEntry* Find(const FString& CatalogueId) const;

private:
	std::vector<FProjectICatalogueEntry> EntryList;
};

// One part in a design.
struct PROJECTIDESIGNER_API FProjectIDesignPart
{
	physics_core::Part Part;  // id, type, stage, size and stats; position is set by stacking
	FString CatalogueId;      // empty for a part that matches nothing in the catalogue
	FString DisplayName;
};

// A ship being designed: one straight stack, listed bottom first.
//
// Stacking (layout only): each part sits on top of the one before it, centred on the ship's axis,
// so its position along +X is the lengths below it plus half its own length. A part with no length
// (a point, such as the gyro) is mounted inside the last part that has length, at that part's
// centre. The ship's origin is the bottom of the stack.
class PROJECTIDESIGNER_API FProjectIShipDesign
{
public:
	FString Name = TEXT("New ship");

	const std::vector<FProjectIDesignPart>& Parts() const { return PartList; }
	int32 Num() const { return static_cast<int32>(PartList.size()); }

	// Puts a part from the catalogue on top of the stack. It takes the stage of the part below it
	// (stage 1 if it is the first). Returns its index.
	int32 AddPart(const FProjectICatalogueEntry& Entry);
	bool RemovePart(int32 Index);
	// Up means one place higher in the stack (towards the nose).
	bool MovePartUp(int32 Index);
	bool MovePartDown(int32 Index);
	// Stage must be 1 or more.
	bool SetStage(int32 Index, int32 Stage);
	void Clear();

	// Height of the stack, m.
	double TotalLengthM() const;

	// The design as the physics core's ship.
	physics_core::Ship ToCoreShip() const;
	// The physics core's reasons the ship is not valid; empty means valid.
	TArray<FString> Validate() const;
	// Ship-file text, written by the core.
	FString ToJson() const;

	// Builds a design from a core ship, in its part order, and stacks it. A part whose position
	// changes in stacking is reported in OutNotes. Display names come from the catalogue when the
	// part id is "<catalogue id>-<number>".
	static FProjectIShipDesign FromCoreShip(const physics_core::Ship& Ship,
		const FProjectIPartsCatalogue* Catalogue, TArray<FString>& OutNotes);

	// Reads ship-file text through the core. Returns false, with the core's reasons, if refused.
	static bool LoadFromJson(const FString& JsonText, const FProjectIPartsCatalogue* Catalogue,
		FProjectIShipDesign& OutDesign, TArray<FString>& OutMessages);

private:
	void Restack();
	FString MakeUniqueId(const FString& Base) const;

	std::vector<FProjectIDesignPart> PartList;
};

namespace ProjectIDesigner
{
	// Text conversion at the boundary with the core (which uses UTF-8 std::string).
	PROJECTIDESIGNER_API FString FromCoreText(const std::string& Text);
	PROJECTIDESIGNER_API std::string ToCoreText(const FString& Text);
}
