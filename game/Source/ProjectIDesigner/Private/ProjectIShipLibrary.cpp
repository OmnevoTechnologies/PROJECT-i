#include "ProjectIShipLibrary.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

FString FProjectIShipLibrary::DefaultFolder()
{
	return FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Ships")));
}

FString FProjectIShipLibrary::FileNameForShip(const FString& ShipName)
{
	FString Result;
	for (const TCHAR C : ShipName.TrimStartAndEnd())
	{
		const bool bKeep = FChar::IsAlnum(C) || C == TEXT(' ') || C == TEXT('-') || C == TEXT('_');
		Result.AppendChar(bKeep ? C : TEXT('_'));
	}
	// A name made only of replaced characters has nothing usable in it.
	bool bHasLetterOrDigit = false;
	for (const TCHAR C : Result)
	{
		bHasLetterOrDigit = bHasLetterOrDigit || FChar::IsAlnum(C);
	}
	return bHasLetterOrDigit ? Result : FString();
}

FString FProjectIShipLibrary::PathForShip(const FString& ShipName) const
{
	const FString FileName = FileNameForShip(ShipName);
	return FileName.IsEmpty() ? FString() : FPaths::Combine(Folder, FileName + Extension());
}

TArray<FString> FProjectIShipLibrary::SavedShipNames() const
{
	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *FPaths::Combine(Folder, FString(TEXT("*")) + Extension()), true, false);

	TArray<FString> Names;
	const int32 ExtensionLength = FCString::Strlen(Extension());
	for (const FString& File : Files)
	{
		Names.Add(File.LeftChop(ExtensionLength));
	}
	Names.Sort();
	return Names;
}

bool FProjectIShipLibrary::Exists(const FString& ShipName) const
{
	const FString Path = PathForShip(ShipName);
	return !Path.IsEmpty() && FPaths::FileExists(Path);
}

bool FProjectIShipLibrary::Save(const FProjectIShipDesign& Design, TArray<FString>& OutMessages) const
{
	const FString Path = PathForShip(Design.Name);
	if (Path.IsEmpty())
	{
		OutMessages.Add(TEXT("give the ship a name with at least one letter or digit"));
		return false;
	}

	const TArray<FString> Problems = Design.Validate();
	if (Problems.Num() > 0)
	{
		OutMessages.Add(TEXT("the physics core does not accept this ship, so it was not saved:"));
		OutMessages.Append(Problems);
		return false;
	}

	const FString Text = Design.ToJson();
	if (Text.IsEmpty())
	{
		OutMessages.Add(TEXT("the physics core could not write the ship"));
		return false;
	}

	IFileManager::Get().MakeDirectory(*Folder, true);
	if (!FFileHelper::SaveStringToFile(Text, *Path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		OutMessages.Add(FString::Printf(TEXT("could not write %s"), *Path));
		return false;
	}
	return true;
}

bool FProjectIShipLibrary::Load(const FString& ShipName, const FProjectIPartsCatalogue* Catalogue,
	FProjectIShipDesign& OutDesign, TArray<FString>& OutMessages) const
{
	const FString Path = PathForShip(ShipName);
	FString Text;
	if (Path.IsEmpty() || !FFileHelper::LoadFileToString(Text, *Path))
	{
		OutMessages.Add(FString::Printf(TEXT("could not read the saved ship %s"), *ShipName));
		return false;
	}
	return FProjectIShipDesign::LoadFromJson(Text, Catalogue, OutDesign, OutMessages);
}
