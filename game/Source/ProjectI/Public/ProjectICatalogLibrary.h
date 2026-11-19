#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"

#include "ProjectICatalogLibrary.generated.h"

// Blueprint access to ShipCore's catalogs, for building dropdowns in the ship-designer UI.
UCLASS()
class PROJECTI_API UProjectICatalogLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "ProjectI|Catalog")
	static TArray<FName> GetMaterialIds();

	UFUNCTION(BlueprintPure, Category = "ProjectI|Catalog")
	static TArray<FName> GetPropellantIds();

	UFUNCTION(BlueprintPure, Category = "ProjectI|Catalog")
	static TArray<FName> GetBodyIds();

	// Display name for a material, propellant or body id; empty if unknown.
	UFUNCTION(BlueprintPure, Category = "ProjectI|Catalog")
	static FString GetDisplayName(FName Id);

	// Density (kg/m^3) and yield strength (MPa) of a material; false if unknown.
	UFUNCTION(BlueprintPure, Category = "ProjectI|Catalog")
	static bool GetMaterialProperties(FName MaterialId, double& DensityKgM3, double& YieldStrengthMPa, double& MaxServiceTempK);
};
