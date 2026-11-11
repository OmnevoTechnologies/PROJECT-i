#include "ProjectITestFlightPawn.h"

#include "ProjectIShipConvert.h"
#include "ProjectIShipDesignComponent.h"
#include "Camera/CameraComponent.h"
#include "ShipCore/Catalog.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputActionValue.h"

DEFINE_LOG_CATEGORY_STATIC(LogProjectIFlight, Log, All);

AProjectITestFlightPawn::AProjectITestFlightPawn()
{
	PrimaryActorTick.bCanEverTick = true;

	ShipMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ShipMesh"));
	ShipMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RootComponent = ShipMesh;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 4000.0f;
	CameraBoom->SetRelativeRotation(FRotator(-15.0, -90.0, 0.0));
	CameraBoom->bDoCollisionTest = false;
	CameraBoom->bEnableCameraLag = true;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);

	ShipDesign = CreateDefaultSubobject<UProjectIShipDesignComponent>(TEXT("ShipDesign"));

	AutoPossessPlayer = EAutoReceiveInput::Player0;
}

void AProjectITestFlightPawn::BeginPlay()
{
	Super::BeginPlay();
	PadLocation = GetActorLocation();
	StartFlight();
}

bool AProjectITestFlightPawn::StartFlight()
{
	Sim.Reset();
	ThrottleCommand = 0.0;
	PitchCommandDeg = 0.0;
	SetActorLocationAndRotation(PadLocation, FRotator::ZeroRotator);

	if (bUseSampleShipIfEmpty && ShipDesign->Engines.Num() == 0)
	{
		ShipDesign->LoadSampleShip();
	}

	const shipcore::Body* BodyData = shipcore::findBody(ProjectIConvert::ToStd(LaunchBody));
	if (!BodyData)
	{
		StatusText = FString::Printf(TEXT("Unknown launch body '%s'."), *LaunchBody.ToString());
		UE_LOG(LogProjectIFlight, Warning, TEXT("%s"), *StatusText);
		return false;
	}

	const shipcore::ShipStats Stats = shipcore::evaluateShip(ShipDesign->ToCoreDesign());
	if (!Stats.valid)
	{
		StatusText = TEXT("Design is not flightworthy: ") +
			(Stats.issues.empty() ? FString(TEXT("unknown issue")) : ProjectIConvert::ToFString(Stats.issues.front()));
		UE_LOG(LogProjectIFlight, Warning, TEXT("%s"), *StatusText);
		return false;
	}

	Sim = MakeUnique<shipcore::FlightSim>(Stats, *BodyData);
	UE_LOG(LogProjectIFlight, Log, TEXT("%s on the pad at %s: wet %.1f t, delta-v %.0f m/s, TWR %.2f"),
		*ShipDesign->ShipName, *LaunchBody.ToString(), Stats.wetMass / 1000.0, Stats.deltaVVacuum, Stats.thrustToWeight(*BodyData));
	UpdateStatus();
	return true;
}

void AProjectITestFlightPawn::SetThrottle(double Throttle01)
{
	ThrottleCommand = FMath::Clamp(Throttle01, 0.0, 1.0);
}

void AProjectITestFlightPawn::SetPitchDegrees(double PitchFromVerticalDeg)
{
	PitchCommandDeg = FMath::Clamp(PitchFromVerticalDeg, -90.0, 180.0);
}

void AProjectITestFlightPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Sim) return;

	Sim->setThrottle(ThrottleCommand);
	Sim->setPitch(FMath::DegreesToRadians(PitchCommandDeg));
	Sim->step(static_cast<double>(DeltaSeconds) * TimeScale);

	UpdateTransformFromSim();
	UpdateStatus();

	if (bShowDebugTelemetry && GEngine)
	{
		GEngine->AddOnScreenDebugMessage(static_cast<uint64>(GetUniqueID()), 0.0f, FColor::White, FString::Printf(
			TEXT("%s\nT+%.0f s  Alt %.2f km  Speed %.0f m/s  Vert %.0f m/s\nApo %.1f km  Peri %.1f km  Fuel %.0f%%  Throttle %.0f%%  Pitch %.0f deg"),
			*StatusText, GetMissionTimeS(), GetAltitudeKm(), GetSpeedMS(), GetVerticalSpeedMS(),
			GetApoapsisKm(), GetPeriapsisKm(), GetPropellantFraction() * 100.0, ThrottleCommand * 100.0, PitchCommandDeg));
	}
}

