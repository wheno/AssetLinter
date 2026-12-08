// Copyright (c) 2026 Wheno

#include "Widgets/SAssetLinterPanel.h"

#include "AssetLinterRunner.h"
#include "AssetLinterSettings.h"
#include "Widgets/SAssetLintRow.h"

#include "ContentBrowserModule.h"
#include "DesktopPlatformModule.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Commands/UIAction.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "HAL/PlatformApplicationMisc.h"
#include "IContentBrowserSingleton.h"
#include "IDesktopPlatform.h"
#include "ISettingsModule.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "Styling/AppStyle.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Editor.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/SHeaderRow.h"
#include "Widgets/Views/SListView.h"

#define LOCTEXT_NAMESPACE "AssetLinterPanel"

namespace
{
	const FName ColumnSeverity(TEXT("Severity"));
	const FName ColumnAsset(TEXT("Asset"));
	const FName ColumnRule(TEXT("Rule"));
	const FName ColumnMessage(TEXT("Message"));

	FString SeverityToString(ELintSeverity Severity)
	{
		switch (Severity)
		{
		case ELintSeverity::Error:		return TEXT("Error");
		case ELintSeverity::Warning:	return TEXT("Warning");
		case ELintSeverity::Info:
		default:						return TEXT("Info");
		}
	}

	/** Quotes a CSV field and doubles embedded quotes. */
	FString CsvField(const FString& InValue)
	{
		FString Escaped = InValue;
		Escaped.ReplaceInline(TEXT("\""), TEXT("\"\""));
		Escaped.ReplaceInline(TEXT("\r\n"), TEXT(" "));
		Escaped.ReplaceInline(TEXT("\n"), TEXT(" "));
		return FString::Printf(TEXT("\"%s\""), *Escaped);
	}
}

void SAssetLinterPanel::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		SNew(SVerticalBox)

		// Toolbar
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			MakeToolbar()
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SSeparator)
		]

		// Filter row
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(6.0f, 4.0f)
		[
			MakeFilterBar()
		]

		// Results
		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		[
			MakeReportTable()
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SSeparator)
		]

		// Status bar
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(6.0f, 3.0f)
		[
			MakeStatusBar()
		]
	];
}

TSharedRef<SWidget> SAssetLinterPanel::MakeToolbar()
{
	return SNew(SHorizontalBox)

		+ SHorizontalBox::Slot()
		.AutoWidth()
		.Padding(6.0f, 4.0f, 2.0f, 4.0f)
		[
			SNew(SButton)
			.ButtonStyle(FAppStyle::Get(), "PrimaryButton")
			.ToolTipText(LOCTEXT("ScanAllTooltip", "Audit every asset under the configured content roots."))
			.OnClicked_Lambda([this]() { OnScanClicked(); return FReply::Handled(); })
			.IsEnabled_Lambda([this]() { return !IsScanning(); })
			.Content()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				.Padding(0.0f, 0.0f, 4.0f, 0.0f)
				[
					SNew(SImage).Image(FAppStyle::GetBrush("Icons.Validate"))
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock).Text(LOCTEXT("ScanAll", "Scan Project"))
				]
			]
		]

		+ SHorizontalBox::Slot()
		.AutoWidth()
		.Padding(2.0f, 4.0f)
		[
			SNew(SButton)
			.ToolTipText(LOCTEXT("ScanSelectionTooltip", "Audit only the assets selected in the Content Browser."))
			.OnClicked_Lambda([this]() { OnScanSelectionClicked(); return FReply::Handled(); })
			.IsEnabled_Lambda([this]() { return !IsScanning(); })
			[
				SNew(STextBlock).Text(LOCTEXT("ScanSelection", "Scan Selection"))
			]
		]

		+ SHorizontalBox::Slot()
		.AutoWidth()
		.Padding(2.0f, 4.0f)
		[
			SNew(SButton)
			.ToolTipText(LOCTEXT("ExportTooltip", "Save the current report as a CSV file."))
			.OnClicked_Lambda([this]() { OnExportClicked(); return FReply::Handled(); })
			.IsEnabled_Lambda([this]() { return FilteredResults.Num() > 0; })
			.Content()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				.Padding(0.0f, 0.0f, 4.0f, 0.0f)
				[
					SNew(SImage).Image(FAppStyle::GetBrush("Icons.Duplicate"))
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock).Text(LOCTEXT("Export", "Export CSV"))
				]
			]
		]

		+ SHorizontalBox::Slot()
		.FillWidth(1.0f)
		[
			SNullWidget::NullWidget
		]

		+ SHorizontalBox::Slot()
		.AutoWidth()
		.Padding(2.0f, 4.0f, 6.0f, 4.0f)
		[
			SNew(SButton)
			.ToolTipText(LOCTEXT("SettingsTooltip", "Open the Asset Linter project settings."))
			.OnClicked_Lambda([this]() { OnOpenSettingsClicked(); return FReply::Handled(); })
			.Content()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				.Padding(0.0f, 0.0f, 4.0f, 0.0f)
				[
					SNew(SImage).Image(FAppStyle::GetBrush("Icons.Settings"))
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock).Text(LOCTEXT("Settings", "Settings"))
				]
			]
		];
}

