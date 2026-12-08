// Copyright (c) 2026 Wheno

#pragma once

#include "CoreMinimal.h"
#include "LintTypes.h"

class UAssetLinterSettings;

/**
 * Base class for a single lint check.
 *
 * Rules are instantiated once per scan by the AssetLinter module and run against every
 * asset in the scan set. Keeping rules free of editor UI makes them easy to unit test and
 * lets the same rule run from a commandlet later on.
 */
class ASSETLINTER_API FLintRule
{
public:
	virtual ~FLintRule() = default;

	/** Stable identifier, also used as the settings toggle key. */
	virtual FName GetRuleId() const = 0;

	/** Localised display name shown in the report and the settings page. */
	virtual FText GetDisplayName() const = 0;

	/** One sentence description shown in the settings page. */
	virtual FText GetDescription() const { return FText::GetEmpty(); }

	/** Severity emitted by this rule. */
	virtual ELintSeverity GetSeverity() const { return ELintSeverity::Warning; }

	/**
	 * Called once before the scan starts. Rules that need to build lookup tables
	 * (e.g. reference counts) should do it here.
	 *
	 * @param AssetSet All assets that are going to be linted.
	 * @param Settings Current plugin settings.
	 */
	virtual void OnScanBegin(const TArray<FAssetData>& AssetSet, const UAssetLinterSettings& Settings) {}

	/**
	 * Lint a single asset.
	 *
	 * Rules may append more than one result per asset, but should avoid producing
	 * duplicate findings for the same problem.
	 */
	virtual void LintAsset(const FAssetData& AssetData, const UAssetLinterSettings& Settings, TArray<FLintResult>& OutResults) = 0;

	/**
	 * Called once after every asset has been linted. Rules that work on aggregates rather
	 * than individual assets (e.g. empty folders) emit their findings here.
	 */
	virtual void OnScanEnd(TArray<FLintResult>& OutResults) {}
};
