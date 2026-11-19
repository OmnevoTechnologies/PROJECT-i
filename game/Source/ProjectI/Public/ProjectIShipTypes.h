#pragma once

#include "CoreMinimal.h"

#include "ProjectIShipTypes.generated.h"

// Editor- and Blueprint-facing mirrors of the ShipCore design types.
// Units are written into every name: designs are in metres (not Unreal centimetres).

USTRUCT(BlueprintType)
struct FProjectIEngineSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Engine")
	FString Name = TEXT("Engine");

	// Injector: decides which propellant the engine burns and how well it burns it.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Engine|Injector")
	FName PropellantId = TEXT("kerolox");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Engine|Injector")
	FName InjectorMaterial = TEXT("inconel718");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Engine|Injector", meta = (ClampMin = "0.8", ClampMax = "1.0"))
	double CombustionEfficiency = 0.97;

	// Combustion chamber.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Engine|Chamber")
	FName ChamberMaterial = TEXT("grcop42");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Engine|Chamber", meta = (ClampMin = "0.01"))
	double ThroatRadiusM = 0.13;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Engine|Chamber", meta = (ClampMin = "0.1"))
	double ChamberPressureMPa = 9.7;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Engine|Chamber", meta = (ClampMin = "0.1"))
	double ChamberWallMM = 20.0;

	// Nozzle.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Engine|Nozzle")
	FName NozzleMaterial = TEXT("inconel718");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Engine|Nozzle", meta = (ClampMin = "1.0"))
	double ExpansionRatio = 16.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Engine|Nozzle", meta = (ClampMin = "5.0", ClampMax = "40.0"))
	double NozzleHalfAngleDeg = 15.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Engine|Nozzle", meta = (ClampMin = "0.1"))
	double NozzleWallMM = 4.0;

	// Turbopump.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Engine|Turbopump", meta = (ClampMin = "0.0"))
	double PumpMassFlowKgPerS = 330.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Engine|Turbopump", meta = (ClampMin = "0.0"))
	double PumpPressureMPa = 14.0;
};

USTRUCT(BlueprintType)
struct FProjectIStructurePart
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part")
	FString Label;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part")
	FName Material = TEXT("al2219");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part")
	FVector PositionM = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part")
	FVector SizeM = FVector(1.0, 1.0, 1.0);

	// 1 = solid block; 0.05 = light truss; 0.0025 = thin skin.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	double SolidFraction = 1.0;
};

USTRUCT(BlueprintType)
struct FProjectITankPart
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part")
	FString Label;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part")
	FName Material = TEXT("al2219");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part")
	FName PropellantId = TEXT("kerolox");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part")
	FVector PositionM = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part", meta = (ClampMin = "0.1"))
	double RadiusM = 1.5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part", meta = (ClampMin = "0.0"))
	double CylinderLengthM = 4.7;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part", meta = (ClampMin = "0.1"))
	double WallMM = 4.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part", meta = (ClampMin = "0.0"))
	double PressureMPa = 0.3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	double FillFraction = 1.0;
};

USTRUCT(BlueprintType)
struct FProjectIEnginePart
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part")
	FString Label;

	// Index into the ship's EngineSpecs list.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part", meta = (ClampMin = "0"))
	int32 EngineSpecIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part")
	FVector PositionM = FVector::ZeroVector;

	// Direction the engine pushes the ship; +Z is up the ship's long axis.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part")
	FVector ThrustDirection = FVector(0.0, 0.0, 1.0);
};

USTRUCT(BlueprintType)
struct FProjectIPayloadPart
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part")
	FString Label;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part", meta = (ClampMin = "0.0"))
	double MassKg = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part")
	FVector PositionM = FVector::ZeroVector;
};

USTRUCT(BlueprintType)
struct FProjectIShipStats
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	bool bValid = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	TArray<FString> Issues;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	TArray<FString> Warnings;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	double DryMassKg = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	double PropellantMassKg = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	double WetMassKg = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	FVector CenterOfMassM = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	double ThrustVacuumKN = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	double IspVacuumS = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	double DeltaVVacuumMS = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	double BurnTimeS = 0.0;

	// Liftoff thrust-to-weight on the body the stats were computed for.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	double ThrustToWeight = 0.0;

	// Off-centre thrust torque; above zero means the ship spins under thrust.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	double ThrustTorqueKNm = 0.0;
};

USTRUCT(BlueprintType)
struct FProjectIFlightReport
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Flight")
	bool bReachedOrbit = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Flight")
	FString Outcome;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Flight")
	double TimeS = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Flight")
	double MaxAltitudeKm = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Flight")
	double ApoapsisKm = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Flight")
	double PeriapsisKm = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Flight")
	double PropellantRemainingKg = 0.0;
};