TSharedRef<SWidget> SAssetLinterPanel::MakeFilterBar()
{
	return SNew(SHorizontalBox)

		+ SHorizontalBox::Slot()
		.FillWidth(1.0f)
		.Padding(0.0f, 0.0f, 8.0f, 0.0f)
		[
			SAssignNew(SearchBox, SSearchBox)
			.HintText(LOCTEXT("SearchHint", "Filter by asset name, rule or message..."))
			.OnTextChanged(this, &SAssetLinterPanel::OnSearchTextChanged)
		]

		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(0.0f, 0.0f, 4.0f, 0.0f)
		[
			SNew(STextBlock)
			.Text(LOCTEXT("ShowLabel", "Show:"))
			.ColorAndOpacity(FSlateColor::UseSubduedForeground())
		]

		+ SHorizontalBox::Slot()
		.AutoWidth()
		[
			SNew(SCheckBox)
			.Style(FAppStyle::Get(), "ToggleButtonCheckbox")
			.IsChecked_Lambda([this]() { return GetSeverityCheckState(ELintSeverityFilter::All); })
			.OnCheckStateChanged_Lambda([this](ECheckBoxState) { OnSeverityFilterChanged(ELintSeverityFilter::All, ESelectInfo::Direct); })
			[
				SNew(STextBlock).Text(LOCTEXT("FilterAll", "All"))
			]
		]

		+ SHorizontalBox::Slot()
		.AutoWidth()
		[
			SNew(SCheckBox)
			.Style(FAppStyle::Get(), "ToggleButtonCheckbox")
			.IsChecked_Lambda([this]() { return GetSeverityCheckState(ELintSeverityFilter::WarningsAndErrors); })
			.OnCheckStateChanged_Lambda([this](ECheckBoxState) { OnSeverityFilterChanged(ELintSeverityFilter::WarningsAndErrors, ESelectInfo::Direct); })
			[
				SNew(STextBlock).Text(LOCTEXT("FilterWarnings", "Warnings +"))
			]
		]

		+ SHorizontalBox::Slot()
		.AutoWidth()
		[
			SNew(SCheckBox)
			.Style(FAppStyle::Get(), "ToggleButtonCheckbox")
			.IsChecked_Lambda([this]() { return GetSeverityCheckState(ELintSeverityFilter::ErrorsOnly); })
			.OnCheckStateChanged_Lambda([this](ECheckBoxState) { OnSeverityFilterChanged(ELintSeverityFilter::ErrorsOnly, ESelectInfo::Direct); })
			[
				SNew(STextBlock).Text(LOCTEXT("FilterErrors", "Errors"))
			]
		];
}

TSharedRef<SWidget> SAssetLinterPanel::MakeReportTable()
{
	TSharedRef<SHeaderRow> HeaderRow = SNew(SHeaderRow)
		+ SHeaderRow::Column(ColumnSeverity)
		.DefaultLabel(LOCTEXT("ColumnSeverity", "Severity"))
		.FixedWidth(90.0f)
		+ SHeaderRow::Column(ColumnAsset)
		.DefaultLabel(LOCTEXT("ColumnAsset", "Asset"))
		.FillWidth(0.35f)
		+ SHeaderRow::Column(ColumnRule)
		.DefaultLabel(LOCTEXT("ColumnRule", "Rule"))
		.FillWidth(0.20f)
		+ SHeaderRow::Column(ColumnMessage)
		.DefaultLabel(LOCTEXT("ColumnMessage", "Message"))
		.FillWidth(0.45f);

	return SNew(SOverlay)

		+ SOverlay::Slot()
		[
			SNew(SBorder)
			.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
			.Padding(0.0f)
			[
				SAssignNew(ResultsList, SListView<TSharedPtr<FLintResult>>)
				.ListItemsSource(&FilteredResults)
				.HeaderRow(HeaderRow)
				.SelectionMode(ESelectionMode::Single)
				.OnGenerateRow(this, &SAssetLinterPanel::OnGenerateRow)
				// No OnSelectionChanged: syncing the Content Browser from selection raises its window
				// and steals the second half of a double-click, so double-click-open would never fire.
				// Opening an asset is the double-click gesture.
				.OnMouseButtonDoubleClick_Lambda([this](TSharedPtr<FLintResult> Item)
				{
					OnDoubleClick(Item);
				})
			]
		]

		// Empty state sits on top of the list, which is harmless because it only shows when empty.
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text(LOCTEXT("Empty", "No results. Run a scan to audit your content."))
			.ColorAndOpacity(FSlateColor::UseSubduedForeground())
			.Visibility_Lambda([this]()
			{
				return FilteredResults.Num() == 0 ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
			})
		];
}

