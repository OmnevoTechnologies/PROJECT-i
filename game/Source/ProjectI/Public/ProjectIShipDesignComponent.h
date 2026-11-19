#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ProjectIShipTypes.h"
#include "ShipCore/ShipDesign.h"

#include "ProjectIShipDesignComponent.generated.h"

// Holds a ship design built from individual parts and runs ShipCore's physics on it.
// Add it to any actor; edit parts in the Details panel, then press "Compute Stats" to check the design.
UCLASS(ClassGroup = (ProjectI), meta = (BlueprintSpawnableComponent))
class PROJECTI_API UProjectIShipDesignComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UProjectIShipDesignComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship")
	FString ShipName = TEXT("Untitled ship");

	// Reusable engine blueprints. Placed engines refer to these by index.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship")
	TArray<FProjectIEngineSpec> EngineSpecs;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Parts")
	TArray<FProjectIStructurePart> Structures;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Parts")
	TArray<FProjectITankPart> Tanks;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Parts")
	TArray<FProjectIEnginePart> Engines;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Parts")
	TArray<FProjectIPayloadPart> Payloads;

	// Body used by the editor buttons: "earth", "moon" or "mars".
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Testing")
	FName TestBody = TEXT("moon");

	// Results of the last "Compute Stats" / "Run Autopilot Test", shown in the Details panel.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Testing")
	FProjectIShipStats LastStats;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Testing")
	FProjectIFlightReport LastFlightReport;

	// Replaces the design with the reference "Selene Hopper": reaches lunar orbit, not Earth orbit.
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Ship")
	void LoadSampleShip();

	// Evaluates mass, balance, thrust and delta-v for TestBody and stores the result in LastStats.
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Ship|Testing")
	void ComputeStats();

	// Flies the design to orbit from TestBody with the autopilot; stores the result in LastFlightReport.
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Ship|Testing")
	void RunAutopilotTest();

	UFUNCTION(BlueprintCallable, Category = "Ship")
	FProjectIShipStats EvaluateForBody(FName BodyId) const;

	UFUNCTION(BlueprintCallable, Category = "Ship")
	FProjectIFlightReport AutopilotTestForBody(FName BodyId) const;

	// C++ access to the plain ShipCore design and its evaluation.
	shipcore::ShipDesign ToCoreDesign() const;
	void FromCoreDesign(const shipcore::ShipDesign& Design);
};
