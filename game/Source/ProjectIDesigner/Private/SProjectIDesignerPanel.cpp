#include "SProjectIDesignerPanel.h"

#include "InputCoreTypes.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "ProjectIDesignerPanel"

void SProjectIDesignerPanel::Construct(const FArguments& InArgs)
{
	OnCloseRequested = InArgs._OnCloseRequested;

	const FSlateFontInfo TitleFont = FCoreStyle::GetDefaultFontStyle("Bold", 20);
	const FSlateFontInfo BodyFont = FCoreStyle::GetDefaultFontStyle("Regular", 12);

	// A panel down the left of the screen, so the ship on the pad stays in view on the right.
	ChildSlot
	.HAlign(HAlign_Left)
	.VAlign(VAlign_Fill)
	.Padding(24.0f)
	[
		SNew(SBox)
		.WidthOverride(460.0f)
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(FLinearColor(0.02f, 0.03f, 0.05f, 0.88f))
			.Padding(16.0f)
			[
				SNew(SVerticalBox)

				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock)
					.Text(LOCTEXT("Title", "Ship designer"))
					.Font(TitleFont)
					.ColorAndOpacity(FLinearColor::White)
				]

				+ SVerticalBox::Slot().FillHeight(1.0f).Padding(0.0f, 12.0f)
				[
					SNew(STextBlock)
					.Text(LOCTEXT("Placeholder", "The parts list and buttons come in the next part of this stage."))
					.Font(BodyFont)
					.AutoWrapText(true)
					.ColorAndOpacity(FLinearColor(0.8f, 0.8f, 0.8f))
				]

				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(LOCTEXT("CloseHint", "E or Esc: close"))
						.Font(BodyFont)
						.ColorAndOpacity(FLinearColor(0.6f, 0.6f, 0.6f))
					]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SButton)
						.Text(LOCTEXT("Close", "Close"))
						.OnClicked_Lambda([this]()
						{
							OnCloseRequested.ExecuteIfBound();
							return FReply::Handled();
						})
					]
				]
			]
		]
	];
}

FReply SProjectIDesignerPanel::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::E || InKeyEvent.GetKey() == EKeys::Escape)
	{
		OnCloseRequested.ExecuteIfBound();
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
}

#undef LOCTEXT_NAMESPACE