TSharedRef<SWidget> SAssetLinterPanel::MakeStatusBar()
{
	return SNew(SHorizontalBox)

		+ SHorizontalBox::Slot()
		.FillWidth(1.0f)
		.VAlign(VAlign_Center)
		[
			SAssignNew(StatusText, STextBlock)
			.Text(this, &SAssetLinterPanel::GetStatusText)
			.ColorAndOpacity(FSlateColor::UseSubduedForeground())
		]

		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text(LOCTEXT("DoubleClickHint", "Double-click a result to open the asset"))
			.ColorAndOpacity(FSlateColor::UseSubduedForeground())
		];
}

TSharedRef<ITableRow> SAssetLinterPanel::OnGenerateRow(TSharedPtr<FLintResult> Item, const TSharedRef<STableViewBase>& OwnerTable)
{
	return SNew(SAssetLintRow, OwnerTable)
		.LintResult(Item);
}

void SAssetLinterPanel::OnDoubleClick(TSharedPtr<FLintResult> Item)
{
	if (!Item.IsValid() || !Item->HasAsset() || !GEditor)
	{
		return;
	}

	if (UAssetEditorSubsystem* AssetEditorSubsystem = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>())
	{
		AssetEditorSubsystem->OpenEditorForAsset(Item->AssetData.GetObjectPathString());
	}
}

void SAssetLinterPanel::OnScanClicked()
{
	TArray<FAssetData> Assets;
	const UAssetLinterSettings* Settings = GetDefault<UAssetLinterSettings>();
	FAssetLinterRunner::GatherAssets(*Settings, Assets);

	if (Assets.Num() == 0)
	{
		AllResults.Reset();
		FilteredResults.Reset();
		Summary.Reset();
		if (ResultsList.IsValid())
		{
			ResultsList->RequestListRefresh();
		}
		return;
	}

	ExecuteScan(MoveTemp(Assets));
}

void SAssetLinterPanel::OnScanSelectionClicked()
{
	TArray<FAssetData> SelectedAssets;
	if (FModuleManager::Get().IsModuleLoaded("ContentBrowser"))
	{
		FContentBrowserModule& ContentBrowserModule = FModuleManager::GetModuleChecked<FContentBrowserModule>("ContentBrowser");
		ContentBrowserModule.Get().GetSelectedAssets(SelectedAssets);
	}

	// Falling back to a full scan keeps the button useful when nothing is selected.
	if (SelectedAssets.Num() == 0)
	{
		OnScanClicked();
		return;
	}

	ExecuteScan(MoveTemp(SelectedAssets));
}

void SAssetLinterPanel::ExecuteScan(TArray<FAssetData>&& AssetsToScan)
{
	// Scans run synchronously; the flag stops a second scan from starting mid-run.
	bScanning = true;
	ON_SCOPE_EXIT
	{
		bScanning = false;
	};

	const UAssetLinterSettings* Settings = GetDefault<UAssetLinterSettings>();

	FAssetLinterRunner Runner;
	TArray<FLintResult> Results;
	FLintSummary NewSummary;
	Runner.Run(AssetsToScan, *Settings, Results, NewSummary, /*bShowProgress*/ true);

	AllResults.Reset(Results.Num());
	for (FLintResult& Result : Results)
	{
		AllResults.Add(MakeShared<FLintResult>(MoveTemp(Result)));
	}

	Summary = NewSummary;
	LastScanTime = FDateTime::Now();

	ApplyFilter();

	if (ResultsList.IsValid())
	{
		ResultsList->RequestListRefresh();
	}
}

