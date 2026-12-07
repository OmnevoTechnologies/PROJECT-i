#pragma once

// The ship standing on the build pad (B4 stage 2). Draws the current design as simple shapes:
// cylinders for engines, tanks, payload bays and the flight computer, a cone for a nose, a small
// box for a point part (the gyro). No art: that is B7. No physics: this only draws the layout.
// See docs/b4-ship-designer.md.
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ProjectIShipDesign.h"

#include "ProjectIShipOnPad.generated.h"

class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

// How one part is drawn, relative to the bottom of the stack (the actor's location).
enum class EProjectIPartShape : uint8
{
	Cylinder,
	Cone,
	Box,
};

struct PROJECTIDESIGNER_API FProjectIPartDrawing
{
	EProjectIPartShape Shape = EProjectIPartShape::Box;
	FTransform Transform;  // relative to the actor; scale is for Unreal's 1 m basic shapes
	FLinearColor Colour;
};

namespace ProjectIDesigner
{
	// Shape, place, size and colour for a part of an upright ship standing on the actor's origin.
	PROJECTIDESIGNER_API FProjectIPartDrawing DrawingForPart(const physics_core::Part& Part);

	// Side of the box drawn for a part with no size (a point part), cm.
	constexpr double PointPartBoxCm = 50.0;

	// The design shown until the player builds one: the physics core's two-stage example ship,
	// built from the catalogue. Returns false, with reasons, if the catalogue is missing a part.
	PROJECTIDESIGNER_API bool BuildTestDesign(const FProjectIPartsCatalogue& Catalogue,
		FProjectIShipDesign& OutDesign, TArray<FString>& OutErrors);
}

UCLASS()
class PROJECTIDESIGNER_API AProjectIShipOnPad : public AActor
{
	GENERATED_BODY()

public:
	AProjectIShipOnPad();

	// Place the actor on top of the build pad: the bottom of the ship stands at its location.
	// Keep it level (no pitch or roll); the ship stands along the world's up direction.

	void SetDesign(const FProjectIShipDesign& NewDesign);
	const FProjectIShipDesign& GetDesign() const { return Design; }

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;

private:
	void LoadTestDesignIfEmpty();
	void Redraw();

	FProjectIShipDesign Design;
	bool bHasDesign = false;

	// The shapes drawn now, replaced on every redraw.
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> PartMeshes;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CylinderMesh;
	UPROPERTY()
	TObjectPtr<UStaticMesh> ConeMesh;
	UPROPERTY()
	TObjectPtr<UStaticMesh> BoxMesh;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> ShapeMaterial;
};
