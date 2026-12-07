#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"

#include "ProjectIFirstPersonCharacter.generated.h"

class UCameraComponent;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

// The player on foot: walks around the hangar and looks through their own eyes.
//
// Controls (built in code, so no input assets are needed):
//   W A S D  move        Mouse  look
//   Space    jump        Left Shift (hold)  run
//
// This is a game-side convenience only. It has nothing to do with flight: ships are flown by the
// physics core, never by a character class.
UCLASS()
class PROJECTI_API AProjectIFirstPersonCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AProjectIFirstPersonCharacter();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> Camera;

	// Speeds in Unreal units (centimetres per second). The hangar is very large, so running is fast.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float WalkSpeed = 500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float RunSpeed = 1500.0f;

	// Degrees of turn per unit of mouse movement.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float LookSensitivity = 0.5f;

protected:
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

private:
	void BuildInputAssets();

	void OnMove(const FInputActionValue& Value);
	void OnLook(const FInputActionValue& Value);
	void OnRunStarted(const FInputActionValue& Value);
	void OnRunStopped(const FInputActionValue& Value);

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> MappingContext;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> RunAction;
};
