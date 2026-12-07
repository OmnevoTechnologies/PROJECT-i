#include "ProjectIShipDesign.h"

#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

#include <exception>

namespace ProjectIDesigner
{
	FString FromCoreText(const std::string& Text)
	{
		return FString(UTF8_TO_TCHAR(Text.c_str()));
	}

	std::string ToCoreText(const FString& Text)
	{
		return std::string(TCHAR_TO_UTF8(*Text));
	}
}

namespace
{
	using ProjectIDesigner::FromCoreText;
	using ProjectIDesigner::ToCoreText;

	TArray<FString> FromCoreTexts(const std::vector<std::string>& Texts)
	{
		TArray<FString> Result;
		for (const std::string& Text : Texts)
		{
			Result.Add(FromCoreText(Text));
		}
		return Result;
	}

	// "test-engine-large-2" -> "test-engine-large"; anything else -> empty.
	FString CatalogueIdFromPartId(const FString& PartId)
	{
		int32 Dash = INDEX_NONE;
		if (!PartId.FindLastChar(TEXT('-'), Dash) || Dash == PartId.Len() - 1)
		{
			return FString();
		}
		const FString Number = PartId.Mid(Dash + 1);
		for (const TCHAR C : Number)
		{
			if (!FChar::IsDigit(C))
			{
				return FString();
			}
		}
		return PartId.Left(Dash);
	}
}

// ---------------------------------------------------------------- catalogue

FString FProjectIPartsCatalogue::DefaultPath()
{
	return FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("Data"), TEXT("parts-catalogue.json")));
}

bool FProjectIPartsCatalogue::LoadFromFile(const FString& Path, TArray<FString>& OutErrors)
{
	FString Text;
	if (!FFileHelper::LoadFileToString(Text, *Path))
	{
		OutErrors.Add(FString::Printf(TEXT("could not read the parts catalogue at %s"), *Path));
		return false;
	}
	return LoadFromText(Text, OutErrors);
}

bool FProjectIPartsCatalogue::LoadFromText(const FString& JsonText, TArray<FString>& OutErrors)
{
	EntryList.clear();

	// The core reads and checks every part's numbers.
	const physics_core::ShipLoadResult Loaded = physics_core::loadShipFromJson(ToCoreText(JsonText));
	if (!Loaded.ok)
	{
		OutErrors.Append(FromCoreTexts(Loaded.errors));
		return false;
	}

	// The game reads only what it adds: display_name and made_up.
	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
	const TArray<TSharedPtr<FJsonValue>>* JsonParts = nullptr;
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid() || !Root->TryGetArrayField(TEXT("parts"), JsonParts)
		|| JsonParts->Num() != static_cast<int32>(Loaded.ship.parts.size()))
	{
		OutErrors.Add(TEXT("the parts catalogue's part list could not be read"));
		return false;
	}

	for (int32 Index = 0; Index < JsonParts->Num(); ++Index)
	{
		const physics_core::Part& Part = Loaded.ship.parts[Index];
		FProjectICatalogueEntry Entry;
		Entry.CatalogueId = FromCoreText(Part.id);
		Entry.Template = Part;

		const TSharedPtr<FJsonObject> JsonPart = (*JsonParts)[Index]->AsObject();
		if (!JsonPart.IsValid() || !JsonPart->TryGetStringField(TEXT("display_name"), Entry.DisplayName))
		{
			OutErrors.Add(FString::Printf(TEXT("catalogue part %s has no display_name"), *Entry.CatalogueId));
			continue;
		}
		if (!JsonPart->TryGetBoolField(TEXT("made_up"), Entry.bMadeUp))
		{
			OutErrors.Add(FString::Printf(TEXT("catalogue part %s does not say whether its figures are made up (made_up)"), *Entry.CatalogueId));
			continue;
		}
		EntryList.push_back(MoveTemp(Entry));
	}

	if (OutErrors.Num() > 0)
	{
		EntryList.clear();
		return false;
	}
	return true;
}

const FProjectICatalogueEntry* FProjectIPartsCatalogue::Find(const FString& CatalogueId) const
{
	for (const FProjectICatalogueEntry& Entry : EntryList)
	{
		if (Entry.CatalogueId == CatalogueId)
		{
			return &Entry;
		}
	}
	return nullptr;
}

// ---------------------------------------------------------------- design

int32 FProjectIShipDesign::AddPart(const FProjectICatalogueEntry& Entry)
{
	FProjectIDesignPart NewPart;
	NewPart.Part = Entry.Template;
	NewPart.Part.id = ToCoreText(MakeUniqueId(Entry.CatalogueId));
	NewPart.Part.stage = PartList.empty() ? 1 : PartList.back().Part.stage;
	NewPart.CatalogueId = Entry.CatalogueId;
	NewPart.DisplayName = Entry.DisplayName;
	PartList.push_back(MoveTemp(NewPart));
	Restack();
	return Num() - 1;
}

bool FProjectIShipDesign::RemovePart(int32 Index)
{
	if (!PartList.empty() && Index >= 0 && Index < Num())
	{
		PartList.erase(PartList.begin() + Index);
		Restack();
		return true;
	}
	return false;
}

