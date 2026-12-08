// Copyright (c) 2026 Wheno

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"
#include "LintTypes.h"

class SSearchBox;
class SHeaderRow;

/** Which severities the report table shows. */
enum class ELintSeverityFilter : uint8
{
	All,
	ErrorsOnly,
	WarningsAndErrors,
};

/**
 * The main Asset Linter report panel.
 *
 * Owns the scan result set and the filter state; scanning itself is delegated to
 * FAssetLinterRunner so the same code path can be reused outside the editor.
 */
class SAssetLinterPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SAssetLinterPanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Scans the configured content roots. */
	void ScanAll();

	/** Scans only the assets currently selected in the Content Browser, or all if nothing is selected. */
	void ScanSelection();

private:
	TSharedRef<SWidget> MakeToolbar();
	TSharedRef<SWidget> MakeFilterBar();
	TSharedRef<SWidget> MakeReportTable();
	TSharedRef<SWidget> MakeStatusBar();

	TSharedRef<ITableRow> OnGenerateRow(TSharedPtr<FLintResult> Item, const TSharedRef<STableViewBase>& OwnerTable);
	void OnDoubleClick(TSharedPtr<FLintResult> Item);

	void OnScanClicked();
	void OnScanSelectionClicked();
	void OnExportClicked();
	void OnOpenSettingsClicked();

	void OnSearchTextChanged(const FText& NewText);
	void OnSeverityFilterChanged(ELintSeverityFilter NewFilter, ESelectInfo::Type SelectInfo);

	/** Rebuilds FilteredResults from AllResults using the current filter. */
	void ApplyFilter();

	/** Runs the runner over the given asset set and refreshes the view. */
	void ExecuteScan(TArray<FAssetData>&& AssetsToScan);

	FText GetStatusText() const;
	bool IsScanning() const { return bScanning; }

	ECheckBoxState GetSeverityCheckState(ELintSeverityFilter Filter) const;

	// --- Results -------------------------------------------------------------
	TArray<TSharedPtr<FLintResult>> AllResults;
	TArray<TSharedPtr<FLintResult>> FilteredResults;
	FLintSummary Summary;

	// --- Filter --------------------------------------------------------------
	FString SearchText;
	ELintSeverityFilter SeverityFilter = ELintSeverityFilter::All;

	// --- Widgets -------------------------------------------------------------
	TSharedPtr<SListView<TSharedPtr<FLintResult>>> ResultsList;
	TSharedPtr<SSearchBox> SearchBox;
	TSharedPtr<STextBlock> StatusText;

	bool bScanning = false;
	FDateTime LastScanTime;
};
