#include "SProjectIDesignerPanel.h"

#include "InputCoreTypes.h"
#include "ProjectIShipOnPad.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "ProjectIDesignerPanel"

namespace
{
	FSlateFontInfo Font(const char* Style, int32 Size)
	{
		return FCoreStyle::GetDefaultFontStyle(Style, Size);
	}

	const FLinearColor TextColour(0.85f, 0.85f, 0.85f);
	const FLinearColor DimColour(0.6f, 0.6f, 0.6f);
	const FLinearColor GoodColour(0.45f, 0.85f, 0.45f);
	const FLinearColor BadColour(1.0f, 0.55f, 0.35f);

	TSharedRef<SWidget> Heading(const FText& Text)
	{
		return SNew(STextBlock).Text(Text).Font(Font("Bold", 13)).ColorAndOpacity(FLinearColor::White);
	}

	// A small button with a text label.
	TSharedRef<SButton> SmallButton(const FText& Label, const FText& Tooltip, bool bEnabled, FOnClicked OnClicked)
	{
		return SNew(SButton)
			.IsEnabled(bEnabled)
			.ToolTipText(Tooltip)
			.ContentPadding(FMargin(6.0f, 1.0f))
			.OnClicked(OnClicked)
			[
				SNew(STextBlock).Text(Label).Font(Font("Bold", 10))
			];
	}
}

void SProjectIDesignerPanel::Construct(const FArguments& InArgs)
{
	Catalogue = InArgs._Catalogue;
	CatalogueErrors = InArgs._CatalogueErrors;
	Ship = InArgs._Ship;
	OnCloseRequested = InArgs._OnCloseRequested;
	if (Ship.IsValid())
	{
		Design = Ship->GetDesign();
	}

	// A panel down the left of the screen, so the ship on the pad stays in view on the right.
	ChildSlot
	.HAlign(HAlign_Left)
	.VAlign(VAlign_Fill)
	.Padding(24.0f)
	[
		SNew(SBox)
		.WidthOverride(560.0f)
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(FLinearColor(0.02f, 0.03f, 0.05f, 0.9f))
			.Padding(16.0f)
			[
				SNew(SVerticalBox)

				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock)
					.Text(LOCTEXT("Title", "Ship designer"))
					.Font(Font("Bold", 20))
					.ColorAndOpacity(FLinearColor::White)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f, 0.0f, 10.0f)
				[
					SNew(STextBlock)
					.Text(LOCTEXT("MadeUp", "These are test parts: every figure is made up, not real hardware."))
					.Font(Font("Italic", 10))
					.AutoWrapText(true)
					.ColorAndOpacity(DimColour)
				]

				// Name and save.
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 4.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 8.0f, 0.0f)
					[
						SNew(STextBlock).Text(LOCTEXT("NameLabel", "Name")).Font(Font("Bold", 12)).ColorAndOpacity(FLinearColor::White)
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f)
					[
						SAssignNew(NameBox, SEditableTextBox)
						.Text(FText::FromString(Design.Name))
						.Font(Font("Regular", 12))
						.OnTextChanged_Lambda([this](const FText& NewName)
						{
							Design.Name = NewName.ToString();
							PendingReplaceFileName.Reset();
							if (Ship.IsValid())
							{
								Ship->SetDesign(Design);
							}
						})
					]
					+ SHorizontalBox::Slot().AutoWidth().Padding(8.0f, 0.0f, 0.0f, 0.0f)
					[
						SNew(SButton)
						.Text(LOCTEXT("Save", "Save"))
						.ToolTipText(LOCTEXT("SaveTip", "Save this ship under its name"))
						.OnClicked_Lambda([this]()
						{
							OnSaveClicked();
							return FReply::Handled();
						})
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 10.0f)
				[
					SAssignNew(FileMessageText, STextBlock).Font(Font("Regular", 11)).AutoWrapText(true)
				]

				+ SVerticalBox::Slot().AutoHeight()
				[
					Heading(LOCTEXT("AddHeading", "Add a part (it goes on top)"))
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f, 0.0f, 12.0f)
				[
					SAssignNew(CatalogueList, SVerticalBox)
				]

				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f)
					[
						Heading(LOCTEXT("ShipHeading", "Your ship (top first)"))
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SAssignNew(SummaryText, STextBlock).Font(Font("Regular", 11)).ColorAndOpacity(DimColour)
					]
				]
				+ SVerticalBox::Slot().FillHeight(1.0f).Padding(0.0f, 4.0f)
				[
					SNew(SScrollBox)
					+ SScrollBox::Slot()
					[
						SAssignNew(PartList, SVerticalBox)
					]
				]

				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 8.0f)
				[
					SAssignNew(ChecksText, STextBlock).Font(Font("Regular", 11)).AutoWrapText(true)
				]

				// Saved ships.
				+ SVerticalBox::Slot().AutoHeight()
				[
					Heading(LOCTEXT("SavedHeading", "Saved ships"))
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f, 0.0f, 10.0f)
				[
					SNew(SBox)
					.MaxDesiredHeight(130.0f)
					[
						SNew(SScrollBox)
						+ SScrollBox::Slot()
						[
							SAssignNew(SavedList, SVerticalBox)
						]
					]
				]

				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SButton)
						.Text(LOCTEXT("Clear", "Remove all"))
						.ToolTipText(LOCTEXT("ClearTip", "Take every part off the ship"))
						.OnClicked_Lambda([this]()
						{
							Design.Clear();
							ApplyChange();
							return FReply::Handled();
						})
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f).HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0.0f, 0.0f, 10.0f, 0.0f)
					[
						SNew(STextBlock)
						.Text(LOCTEXT("CloseHint", "E or Esc: close"))
						.Font(Font("Regular", 11))
						.ColorAndOpacity(DimColour)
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

	RebuildCatalogueList();
	RebuildPartList();
	RebuildChecks();
	RebuildSavedList();
}

