#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "ShipCore/FlightSim.h"
#include "Templates/UniquePtr.h"

#include "ProjectITestFlightPawn.generated.h"

class UProjectIShipDesignComponent;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class USpringArmComponent;
class UStaticMeshComponent;
struct FInputActionValue;

// A flyable test article. Its design comes from the attached ShipDesign component; ShipCore's
// FlightSim does the physics and this actor just follows along. The pad is at the actor's start
// location: X is downrange and Z is altitude (both scaled by VisualScale).
UCLASS()
class PROJECTI_API AProjectITestFlightPawn : public APawn
{
	GENERATED_BODY()

public:
	AProjectITestFlightPawn();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void NotifyControllerChanged() override;

	// --- Setup ---
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ProjectI")
	TObjectPtr<UProjectIShipDesignComponent> ShipDesign;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ProjectI")
	TObjectPtr<UStaticMeshComponent> ShipMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ProjectI")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ProjectI")
	TObjectPtr<UCameraComponent> Camera;

	// "earth", "moon" or "mars".
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ProjectI|Flight")
	FName LaunchBody = TEXT("moon");

	// Seconds of simulated flight per real second.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ProjectI|Flight", meta = (ClampMin = "0.1", ClampMax = "100.0"))
	double TimeScale = 1.0;

	// Unreal units per simulated metre (100 = true scale, since Unreal units are centimetres).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ProjectI|Flight", meta = (ClampMin = "0.001"))
	double VisualScale = 100.0;

	// Uses the sample ship if the design component has no parts yet.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ProjectI|Flight")
	bool bUseSampleShipIfEmpty = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ProjectI|Flight")
	bool bShowDebugTelemetry = true;

	// --- Input (assign assets created in the editor) ---
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ProjectI|Input")
	TObjectPtr<UInputMappingContext> FlightMappingContext;

	// Axis1D: + raises throttle, - lowers it.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ProjectI|Input")
	TObjectPtr<UInputAction> ThrottleAction;

	// Axis1D: + pitches toward downrange (horizontal), - back toward vertical.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ProjectI|Input")
	TObjectPtr<UInputAction> PitchAction;

	// Digital: restarts the flight on the pad.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ProjectI|Input")
	TObjectPtr<UInputAction> ResetAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ProjectI|Input")
	double ThrottleRatePerSecond = 0.5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ProjectI|Input")
	double PitchRateDegPerSecond = 10.0;

	// --- Control ---
	UFUNCTION(BlueprintCallable, Category = "ProjectI|Flight")
	bool StartFlight();

	UFUNCTION(BlueprintCallable, Category = "ProjectI|Flight")
	void SetThrottle(double Throttle01);

	UFUNCTION(BlueprintCallable, Category = "ProjectI|Flight")
	void SetPitchDegrees(double PitchFromVerticalDeg);

	// --- Telemetry (for HUD widgets) ---
	UFUNCTION(BlueprintPure, Category = "ProjectI|Telemetry")
	double GetMissionTimeS() const;

	UFUNCTION(BlueprintPure, Category = "ProjectI|Telemetry")
	double GetAltitudeKm() const;

	UFUNCTION(BlueprintPure, Category = "ProjectI|Telemetry")
	double GetSpeedMS() const;

	UFUNCTION(BlueprintPure, Category = "ProjectI|Telemetry")
	double GetVerticalSpeedMS() const;

	UFUNCTION(BlueprintPure, Category = "ProjectI|Telemetry")
	double GetApoapsisKm() const;

	UFUNCTION(BlueprintPure, Category = "ProjectI|Telemetry")
	double GetPeriapsisKm() const;

	UFUNCTION(BlueprintPure, Category = "ProjectI|Telemetry")
	double GetPropellantFraction() const;

	UFUNCTION(BlueprintPure, Category = "ProjectI|Telemetry")
	double GetThrottle() const { return ThrottleCommand; }

	UFUNCTION(BlueprintPure, Category = "ProjectI|Telemetry")
	double GetPitchDegrees() const { return PitchCommandDeg; }

	UFUNCTION(BlueprintPure, Category = "ProjectI|Telemetry")
	bool IsInOrbit() const;

	UFUNCTION(BlueprintPure, Category = "ProjectI|Telemetry")
	FString GetStatusText() const { return StatusText; }

protected:
	virtual void BeginPlay() override;

private:
	void OnThrottleInput(const FInputActionValue& Value);
	void OnPitchInput(const FInputActionValue& Value);
	void OnResetInput(const FInputActionValue& Value);
	void UpdateTransformFromSim();
	void UpdateStatus();

	TUniquePtr<shipcore::FlightSim> Sim;
	FVector PadLocation = FVector::ZeroVector;
	double ThrottleCommand = 0.0;
	double PitchCommandDeg = 0.0;
	FString StatusText;
};
