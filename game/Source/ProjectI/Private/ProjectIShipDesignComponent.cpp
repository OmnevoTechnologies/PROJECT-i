#include "ProjectIShipDesignComponent.h"

#include "ProjectIShipConvert.h"
#include "ShipCore/Catalog.h"
#include "ShipCore/FlightSim.h"

DEFINE_LOG_CATEGORY_STATIC(LogProjectIShipDesign, Log, All);

UProjectIShipDesignComponent::UProjectIShipDesignComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

shipcore::ShipDesign UProjectIShipDesignComponent::ToCoreDesign() const
{
	using namespace ProjectIConvert;
	shipcore::ShipDesign Design;
	Design.name = ToStd(ShipName);

	for (const FProjectIEngineSpec& Spec : EngineSpecs)
	{
		shipcore::EngineDesign Engine;
		Engine.name = ToStd(Spec.Name);
		Engine.injector.propellantId = ToStd(Spec.PropellantId);
		Engine.injector.materialId = ToStd(Spec.InjectorMaterial);
		Engine.injector.cstarEfficiency = Spec.CombustionEfficiency;
		Engine.chamber.materialId = ToStd(Spec.ChamberMaterial);
		Engine.chamber.throatRadius = Spec.ThroatRadiusM;
		Engine.chamber.chamberPressure = Spec.ChamberPressureMPa * 1e6;
		Engine.chamber.wallThickness = Spec.ChamberWallMM / 1000.0;
		Engine.nozzle.materialId = ToStd(Spec.NozzleMaterial);
		Engine.nozzle.expansionRatio = Spec.ExpansionRatio;
		Engine.nozzle.halfAngleDeg = Spec.NozzleHalfAngleDeg;
		Engine.nozzle.wallThickness = Spec.NozzleWallMM / 1000.0;
		Engine.pump.ratedMassFlow = Spec.PumpMassFlowKgPerS;
		Engine.pump.ratedDischargePressure = Spec.PumpPressureMPa * 1e6;
		Design.engineDesigns.push_back(Engine);
	}

	for (const FProjectIStructurePart& Part : Structures)
	{
		Design.structures.push_back({ToStd(Part.Label), ToStd(Part.Material), ToVec3(Part.PositionM), ToVec3(Part.SizeM), Part.SolidFraction});
	}

	for (const FProjectITankPart& Part : Tanks)
	{
		shipcore::TankPart Tank;
		Tank.label = ToStd(Part.Label);
		Tank.materialId = ToStd(Part.Material);
		Tank.propellantId = ToStd(Part.PropellantId);
		Tank.position = ToVec3(Part.PositionM);
		Tank.radius = Part.RadiusM;
		Tank.cylinderLength = Part.CylinderLengthM;
		Tank.wallThickness = Part.WallMM / 1000.0;
		Tank.pressure = Part.PressureMPa * 1e6;
		Tank.fillFraction = Part.FillFraction;
		Design.tanks.push_back(Tank);
	}

	for (const FProjectIEnginePart& Part : Engines)
	{
		Design.engines.push_back({ToStd(Part.Label), Part.EngineSpecIndex, ToVec3(Part.PositionM), ToVec3(Part.ThrustDirection)});
	}

	for (const FProjectIPayloadPart& Part : Payloads)
	{
		Design.payloads.push_back({ToStd(Part.Label), Part.MassKg, ToVec3(Part.PositionM)});
	}
	return Design;
}

void UProjectIShipDesignComponent::FromCoreDesign(const shipcore::ShipDesign& Design)
{
	using namespace ProjectIConvert;
	ShipName = ToFString(Design.name);
	EngineSpecs.Reset();
	Structures.Reset();
	Tanks.Reset();
	Engines.Reset();
	Payloads.Reset();

	for (const shipcore::EngineDesign& Engine : Design.engineDesigns)
	{
		FProjectIEngineSpec Spec;
		Spec.Name = ToFString(Engine.name);
		Spec.PropellantId = FName(ToFString(Engine.injector.propellantId));
		Spec.InjectorMaterial = FName(ToFString(Engine.injector.materialId));
		Spec.CombustionEfficiency = Engine.injector.cstarEfficiency;
		Spec.ChamberMaterial = FName(ToFString(Engine.chamber.materialId));
		Spec.ThroatRadiusM = Engine.chamber.throatRadius;
		Spec.ChamberPressureMPa = Engine.chamber.chamberPressure / 1e6;
		Spec.ChamberWallMM = Engine.chamber.wallThickness * 1000.0;
		Spec.NozzleMaterial = FName(ToFString(Engine.nozzle.materialId));
		Spec.ExpansionRatio = Engine.nozzle.expansionRatio;
		Spec.NozzleHalfAngleDeg = Engine.nozzle.halfAngleDeg;
		Spec.NozzleWallMM = Engine.nozzle.wallThickness * 1000.0;
		Spec.PumpMassFlowKgPerS = Engine.pump.ratedMassFlow;
		Spec.PumpPressureMPa = Engine.pump.ratedDischargePressure / 1e6;
		EngineSpecs.Add(Spec);
	}

	for (const shipcore::StructurePart& Part : Design.structures)
	{
		FProjectIStructurePart Out;
		Out.Label = ToFString(Part.label);
		Out.Material = FName(ToFString(Part.materialId));
		Out.PositionM = ToFVector(Part.position);
		Out.SizeM = ToFVector(Part.size);
		Out.SolidFraction = Part.solidFraction;
		Structures.Add(Out);
	}

	for (const shipcore::TankPart& Part : Design.tanks)
	{
		FProjectITankPart Out;
		Out.Label = ToFString(Part.label);
		Out.Material = FName(ToFString(Part.materialId));
		Out.PropellantId = FName(ToFString(Part.propellantId));
		Out.PositionM = ToFVector(Part.position);
		Out.RadiusM = Part.radius;
		Out.CylinderLengthM = Part.cylinderLength;
		Out.WallMM = Part.wallThickness * 1000.0;
		Out.PressureMPa = Part.pressure / 1e6;
		Out.FillFraction = Part.fillFraction;
		Tanks.Add(Out);
	}

	for (const shipcore::EnginePart& Part : Design.engines)
	{
		FProjectIEnginePart Out;
		Out.Label = ToFString(Part.label);
		Out.EngineSpecIndex = Part.engineDesignIndex;
		Out.PositionM = ToFVector(Part.position);
		Out.ThrustDirection = ToFVector(Part.thrustDirection);
		Engines.Add(Out);
	}

	for (const shipcore::PayloadPart& Part : Design.payloads)
	{
		FProjectIPayloadPart Out;
		Out.Label = ToFString(Part.label);
		Out.MassKg = Part.mass;
		Out.PositionM = ToFVector(Part.position);
		Payloads.Add(Out);
	}
}

