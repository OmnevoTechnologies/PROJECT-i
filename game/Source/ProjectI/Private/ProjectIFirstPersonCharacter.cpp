#include "ProjectIFirstPersonCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

AProjectIFirstPersonCharacter::AProjectIFirstPersonCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	// A person-sized capsule: 1.8 m tall, 0.7 m wide.
	GetCapsuleComponent()->InitCapsuleSize(35.0f, 90.0f);

	// The camera sits at eye height and turns with the mouse.
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0.0f, 0.0f, 70.0f));
	Camera->bUsePawnControlRotation = true;

	// The body turns left and right with the view; only the camera tilts up and down.
	bUseControllerRotationYaw = true;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	GetCharacterMovement()->JumpZVelocity = 420.0f;
	GetCharacterMovement()->AirControl = 0.3f;
}

void AProjectIFirstPersonCharacter::BuildInputAssets()
{
	if (MappingContext)
	{
		return;
	}

	MoveAction = NewObject<UInputAction>(this, TEXT("IA_Move"));
	MoveAction->ValueType = EInputActionValueType::Axis2D;
	LookAction = NewObject<UInputAction>(this, TEXT("IA_Look"));
	LookAction->ValueType = EInputActionValueType::Axis2D;
	JumpAction = NewObject<UInputAction>(this, TEXT("IA_Jump"));
	JumpAction->ValueType = EInputActionValueType::Boolean;
	RunAction = NewObject<UInputAction>(this, TEXT("IA_Run"));
	RunAction->ValueType = EInputActionValueType::Boolean;

	MappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_OnFoot"));

	// Move is a two-axis value: X = right (+) / left (-), Y = forward (+) / back (-).
	// A key press arrives on X, so forward and back are swapped onto Y, and left and back are negated.
	MappingContext->MapKey(MoveAction, EKeys::D);
	{
		FEnhancedActionKeyMapping& Mapping = MappingContext->MapKey(MoveAction, EKeys::A);
		Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(MappingContext));
	}
	{
		FEnhancedActionKeyMapping& Mapping = MappingContext->MapKey(MoveAction, EKeys::W);
		Mapping.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(MappingContext));
	}
	{
		FEnhancedActionKeyMapping& Mapping = MappingContext->MapKey(MoveAction, EKeys::S);
		Mapping.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(MappingContext));
		Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(MappingContext));
	}

	// Mouse: X turns, Y tilts. Y is flipped so that pushing the mouse forward looks up.
	{
		FEnhancedActionKeyMapping& Mapping = MappingContext->MapKey(LookAction, EKeys::Mouse2D);
		UInputModifierNegate* FlipY = NewObject<UInputModifierNegate>(MappingContext);
		FlipY->bX = false;
		FlipY->bY = true;
		FlipY->bZ = false;
		Mapping.Modifiers.Add(FlipY);
	}

	MappingContext->MapKey(JumpAction, EKeys::SpaceBar);
	MappingContext->MapKey(RunAction, EKeys::LeftShift);
}

void AProjectIFirstPersonCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	BuildInputAssets();

	if (const APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		if (const ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
			{
				Subsystem->AddMappingContext(MappingContext, 0);
			}
		}
	}

	if (UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AProjectIFirstPersonCharacter::OnMove);
		Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &AProjectIFirstPersonCharacter::OnLook);
		Input->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
		Input->BindAction(RunAction, ETriggerEvent::Started, this, &AProjectIFirstPersonCharacter::OnRunStarted);
		Input->BindAction(RunAction, ETriggerEvent::Completed, this, &AProjectIFirstPersonCharacter::OnRunStopped);
	}
}

void AProjectIFirstPersonCharacter::OnMove(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddMovementInput(GetActorForwardVector(), Axis.Y);
	AddMovementInput(GetActorRightVector(), Axis.X);
}

void AProjectIFirstPersonCharacter::OnLook(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddControllerYawInput(Axis.X * LookSensitivity);
	AddControllerPitchInput(Axis.Y * LookSensitivity);
}

void AProjectIFirstPersonCharacter::OnRunStarted(const FInputActionValue&)
{
	GetCharacterMovement()->MaxWalkSpeed = RunSpeed;
}

void AProjectIFirstPersonCharacter::OnRunStopped(const FInputActionValue&)
{
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}
