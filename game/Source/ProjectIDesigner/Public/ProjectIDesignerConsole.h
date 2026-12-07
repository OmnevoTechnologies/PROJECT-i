#pragma once

// The designer console on the hangar floor (B4 stage 3). Walk up to it and look at it: a prompt
// shows "E: Ship designer". E opens the designer panel with the mouse pointer; E, Esc or the
// panel's Close button closes it and the player walks on. See docs/b4-ship-designer.md.
//
// The console handles its own prompt and key, so the player character needs no designer code.
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ProjectIShipDesign.h"

#include "ProjectIDesignerConsole.generated.h"

class AProjectIShipOnPad;

class SProjectIDesignerPanel;
class SWidget;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

UCLASS()
class PROJECTIDESIGNER_API AProjectIDesignerConsole : public AActor
{
	GENERATED_BODY()

public:
	AProjectIDesignerConsole();

	// The ship the panel edits. If left empty, the first ship on a pad in the level is used.
	UPROPERTY(EditAnywhere, Category = "Designer")
	TObjectPtr<AProjectIShipOnPad> Ship;

	// How close the player's eyes must be to use the console, cm.
	UPROPERTY(EditAnywhere, Category = "Designer")
	float UseDistance = 400.0f;

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	void OpenPanel();
	void ClosePanel();
	bool IsPanelOpen() const { return PanelWidget.IsValid(); }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	// True when the player is close enough and looking at the console.
	bool IsPlayerLookingAtConsole() const;
	void OnUsePressed();
	void SetPromptVisible(bool bVisible);

	UPROPERTY(VisibleAnywhere, Category = "Designer")
	TObjectPtr<UStaticMeshComponent> Desk;

	UPROPERTY(VisibleAnywhere, Category = "Designer")
	TObjectPtr<UStaticMeshComponent> Screen;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> ShapeMaterial;

	TSharedPtr<const FProjectIPartsCatalogue> Catalogue;
	TArray<FString> CatalogueErrors;

	TSharedPtr<SWidget> PromptWidget;
	TSharedPtr<SProjectIDesignerPanel> PanelWidget;
	bool bPromptShown = false;
};