bool FProjectIShipDesign::MovePartUp(int32 Index)
{
	if (Index >= 0 && Index + 1 < Num())
	{
		std::swap(PartList[Index], PartList[Index + 1]);
		Restack();
		return true;
	}
	return false;
}

bool FProjectIShipDesign::MovePartDown(int32 Index)
{
	return MovePartUp(Index - 1);
}

bool FProjectIShipDesign::SetStage(int32 Index, int32 Stage)
{
	if (Index >= 0 && Index < Num() && Stage >= 1)
	{
		PartList[Index].Part.stage = Stage;
		return true;
	}
	return false;
}

void FProjectIShipDesign::Clear()
{
	PartList.clear();
}

double FProjectIShipDesign::TotalLengthM() const
{
	double Length = 0.0;
	for (const FProjectIDesignPart& DesignPart : PartList)
	{
		Length += DesignPart.Part.length;
	}
	return Length;
}

void FProjectIShipDesign::Restack()
{
	double Bottom = 0.0;                 // m, where the next part with length starts
	double LastCentre = 0.0;             // m, centre of the last part with length
	for (FProjectIDesignPart& DesignPart : PartList)
	{
		physics_core::Part& Part = DesignPart.Part;
		if (Part.length > 0.0)
		{
			LastCentre = Bottom + 0.5 * Part.length;
			Part.position = {LastCentre, 0.0, 0.0};
			Bottom += Part.length;
		}
		else
		{
			// A point part is mounted inside the last part with length (at the base if none yet).
			Part.position = {LastCentre, 0.0, 0.0};
		}
	}
}

FString FProjectIShipDesign::MakeUniqueId(const FString& Base) const
{
	for (int32 Number = 1;; ++Number)
	{
		const std::string Candidate = ToCoreText(FString::Printf(TEXT("%s-%d"), *Base, Number));
		bool bTaken = false;
		for (const FProjectIDesignPart& DesignPart : PartList)
		{
			bTaken = bTaken || DesignPart.Part.id == Candidate;
		}
		if (!bTaken)
		{
			return FromCoreText(Candidate);
		}
	}
}

physics_core::Ship FProjectIShipDesign::ToCoreShip() const
{
	physics_core::Ship Ship;
	Ship.name = ToCoreText(Name);
	for (const FProjectIDesignPart& DesignPart : PartList)
	{
		Ship.parts.push_back(DesignPart.Part);
	}
	return Ship;
}

TArray<FString> FProjectIShipDesign::Validate() const
{
	return FromCoreTexts(physics_core::validateShip(ToCoreShip()));
}

FString FProjectIShipDesign::ToJson() const
{
	try
	{
		return FromCoreText(physics_core::shipToJson(ToCoreShip()));
	}
	catch (const std::exception& Error)
	{
		UE_LOG(LogTemp, Error, TEXT("The physics core could not write the ship: %hs"), Error.what());
		return FString();
	}
}

FProjectIShipDesign FProjectIShipDesign::FromCoreShip(const physics_core::Ship& Ship,
	const FProjectIPartsCatalogue* Catalogue, TArray<FString>& OutNotes)
{
	FProjectIShipDesign Design;
	Design.Name = FromCoreText(Ship.name);
	for (const physics_core::Part& Part : Ship.parts)
	{
		FProjectIDesignPart DesignPart;
		DesignPart.Part = Part;
		const FString PartId = FromCoreText(Part.id);
		const FString CatalogueId = CatalogueIdFromPartId(PartId);
		const FProjectICatalogueEntry* Entry = Catalogue ? Catalogue->Find(CatalogueId) : nullptr;
		DesignPart.CatalogueId = Entry ? CatalogueId : FString();
		DesignPart.DisplayName = Entry
			? Entry->DisplayName
			: FString::Printf(TEXT("%s (%s)"), *FromCoreText(physics_core::partTypeName(Part.type)), *PartId);
		Design.PartList.push_back(MoveTemp(DesignPart));
	}

	Design.Restack();

	for (size_t Index = 0; Index < Ship.parts.size(); ++Index)
	{
		const physics_core::Vec3 Was = Ship.parts[Index].position;
		const physics_core::Vec3 Now = Design.PartList[Index].Part.position;
		if (physics_core::length(Was - Now) > 1e-9)
		{
			OutNotes.Add(FString::Printf(TEXT("%s was moved to sit in the stack (from %.3f m to %.3f m along the ship)"),
				*FromCoreText(Ship.parts[Index].id), Was.x, Now.x));
		}
	}
	return Design;
}

bool FProjectIShipDesign::LoadFromJson(const FString& JsonText, const FProjectIPartsCatalogue* Catalogue,
	FProjectIShipDesign& OutDesign, TArray<FString>& OutMessages)
{
	const physics_core::ShipLoadResult Loaded = physics_core::loadShipFromJson(ToCoreText(JsonText));
	if (!Loaded.ok)
	{
		OutMessages.Append(FromCoreTexts(Loaded.errors));
		return false;
	}
	OutDesign = FromCoreShip(Loaded.ship, Catalogue, OutMessages);
	return true;
}
