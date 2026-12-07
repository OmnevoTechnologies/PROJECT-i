#include "ProjectIDesignerConsole.h"

#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProjectIShipOnPad.h"
#include "SProjectIDesignerPanel.h"
#include "Styling/CoreStyle.h"
#include "UObject/ConstructorHelpers.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "ProjectIDesignerConsole"

namespace
{
	// Colours and sizes are game display choices, not real-world figures.
	const FLinearColor DeskColour(0.10f, 0.10f, 0.12f);
	const FLinearColor ScreenColour(0.10f, 0.35f, 0.60f);

	void PaintComponent(UStaticMeshComponent* Component, UMaterialInterface* Material, const FLinearColor& Colour)
	{
		if (Component && Material)
		{
			UMaterialInstanceDynamic* Paint = UMaterialInstanceDynamic::Create(Material, Component);
			Paint->SetVectorParameterValue(TEXT("Color"), Colour);
			Component->SetMaterial(0, Paint);
		}
	}
}

AProjectIDesignerConsole::AProjectIDesignerConsole()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	ShapeMaterial = Material.Object;

	// A desk 1.2 m deep, 0.8 m wide, 1 m tall, standing on the actor's location. The player uses it
	// from its -X side, looking along +X (towards the pad).
	Desk = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Desk"));
	Desk->SetStaticMesh(Cube.Object);
	Desk->SetRelativeLocation(FVector(0.0f, 0.0f, 50.0f));
	Desk->SetRelativeScale3D(FVector(0.6f, 1.2f, 1.0f));
	SetRootComponent(Desk);

	// A screen on top, tilted back towards the player.
	Screen = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Screen"));
	Screen->SetupAttachment(Desk);
	Screen->SetStaticMesh(Cube.Object);
	Screen->SetUsingAbsoluteScale(true);
	Screen->SetRelativeLocation(FVector(17.0f, 0.0f, 75.0f));  // in the desk cube's units, before its scale
	Screen->SetRelativeRotation(FRotator(-25.0f, 0.0f, 0.0f));
	Screen->SetWorldScale3D(FVector(0.05f, 1.0f, 0.55f));
}

void AProjectIDesignerConsole::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	PaintComponent(Desk, ShapeMaterial, DeskColour);
	PaintComponent(Screen, ShapeMaterial, ScreenColour);
}

void AProjectIDesignerConsole::BeginPlay()
{
	Super::BeginPlay();

	PaintComponent(Desk, ShapeMaterial, DeskColour);
	PaintComponent(Screen, ShapeMaterial, ScreenColour);

	if (!Ship)
	{
		for (TActorIterator<AProjectIShipOnPad> It(GetWorld()); It; ++It)
		{
			Ship = *It;
			break;
		}
	}

	if (APlayerController* Player = GetWorld()->GetFirstPlayerController())
	{
		EnableInput(Player);
		if (InputComponent)
		{
			InputComponent->BindKey(EKeys::E, IE_Pressed, this, &AProjectIDesignerConsole::OnUsePressed);
		}
	}

	PromptWidget =
		SNew(SBox)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(0.0f, 0.0f, 0.0f, 160.0f))
		.Visibility(EVisibility::HitTestInvisible)
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f))
			.Padding(FMargin(14.0f, 8.0f))
			[
				SNew(STextBlock)
				.Text(LOCTEXT("Prompt", "E: Ship designer"))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
				.ColorAndOpacity(FLinearColor::White)
			]
		];
}

void AProjectIDesignerConsole::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClosePanel();
	SetPromptVisible(false);
	PromptWidget.Reset();
	Super::EndPlay(EndPlayReason);
}

void AProjectIDesignerConsole::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	SetPromptVisible(!IsPanelOpen() && IsPlayerLookingAtConsole());
}

bool AProjectIDesignerConsole::IsPlayerLookingAtConsole() const
{
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (!Player || !Player->GetPawn())
	{
		return false;
	}

	FVector Eye;
	FRotator View;
	Player->GetPlayerViewPoint(Eye, View);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(ProjectIDesignerConsoleLook), false, Player->GetPawn());
	FHitResult Hit;
	const FVector End = Eye + View.Vector() * UseDistance;
	return GetWorld()->LineTraceSingleByChannel(Hit, Eye, End, ECC_Visibility, Params) && Hit.GetActor() == this;
}

void AProjectIDesignerConsole::OnUsePressed()
{
	if (!IsPanelOpen() && IsPlayerLookingAtConsole())
	{
		OpenPanel();
	}
}

void AProjectIDesignerConsole::SetPromptVisible(bool bVisible)
{
	UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (!Viewport || !PromptWidget.IsValid() || bVisible == bPromptShown)
	{
		return;
	}
	if (bVisible)
	{
		Viewport->AddViewportWidgetContent(PromptWidget.ToSharedRef(), 10);
	}
	else
	{
		Viewport->RemoveViewportWidgetContent(PromptWidget.ToSharedRef());
	}
	bPromptShown = bVisible;
}

void AProjectIDesignerConsole::OpenPanel()
{
	UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (IsPanelOpen() || !Viewport || !Player)
	{
		return;
	}

	SetPromptVisible(false);
	if (!Catalogue.IsValid())
	{
		// Read on first use, so a fixed catalogue file is picked up by the next Play.
		CatalogueErrors.Reset();
		TSharedPtr<FProjectIPartsCatalogue> Loaded = MakeShared<FProjectIPartsCatalogue>();
		if (Loaded->LoadFromFile(FProjectIPartsCatalogue::DefaultPath(), CatalogueErrors))
		{
			Catalogue = Loaded;
		}
	}

	PanelWidget = SNew(SProjectIDesignerPanel)
		.Catalogue(Catalogue)
		.CatalogueErrors(CatalogueErrors)
		.Ship(Ship.Get())
		.OnCloseRequested(FProjectIOnPanelCloseRequested::CreateUObject(this, &AProjectIDesignerConsole::ClosePanel));
	Viewport->AddViewportWidgetContent(PanelWidget.ToSharedRef(), 20);

	// The mouse drives the panel; the player stops walking and looking around.
	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(PanelWidget);
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
	Player->SetInputMode(Mode);
	Player->SetShowMouseCursor(true);
}

void AProjectIDesignerConsole::ClosePanel()
{
	if (!IsPanelOpen())
	{
		return;
	}

	if (UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr)
	{
		Viewport->RemoveViewportWidgetContent(PanelWidget.ToSharedRef());
	}
	PanelWidget.Reset();

	if (APlayerController* Player = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
	{
		Player->SetInputMode(FInputModeGameOnly());
		Player->SetShowMouseCursor(false);
	}
}

#undef LOCTEXT_NAMESPACE