void UProjectIShipDesignComponent::LoadSampleShip()
{
	FromCoreDesign(shipcore::makeSampleShip());
	ComputeStats();
}

FProjectIShipStats UProjectIShipDesignComponent::EvaluateForBody(FName BodyId) const
{
	using namespace ProjectIConvert;
	FProjectIShipStats Out;
	const shipcore::ShipStats Stats = shipcore::evaluateShip(ToCoreDesign());

	Out.bValid = Stats.valid;
	for (const std::string& Issue : Stats.issues) Out.Issues.Add(ToFString(Issue));
	for (const std::string& Warning : Stats.warnings) Out.Warnings.Add(ToFString(Warning));
	Out.DryMassKg = Stats.dryMass;
	Out.PropellantMassKg = Stats.propellantMass;
	Out.WetMassKg = Stats.wetMass;
	Out.CenterOfMassM = ToFVector(Stats.centerOfMassWet);
	Out.ThrustVacuumKN = Stats.thrustVacuum.length() / 1000.0;
	Out.IspVacuumS = Stats.ispVacuum;
	Out.DeltaVVacuumMS = Stats.deltaVVacuum;
	Out.BurnTimeS = Stats.burnTime;
	Out.ThrustTorqueKNm = Stats.thrustTorqueVacuum.length() / 1000.0;

	if (const shipcore::Body* LaunchBody = shipcore::findBody(ToStd(BodyId)))
	{
		Out.ThrustToWeight = Stats.thrustToWeight(*LaunchBody);
	}
	else
	{
		Out.Warnings.Add(FString::Printf(TEXT("Unknown body '%s': thrust-to-weight not computed."), *BodyId.ToString()));
	}
	return Out;
}

FProjectIFlightReport UProjectIShipDesignComponent::AutopilotTestForBody(FName BodyId) const
{
	using namespace ProjectIConvert;
	FProjectIFlightReport Out;
	const shipcore::Body* LaunchBody = shipcore::findBody(ToStd(BodyId));
	if (!LaunchBody)
	{
		Out.Outcome = FString::Printf(TEXT("Unknown body '%s'."), *BodyId.ToString());
		return Out;
	}

	const shipcore::ShipStats Stats = shipcore::evaluateShip(ToCoreDesign());
	const shipcore::FlightReport Report = shipcore::runAutopilotAscent(Stats, *LaunchBody, shipcore::defaultAscentProfile(*LaunchBody));
	Out.bReachedOrbit = Report.reachedOrbit;
	Out.Outcome = ToFString(Report.outcome);
	Out.TimeS = Report.time;
	Out.MaxAltitudeKm = Report.maxAltitude / 1000.0;
	Out.ApoapsisKm = Report.apoapsisAltitude / 1000.0;
	Out.PeriapsisKm = Report.periapsisAltitude / 1000.0;
	Out.PropellantRemainingKg = Report.propellantRemaining;
	return Out;
}

void UProjectIShipDesignComponent::ComputeStats()
{
	LastStats = EvaluateForBody(TestBody);
	UE_LOG(LogProjectIShipDesign, Log, TEXT("%s: %s, wet %.1f t, delta-v %.0f m/s, TWR %.2f on %s"),
		*ShipName, LastStats.bValid ? TEXT("valid") : TEXT("NOT flightworthy"),
		LastStats.WetMassKg / 1000.0, LastStats.DeltaVVacuumMS, LastStats.ThrustToWeight, *TestBody.ToString());
	for (const FString& Issue : LastStats.Issues)
	{
		UE_LOG(LogProjectIShipDesign, Warning, TEXT("  Issue: %s"), *Issue);
	}
}

void UProjectIShipDesignComponent::RunAutopilotTest()
{
	ComputeStats();
	LastFlightReport = AutopilotTestForBody(TestBody);
	UE_LOG(LogProjectIShipDesign, Log, TEXT("Autopilot test from %s: %s"), *TestBody.ToString(), *LastFlightReport.Outcome);
}