void SProjectIDesignerPanel::ShowFileMessage(const FString& Text, bool bGood)
{
	FileMessageText->SetText(FText::FromString(Text));
	FileMessageText->SetColorAndOpacity(bGood ? GoodColour : BadColour);
}

void SProjectIDesignerPanel::OnSaveClicked()
{
	const FString FileName = FProjectIShipLibrary::FileNameForShip(Design.Name);
	if (!FileName.IsEmpty() && Library.Exists(Design.Name) && PendingReplaceFileName != FileName)
	{
		PendingReplaceFileName = FileName;
		ShowFileMessage(FString::Printf(TEXT("A ship called \"%s\" is already saved. Click Save again to replace it."), *FileName), false);
		return;
	}
	PendingReplaceFileName.Reset();

	TArray<FString> Messages;
	if (Library.Save(Design, Messages))
	{
		ShowFileMessage(FString::Printf(TEXT("Saved \"%s\"."), *FileName), true);
		RebuildSavedList();
		return;
	}
	FString Text = TEXT("Not saved:");
	for (const FString& Message : Messages)
	{
		Text += TEXT("\n- ") + Message;
	}
	ShowFileMessage(Text, false);
}

void SProjectIDesignerPanel::OnLoadClicked(const FString& ShipName)
{
	PendingReplaceFileName.Reset();
	FProjectIShipDesign Loaded;
	TArray<FString> Messages;
	if (!Library.Load(ShipName, Catalogue.Get(), Loaded, Messages))
	{
		FString Text = FString::Printf(TEXT("\"%s\" could not be loaded. The physics core says:"), *ShipName);
		for (const FString& Message : Messages)
		{
			Text += TEXT("\n- ") + Message;
		}
		ShowFileMessage(Text, false);
		return;
	}

	Design = MoveTemp(Loaded);
	NameBox->SetText(FText::FromString(Design.Name));
	ApplyChange();

	FString Text = FString::Printf(TEXT("Loaded \"%s\"."), *ShipName);
	for (const FString& Message : Messages)
	{
		Text += TEXT("\n- ") + Message;
	}
	ShowFileMessage(Text, true);
}

void SProjectIDesignerPanel::RebuildSavedList()
{
	SavedList->ClearChildren();
	const TArray<FString> Names = Library.SavedShipNames();
	if (Names.Num() == 0)
	{
		SavedList->AddSlot().AutoHeight()
		[
			SNew(STextBlock).Text(LOCTEXT("NoneSaved", "None yet. Name your ship and click Save.")).Font(Font("Regular", 11)).ColorAndOpacity(DimColour)
		];
		return;
	}
	for (const FString& ShipName : Names)
	{
		SavedList->AddSlot().AutoHeight().Padding(0.0f, 1.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(FText::FromString(ShipName)).Font(Font("Regular", 11)).ColorAndOpacity(TextColour)
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SmallButton(LOCTEXT("Load", "Load"), LOCTEXT("LoadTip", "Put this saved ship on the pad (the ship there now is replaced)"), true,
					FOnClicked::CreateLambda([this, ShipName]()
					{
						OnLoadClicked(ShipName);
						return FReply::Handled();
					}))
			]
		];
	}
}

void SProjectIDesignerPanel::ApplyChange()
{
	if (Ship.IsValid())
	{
		Ship->SetDesign(Design);
	}
	RebuildPartList();
	RebuildChecks();
}

void SProjectIDesignerPanel::RebuildCatalogueList()
{
	CatalogueList->ClearChildren();

	if (!Catalogue.IsValid())
	{
		FString Reasons = TEXT("The parts catalogue could not be read:");
		for (const FString& Error : CatalogueErrors)
		{
			Reasons += TEXT("\n- ") + Error;
		}
		CatalogueList->AddSlot().AutoHeight()
		[
			SNew(STextBlock).Text(FText::FromString(Reasons)).Font(Font("Regular", 11)).AutoWrapText(true).ColorAndOpacity(BadColour)
		];
		return;
	}

	for (int32 Index = 0; Index < static_cast<int32>(Catalogue->Entries().size()); ++Index)
	{
		const FProjectICatalogueEntry& Entry = Catalogue->Entries()[Index];
		CatalogueList->AddSlot().AutoHeight().Padding(0.0f, 1.0f)
		[
			SNew(SButton)
			.ContentPadding(FMargin(8.0f, 2.0f))
			.ToolTipText(FText::Format(LOCTEXT("AddTip", "Put a {0} on top of the ship"), FText::FromString(Entry.DisplayName)))
			.OnClicked_Lambda([this, Index]()
			{
				Design.AddPart(Catalogue->Entries()[Index]);
				ApplyChange();
				return FReply::Handled();
			})
			[
				SNew(STextBlock).Text(FText::FromString(TEXT("+  ") + Entry.DisplayName)).Font(Font("Regular", 11))
			]
		];
	}
}

