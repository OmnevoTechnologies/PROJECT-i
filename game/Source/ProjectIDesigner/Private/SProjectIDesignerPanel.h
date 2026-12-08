#pragma once

// The designer panel (B4 stage 3), laid out in C++ with Slate so it needs no editor work.
// A styled version can replace it at B7.
//
// Left: the parts catalogue (click a part to put it on top of the ship). Below: the ship's parts,
// top of the ship first, each with stage -/+, up, down and remove. Every change goes straight to the
// ship on the pad. The physics core's checks are shown at the bottom. Ships are named, saved and
// loaded through FProjectIShipLibrary (B4 stage 4).
#include "CoreMinimal.h"
#include "ProjectIShipDesign.h"
#include "ProjectIShipLibrary.h"
#include "Widgets/SCompoundWidget.h"

class AProjectIShipOnPad;
class SEditableTextBox;
class SVerticalBox;
class STextBlock;

DECLARE_DELEGATE(FProjectIOnPanelCloseRequested);

class SProjectIDesignerPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SProjectIDesignerPanel) {}
		// The parts the player can pick. Null if the catalogue could not be read.
		SLATE_ARGUMENT(TSharedPtr<const FProjectIPartsCatalogue>, Catalogue)
		// Why the catalogue could not be read, if it could not.
		SLATE_ARGUMENT(TArray<FString>, CatalogueErrors)
		// The ship the panel edits.
		SLATE_ARGUMENT(TWeakObjectPtr<AProjectIShipOnPad>, Ship)
		SLATE_EVENT(FProjectIOnPanelCloseRequested, OnCloseRequested)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual bool SupportsKeyboardFocus() const override { return true; }
	// E or Esc closes the panel.
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

private:
	// After every change: send the design to the ship on the pad, rebuild the part list and checks.
	void ApplyChange();
	void RebuildCatalogueList();
	void RebuildPartList();
	void RebuildChecks();
	void RebuildSavedList();
	void OnSaveClicked();
	void OnLoadClicked(const FString& ShipName);
	void ShowFileMessage(const FString& Text, bool bGood);

	TSharedPtr<const FProjectIPartsCatalogue> Catalogue;
	TArray<FString> CatalogueErrors;
	TWeakObjectPtr<AProjectIShipOnPad> Ship;
	FProjectIShipDesign Design;
	FProjectIOnPanelCloseRequested OnCloseRequested;

	TSharedPtr<SVerticalBox> CatalogueList;
	TSharedPtr<SVerticalBox> PartList;
	TSharedPtr<STextBlock> SummaryText;
	TSharedPtr<STextBlock> ChecksText;
	TSharedPtr<SEditableTextBox> NameBox;
	TSharedPtr<SVerticalBox> SavedList;
	TSharedPtr<STextBlock> FileMessageText;

	FProjectIShipLibrary Library;
	// Set after a first Save onto a name already saved; a second Save replaces it.
	FString PendingReplaceFileName;
};
