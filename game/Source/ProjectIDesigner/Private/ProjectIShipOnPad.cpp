#include "ProjectIShipOnPad.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProjectIPhysicsAdapter.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// Colours are a game display choice (not real-world figures).
	FLinearColor ColourForType(physics_core::PartType Type)
	{
		switch (Type)
		{
		case physics_core::PartType::Engine:         return FLinearColor(0.12f, 0.12f, 0.14f);  // dark grey
		case physics_core::PartType::Tank:           return FLinearColor(0.85f, 0.85f, 0.82f);  // off-white
		case physics_core::PartType::PayloadBay:     return FLinearColor(0.25f, 0.45f, 0.80f);  // blue
		case physics_core::PartType::FlightComputer: return FLinearColor(0.15f, 0.55f, 0.25f);  // green
		case physics_core::PartType::Imu:            return FLinearColor(0.95f, 0.80f, 0.10f);  // yellow
		case physics_core::PartType::Structure:
		default:                                     return FLinearColor(0.70f, 0.12f, 0.10f);  // red
		}
	}
}

namespace ProjectIDesigner
{
	FProjectIPartDrawing DrawingForPart(const physics_core::Part& Part)
	{
		FProjectIPartDrawing Drawing;
		Drawing.Colour = ColourForType(Part.type);

		const bool bIsPoint = Part.length <= 0.0 || Part.radius <= 0.0;
		if (bIsPoint)
		{
			Drawing.Shape = EProjectIPartShape::Box;
		}
		else if (Part.type == physics_core::PartType::Structure)
		{
			Drawing.Shape = EProjectIPartShape::Cone;
		}
		else
		{
			Drawing.Shape = EProjectIPartShape::Cylinder;
		}

		// Where the part's centre is, relative to the bottom of the stack (all conversion in the adapter).
		const FVector Centre = ProjectIPhysics::UprightShipPointToUnreal(Part.position, FVector::ZeroVector);

		// Unreal's basic shapes stand along their own Z; a part lies along its own +X.
		const FQuat ShapeToPart = FQuat::FindBetweenNormals(FVector::UpVector, FVector::ForwardVector);
		const FQuat Rotation = ProjectIPhysics::UprightShipPartRotationToUnreal(Part.orientation) * ShapeToPart;

		// The basic shapes are 1 m across and 1 m tall, so scale 1 = 1 m.
		const FVector Scale = bIsPoint
			? FVector(PointPartBoxCm / 100.0)
			: FVector(2.0 * Part.radius, 2.0 * Part.radius, Part.length);

		Drawing.Transform = FTransform(Rotation, Centre, Scale);
		return Drawing;
	}

	bool BuildTestDesign(const FProjectIPartsCatalogue& Catalogue, FProjectIShipDesign& OutDesign, TArray<FString>& OutErrors)
	{
		// The physics core's example ship (physics-core/examples/two-stage-test-ship.json), bottom first.
		struct FStep { const TCHAR* CatalogueId; int32 Stage; };
		static const FStep Steps[] = {
			{TEXT("test-engine-large"), 1},
			{TEXT("test-tank-large"), 1},
			{TEXT("test-engine-small"), 2},
			{TEXT("test-tank-small"), 2},
			{TEXT("test-flight-computer"), 2},
			{TEXT("test-gyro-perfect"), 2},
			{TEXT("test-payload-bay"), 2},
			{TEXT("test-nose-cone"), 2},
		};

		OutDesign.Clear();
		OutDesign.Name = TEXT("Test ship");
		for (const FStep& Step : Steps)
		{
			const FProjectICatalogueEntry* Entry = Catalogue.Find(Step.CatalogueId);
			if (!Entry)
			{
				OutErrors.Add(FString::Printf(TEXT("the parts catalogue has no part %s"), Step.CatalogueId));
				continue;
			}
			OutDesign.SetStage(OutDesign.AddPart(*Entry), Step.Stage);
		}
		return OutErrors.Num() == 0;
	}
}

AProjectIShipOnPad::AProjectIShipOnPad()
{
	PrimaryActorTick.bCanEverTick = false;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("ShipOrigin"));
	Root->SetMobility(EComponentMobility::Movable);
	SetRootComponent(Root);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	CylinderMesh = Cylinder.Object;
	ConeMesh = Cone.Object;
	BoxMesh = Cube.Object;
	ShapeMaterial = Material.Object;
}

void AProjectIShipOnPad::SetDesign(const FProjectIShipDesign& NewDesign)
{
	Design = NewDesign;
	bHasDesign = true;
	Redraw();
}

void AProjectIShipOnPad::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	LoadTestDesignIfEmpty();
	Redraw();
}

void AProjectIShipOnPad::BeginPlay()
{
	Super::BeginPlay();
	// The play copy of the level does not carry the design (it is not an Unreal property), so draw
	// it again here. Redraw replaces the shapes copied from the editor.
	LoadTestDesignIfEmpty();
	Redraw();
}

void AProjectIShipOnPad::LoadTestDesignIfEmpty()
{
	if (!bHasDesign)
	{
		FProjectIPartsCatalogue Catalogue;
		TArray<FString> Errors;
		if (!Catalogue.LoadFromFile(FProjectIPartsCatalogue::DefaultPath(), Errors)
			|| !ProjectIDesigner::BuildTestDesign(Catalogue, Design, Errors))
		{
			for (const FString& Error : Errors)
			{
				UE_LOG(LogTemp, Error, TEXT("Ship on the pad: %s"), *Error);
			}
		}
		bHasDesign = true;
	}
}

void AProjectIShipOnPad::Redraw()
{
	for (UStaticMeshComponent* Old : PartMeshes)
	{
		if (IsValid(Old))
		{
			Old->DestroyComponent();
		}
	}
	PartMeshes.Reset();

	for (const FProjectIDesignPart& DesignPart : Design.Parts())
	{
		const FProjectIPartDrawing Drawing = ProjectIDesigner::DrawingForPart(DesignPart.Part);

		UStaticMesh* Mesh = Drawing.Shape == EProjectIPartShape::Cylinder ? CylinderMesh.Get()
			: Drawing.Shape == EProjectIPartShape::Cone ? ConeMesh.Get()
			: BoxMesh.Get();

		UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(this);
		Component->CreationMethod = EComponentCreationMethod::UserConstructionScript;
		Component->SetMobility(EComponentMobility::Movable);
		Component->SetStaticMesh(Mesh);
		Component->SetRelativeTransform(Drawing.Transform);
		Component->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(ShapeMaterial, Component);
		Material->SetVectorParameterValue(TEXT("Color"), Drawing.Colour);
		Component->SetMaterial(0, Material);
		Component->SetupAttachment(GetRootComponent());
		Component->RegisterComponent();
		PartMeshes.Add(Component);
	}
}
