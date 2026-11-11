#include "ProjectICatalogLibrary.h"

#include "ProjectIShipConvert.h"
#include "ShipCore/Catalog.h"

TArray<FName> UProjectICatalogLibrary::GetMaterialIds()
{
	TArray<FName> Ids;
	for (const shipcore::Material& Item : shipcore::materialCatalog()) Ids.Add(FName(ProjectIConvert::ToFString(Item.id)));
	return Ids;
}

TArray<FName> UProjectICatalogLibrary::GetPropellantIds()
{
	TArray<FName> Ids;
	for (const shipcore::Propellant& Item : shipcore::propellantCatalog()) Ids.Add(FName(ProjectIConvert::ToFString(Item.id)));
	return Ids;
}

TArray<FName> UProjectICatalogLibrary::GetBodyIds()
{
	TArray<FName> Ids;
	for (const shipcore::Body& Item : shipcore::bodyCatalog()) Ids.Add(FName(ProjectIConvert::ToFString(Item.id)));
	return Ids;
}

FString UProjectICatalogLibrary::GetDisplayName(FName Id)
{
	const std::string Key = ProjectIConvert::ToStd(Id);
	if (const shipcore::Material* M = shipcore::findMaterial(Key)) return ProjectIConvert::ToFString(M->name);
	if (const shipcore::Propellant* P = shipcore::findPropellant(Key)) return ProjectIConvert::ToFString(P->name);
	if (const shipcore::Body* B = shipcore::findBody(Key)) return ProjectIConvert::ToFString(B->name);
	return FString();
}

bool UProjectICatalogLibrary::GetMaterialProperties(FName MaterialId, double& DensityKgM3, double& YieldStrengthMPa, double& MaxServiceTempK)
{
	const shipcore::Material* M = shipcore::findMaterial(ProjectIConvert::ToStd(MaterialId));
	if (!M)
	{
		DensityKgM3 = 0.0;
		YieldStrengthMPa = 0.0;
		MaxServiceTempK = 0.0;
		return false;
	}
	DensityKgM3 = M->density;
	YieldStrengthMPa = M->yieldStrength / 1e6;
	MaxServiceTempK = M->maxServiceTempK;
	return true;
}