void SAssetLinterPanel::ApplyFilter()
{
	FilteredResults.Reset(AllResults.Num());

	const bool bHasSearch = !SearchText.IsEmpty();

	for (const TSharedPtr<FLintResult>& Result : AllResults)
	{
		if (!Result.IsValid())
		{
			continue;
		}

		switch (SeverityFilter)
		{
		case ELintSeverityFilter::ErrorsOnly:
			if (Result->Severity != ELintSeverity::Error)
			{
				continue;
			}
			break;
		case ELintSeverityFilter::WarningsAndErrors:
			if (Result->Severity == ELintSeverity::Info)
			{
				continue;
			}
			break;
		case ELintSeverityFilter::All:
		default:
			break;
		}

		if (bHasSearch)
		{
			const FString Haystack = FString::Printf(TEXT("%s %s %s %s"),
				*Result->GetDisplayName(),
				*Result->GetAssetPath(),
				*Result->RuleDisplayName.ToString(),
				*Result->Message.ToString());

			if (!Haystack.Contains(SearchText, ESearchCase::IgnoreCase))
			{
				continue;
			}
		}

		FilteredResults.Add(Result);
	}
}

void SAssetLinterPanel::OnSearchTextChanged(const FText& NewText)
{
	SearchText = NewText.ToString();
	ApplyFilter();
	if (ResultsList.IsValid())
	{
		ResultsList->RequestListRefresh();
	}
}

void SAssetLinterPanel::OnSeverityFilterChanged(ELintSeverityFilter NewFilter, ESelectInfo::Type SelectInfo)
{
	if (SeverityFilter == NewFilter)
	{
		return;
	}

	SeverityFilter = NewFilter;
	ApplyFilter();
	if (ResultsList.IsValid())
	{
		ResultsList->RequestListRefresh();
	}
}

ECheckBoxState SAssetLinterPanel::GetSeverityCheckState(ELintSeverityFilter Filter) const
{
	return SeverityFilter == Filter ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
}

void SAssetLinterPanel::OnExportClicked()
{
	if (FilteredResults.Num() == 0)
	{
		return;
	}

	FString DefaultPath = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("AssetLinter"));
	DefaultPath /= FDateTime::Now().ToString(TEXT("AssetLint-%Y%m%d-%H%M%S.csv"));

	TArray<FString> OutFiles;
	IDesktopPlatform* DesktopPlatform = FDesktopPlatformModule::Get();
	if (!DesktopPlatform)
	{
		return;
	}

	const void* ParentWindowHandle = FSlateApplication::Get().FindBestParentWindowHandleForDialogs(nullptr);
	const bool bSaved = DesktopPlatform->SaveFileDialog(
		ParentWindowHandle,
		LOCTEXT("ExportDialogTitle", "Export lint report").ToString(),
		FPaths::GetPath(DefaultPath),
		FPaths::GetCleanFilename(DefaultPath),
		TEXT("CSV files (*.csv)|*.csv"),
		0,
		OutFiles);

	if (!bSaved || OutFiles.Num() == 0)
	{
		return;
	}

	FString Csv = TEXT("Severity,AssetPath,AssetName,Class,Rule,Message,Detail\r\n");
	for (const TSharedPtr<FLintResult>& Result : FilteredResults)
	{
		if (!Result.IsValid())
		{
			continue;
		}

		Csv += FString::Printf(TEXT("%s,%s,%s,%s,%s,%s,%s\r\n"),
			*CsvField(SeverityToString(Result->Severity)),
			*CsvField(Result->GetAssetPath()),
			*CsvField(Result->GetDisplayName()),
			*CsvField(Result->AssetData.AssetClassPath.ToString()),
			*CsvField(Result->RuleDisplayName.ToString()),
			*CsvField(Result->Message.ToString()),
			*CsvField(Result->Detail.ToString()));
	}

	FFileHelper::SaveStringToFile(Csv, *OutFiles[0], FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

void SAssetLinterPanel::OnOpenSettingsClicked()
{
	if (ISettingsModule* SettingsModule = FModuleManager::GetModulePtr<ISettingsModule>("Settings"))
	{
		SettingsModule->ShowViewer(TEXT("Project"), TEXT("Plugins"), TEXT("AssetLinter"));
	}
}

FText SAssetLinterPanel::GetStatusText() const
{
	if (IsScanning())
	{
		return LOCTEXT("StatusScanning", "Scanning...");
	}

	if (LastScanTime.GetTicks() == 0)
	{
		return LOCTEXT("StatusIdle", "Ready.");
	}

	return FText::Format(
		LOCTEXT("StatusFormat", "Scanned {0} assets | {1} errors, {2} warnings, {3} info | showing {4}"),
		Summary.ScannedAssets,
		Summary.Errors,
		Summary.Warnings,
		Summary.Infos,
		FilteredResults.Num());
}

void SAssetLinterPanel::ScanAll()
{
	OnScanClicked();
}

void SAssetLinterPanel::ScanSelection()
{
	OnScanSelectionClicked();
}

#undef LOCTEXT_NAMESPACE