void SProjectIDesignerPanel::RebuildPartList()
{
	PartList->ClearChildren();

	const int32 Count = Design.Num();
	SummaryText->SetText(FText::Format(LOCTEXT("Summary", "{0} parts, {1} m tall"),
		FText::AsNumber(Count), FText::AsNumber(Design.TotalLengthM())));

	if (Count == 0)
	{
		PartList->AddSlot().AutoHeight()
		[
			SNew(STextBlock).Text(LOCTEXT("Empty", "No parts yet. Add one from the list above.")).Font(Font("Regular", 11)).ColorAndOpacity(DimColour)
		];
		return;
	}

	// Top of the ship first, so the list reads like the ship on the pad.
	for (int32 Index = Count - 1; Index >= 0; --Index)
	{
		const FProjectIDesignPart& DesignPart = Design.Parts()[Index];
		const int32 Stage = DesignPart.Part.stage;

		PartList->AddSlot().AutoHeight().Padding(0.0f, 2.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(FText::FromString(DesignPart.DisplayName)).Font(Font("Regular", 11)).ColorAndOpacity(TextColour)
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6.0f, 0.0f, 2.0f, 0.0f)
			[
				SmallButton(LOCTEXT("StageDown", "-"), LOCTEXT("StageDownTip", "Earlier stage"), Stage > 1,
					FOnClicked::CreateLambda([this, Index, Stage]()
					{
						Design.SetStage(Index, Stage - 1);
						ApplyChange();
						return FReply::Handled();
					}))
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(2.0f, 0.0f)
			[
				SNew(STextBlock)
				.Text(FText::Format(LOCTEXT("Stage", "Stage {0}"), FText::AsNumber(Stage)))
				.Font(Font("Regular", 11))
				.ColorAndOpacity(TextColour)
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(2.0f, 0.0f, 8.0f, 0.0f)
			[
				SmallButton(LOCTEXT("StageUp", "+"), LOCTEXT("StageUpTip", "Later stage"), true,
					FOnClicked::CreateLambda([this, Index, Stage]()
					{
						Design.SetStage(Index, Stage + 1);
						ApplyChange();
						return FReply::Handled();
					}))
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(1.0f, 0.0f)
			[
				SmallButton(LOCTEXT("Up", "Up"), LOCTEXT("UpTip", "Move one place towards the nose"), Index < Count - 1,
					FOnClicked::CreateLambda([this, Index]()
					{
						Design.MovePartUp(Index);
						ApplyChange();
						return FReply::Handled();
					}))
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(1.0f, 0.0f)
			[
				SmallButton(LOCTEXT("Down", "Down"), LOCTEXT("DownTip", "Move one place towards the bottom"), Index > 0,
					FOnClicked::CreateLambda([this, Index]()
					{
						Design.MovePartDown(Index);
						ApplyChange();
						return FReply::Handled();
					}))
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(1.0f, 0.0f)
			[
				SmallButton(LOCTEXT("Remove", "X"), LOCTEXT("RemoveTip", "Remove this part"), true,
					FOnClicked::CreateLambda([this, Index]()
					{
						Design.RemovePart(Index);
						ApplyChange();
						return FReply::Handled();
					}))
			]
		];
	}
}

void SProjectIDesignerPanel::RebuildChecks()
{
	const TArray<FString> Problems = Design.Validate();
	if (Problems.Num() == 0)
	{
		ChecksText->SetText(LOCTEXT("Accepted", "The physics core accepts this ship."));
		ChecksText->SetColorAndOpacity(GoodColour);
		return;
	}

	FString Text = TEXT("The physics core does not accept this ship yet:");
	for (const FString& Problem : Problems)
	{
		Text += TEXT("\n- ") + Problem;
	}
	ChecksText->SetText(FText::FromString(Text));
	ChecksText->SetColorAndOpacity(BadColour);
}

FReply SProjectIDesignerPanel::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	// While the player types a name, E is a letter, not "close".
	const bool bTypingName = NameBox.IsValid() && (NameBox->HasKeyboardFocus() || NameBox->HasFocusedDescendants());
	if ((InKeyEvent.GetKey() == EKeys::E && !bTypingName) || InKeyEvent.GetKey() == EKeys::Escape)
	{
		OnCloseRequested.ExecuteIfBound();
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
}

#undef LOCTEXT_NAMESPACE
