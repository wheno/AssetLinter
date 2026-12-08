// Copyright (c) 2026 Wheno

#include "AssetLinterRunner.h"

#include "AssetLinterSettings.h"
#include "LintRule.h"
#include "Rules/LintRules.h"
#include "AssetRegistry/ARFilter.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Misc/ScopedSlowTask.h"

FAssetLinterRunner::FAssetLinterRunner()
{
	ResetToDefaultRules();
}

FAssetLinterRunner::~FAssetLinterRunner() = default;

void FAssetLinterRunner::AddRule(FRuleRef Rule)
{
	Rules.Add(MoveTemp(Rule));
}

void FAssetLinterRunner::ResetToDefaultRules()
{
	Rules.Reset();
	Rules.Add(AssetLinterRules::MakeNamingConventionRule());
	Rules.Add(AssetLinterRules::MakeTextureSizeRule());
	Rules.Add(AssetLinterRules::MakeUnreferencedAssetRule());
	Rules.Add(AssetLinterRules::MakeBrokenReferenceRule());
	Rules.Add(AssetLinterRules::MakeEmptyFolderRule());
}

void FAssetLinterRunner::ClearRules()
{
	Rules.Reset();
}

void FAssetLinterRunner::GatherAssets(const UAssetLinterSettings& Settings, TArray<FAssetData>& OutAssets)
{
	OutAssets.Reset();

	IAssetRegistry* AssetRegistry = IAssetRegistry::Get();
	if (!AssetRegistry)
	{
		return;
	}

	FARFilter Filter;
	Filter.bRecursivePaths = true;
	Filter.bIncludeOnlyOnDiskAssets = true;

	for (const FString& Root : Settings.ScanRoots)
	{
		if (!Root.IsEmpty())
		{
			Filter.PackagePaths.Add(FName(*Root));
		}
	}

	if (Filter.PackagePaths.Num() == 0)
	{
		return;
	}

	AssetRegistry->GetAssets(Filter, OutAssets);

	// Redirectors only ever exist to be fixed up by the asset manager, they are not content.
	OutAssets.RemoveAll(
		[&Settings](const FAssetData& AssetData)
		{
			if (AssetData.IsRedirector())
			{
				return true;
			}

			const FString PackagePath = AssetData.PackagePath.ToString();
			for (const FString& Fragment : Settings.IgnoredPathFragments)
			{
				if (!Fragment.IsEmpty() && PackagePath.Contains(Fragment))
				{
					return true;
				}
			}

			return false;
		});
}

void FAssetLinterRunner::Run(
	const TArray<FAssetData>& InAssets,
	const UAssetLinterSettings& Settings,
	TArray<FLintResult>& OutResults,
	FLintSummary& OutSummary,
	bool bShowProgress)
{
	OutResults.Reset();
	OutSummary.Reset();
	OutSummary.ScannedAssets = InAssets.Num();

	// Enabled rules only, so disabled rules do not pay for their scan-begin work.
	TArray<FRuleRef> ActiveRules;
	ActiveRules.Reserve(Rules.Num());
	for (const FRuleRef& Rule : Rules)
	{
		if (Settings.IsRuleEnabled(Rule->GetRuleId()))
		{
			ActiveRules.Add(Rule);
		}
	}

	if (ActiveRules.Num() == 0)
	{
		return;
	}

	const int32 ProgressSteps = ActiveRules.Num() + InAssets.Num();
	FScopedSlowTask SlowTask(bShowProgress ? static_cast<float>(ProgressSteps) : 0.0f,
		NSLOCTEXT("AssetLinter", "Scanning", "Scanning assets..."),
		bShowProgress);

	for (const FRuleRef& Rule : ActiveRules)
	{
		if (bShowProgress)
		{
			SlowTask.EnterProgressFrame(1.0f, FText::Format(
				NSLOCTEXT("AssetLinter", "StartingRule", "Preparing rule: {0}"), Rule->GetDisplayName()));
		}

		Rule->OnScanBegin(InAssets, Settings);
	}

	for (const FAssetData& AssetData : InAssets)
	{
		if (bShowProgress)
		{
			SlowTask.EnterProgressFrame(1.0f, FText::Format(
				NSLOCTEXT("AssetLinter", "LintingAsset", "Checking {0}"), FText::FromString(AssetData.AssetName.ToString())));
		}

		for (const FRuleRef& Rule : ActiveRules)
		{
			Rule->LintAsset(AssetData, Settings, OutResults);
		}
	}

	for (const FRuleRef& Rule : ActiveRules)
	{
		Rule->OnScanEnd(OutResults);
	}

	for (const FLintResult& Result : OutResults)
	{
		OutSummary.Add(Result);
	}
}
