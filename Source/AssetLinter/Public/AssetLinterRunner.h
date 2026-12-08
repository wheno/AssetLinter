// Copyright (c) 2026 Wheno

#pragma once

#include "CoreMinimal.h"
#include "LintTypes.h"

class FLintRule;
class UAssetLinterSettings;

/**
 * Runs the configured rules over a set of assets.
 *
 * The runner owns no UI and no module state, which keeps it usable from an editor
 * commandlet or an automation test as well as from the report panel.
 */
class ASSETLINTER_API FAssetLinterRunner
{
public:
	using FRuleRef = TSharedRef<FLintRule>;

	FAssetLinterRunner();
	~FAssetLinterRunner();

	/** Appends a rule to the run set. Order only affects the order results are produced in. */
	void AddRule(FRuleRef Rule);

	/** Replaces the rule set with the built-in rules. */
	void ResetToDefaultRules();

	/** Removes every rule. */
	void ClearRules();

	const TArray<FRuleRef>& GetRules() const { return Rules; }

	/**
	 * Collects the assets covered by the settings' ScanRoots.
	 *
	 * Assets in ignored folders are filtered out here so individual rules do not have to
	 * repeat the check.
	 */
	static void GatherAssets(const UAssetLinterSettings& Settings, TArray<FAssetData>& OutAssets);

	/**
	 * Runs every enabled rule across InAssets.
	 *
	 * @param InAssets       Assets to lint, normally from GatherAssets.
	 * @param Settings       Rule configuration.
	 * @param OutResults     Receives every finding, unsorted.
	 * @param OutSummary     Receives counts for the status bar.
	 * @param bShowProgress  When true a slow task dialog is shown. Disable for tests.
	 */
	void Run(
		const TArray<FAssetData>& InAssets,
		const UAssetLinterSettings& Settings,
		TArray<FLintResult>& OutResults,
		FLintSummary& OutSummary,
		bool bShowProgress = true);

private:
	TArray<FRuleRef> Rules;
};
