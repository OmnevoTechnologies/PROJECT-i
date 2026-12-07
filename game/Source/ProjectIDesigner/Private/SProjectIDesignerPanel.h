#pragma once

// The designer panel (B4 stage 3), laid out in C++ with Slate so it needs no editor work.
// A styled version can replace it at B7.
#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

DECLARE_DELEGATE(FProjectIOnPanelCloseRequested);

class SProjectIDesignerPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SProjectIDesignerPanel) {}
		SLATE_EVENT(FProjectIOnPanelCloseRequested, OnCloseRequested)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual bool SupportsKeyboardFocus() const override { return true; }
	// E or Esc closes the panel.
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

private:
	FProjectIOnPanelCloseRequested OnCloseRequested;
};