void AProjectITestFlightPawn::UpdateTransformFromSim()
{
	// Downrange along +X, altitude along +Z. Pitch tilts the ship's +Z axis toward +X.
	const FVector Offset(Sim->downrange() * VisualScale, 0.0, Sim->altitude() * VisualScale);
	SetActorLocationAndRotation(PadLocation + Offset, FRotator(-FMath::RadiansToDegrees(Sim->pitch()), 0.0, 0.0));
}

void AProjectITestFlightPawn::UpdateStatus()
{
	if (!Sim) return;
	if (Sim->hasCrashed())
	{
		StatusText = TEXT("CRASHED");
	}
	else if (Sim->isInStableOrbit())
	{
		StatusText = FString::Printf(TEXT("IN ORBIT around %s"), *LaunchBody.ToString());
	}
	else if (Sim->hasLanded())
	{
		StatusText = TEXT("Landed");
	}
	else if (!Sim->hasLaunched())
	{
		StatusText = TEXT("On the pad: raise throttle to launch");
	}
	else if (Sim->propellantRemaining() <= 0.0)
	{
		StatusText = TEXT("Out of propellant");
	}
	else
	{
		StatusText = TEXT("Flying");
	}
}

double AProjectITestFlightPawn::GetMissionTimeS() const { return Sim ? Sim->time() : 0.0; }
double AProjectITestFlightPawn::GetAltitudeKm() const { return Sim ? Sim->altitude() / 1000.0 : 0.0; }
double AProjectITestFlightPawn::GetSpeedMS() const { return Sim ? Sim->speed() : 0.0; }
double AProjectITestFlightPawn::GetVerticalSpeedMS() const { return Sim ? Sim->radialVelocity() : 0.0; }
double AProjectITestFlightPawn::GetApoapsisKm() const { return Sim ? Sim->apoapsisAltitude() / 1000.0 : 0.0; }
double AProjectITestFlightPawn::GetPeriapsisKm() const { return Sim ? Sim->periapsisAltitude() / 1000.0 : 0.0; }
double AProjectITestFlightPawn::GetPropellantFraction() const { return Sim ? Sim->propellantFraction() : 0.0; }
bool AProjectITestFlightPawn::IsInOrbit() const { return Sim && Sim->isInStableOrbit(); }

void AProjectITestFlightPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input)
	{
		UE_LOG(LogProjectIFlight, Error, TEXT("Enhanced Input is not the default input component; check DefaultInput.ini."));
		return;
	}
	if (ThrottleAction) Input->BindAction(ThrottleAction, ETriggerEvent::Triggered, this, &AProjectITestFlightPawn::OnThrottleInput);
	if (PitchAction) Input->BindAction(PitchAction, ETriggerEvent::Triggered, this, &AProjectITestFlightPawn::OnPitchInput);
	if (ResetAction) Input->BindAction(ResetAction, ETriggerEvent::Started, this, &AProjectITestFlightPawn::OnResetInput);
}

void AProjectITestFlightPawn::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	if (const APlayerController* PC = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			if (FlightMappingContext)
			{
				Subsystem->AddMappingContext(FlightMappingContext, 0);
			}
		}
	}
}

void AProjectITestFlightPawn::OnThrottleInput(const FInputActionValue& Value)
{
	const double Delta = static_cast<double>(Value.Get<float>()) * ThrottleRatePerSecond * GetWorld()->GetDeltaSeconds();
	SetThrottle(ThrottleCommand + Delta);
}

void AProjectITestFlightPawn::OnPitchInput(const FInputActionValue& Value)
{
	const double Delta = static_cast<double>(Value.Get<float>()) * PitchRateDegPerSecond * GetWorld()->GetDeltaSeconds();
	SetPitchDegrees(PitchCommandDeg + Delta);
}

void AProjectITestFlightPawn::OnResetInput(const FInputActionValue& /*Value*/)
{
	StartFlight();
}
