// Copyright (c) 2026 Wheno

#include "Rules/LintRules.h"

#include "AssetLinterSettings.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "UObject/TopLevelAssetPath.h"

#define LOCTEXT_NAMESPACE "AssetLinterEmptyFolderRule"

namespace
{
	/**
	 * Works on folders rather than assets, so OnScanBegin builds the folder set and LintAsset
	 * is never called. The results are emitted from OnScanEnd instead.
	 */
	class FLintRule_EmptyFolder : public FLintRule
	{
	public:
		virtual FName GetRuleId() const override
		{
			return AssetLinterRuleIds::EmptyFolder;
		}

		virtual FText GetDisplayName() const override
		{
			return LOCTEXT("RuleName", "Empty Folder");
		}

		virtual FText GetDescription() const override
		{
			return LOCTEXT("RuleDescription", "Lists content folders that contain no assets, which usually means leftover renames or imports.");
		}

		virtual ELintSeverity GetSeverity() const override
		{
			return ELintSeverity::Info;
		}

		virtual void OnScanBegin(const TArray<FAssetData>& AssetSet, const UAssetLinterSettings& Settings) override
		{
			PendingFolderResults.Reset();

			IAssetRegistry* AssetRegistry = IAssetRegistry::Get();
			if (!AssetRegistry)
			{
				return;
			}

			PendingFolderResults = BuildFolderResults(*AssetRegistry, Settings);
		}

		virtual void LintAsset(const FAssetData& AssetData, const UAssetLinterSettings& Settings, TArray<FLintResult>& OutResults) override
		{
			// Nothing to do: folder findings are produced by OnScanBegin and flushed in OnScanEnd.
		}

		virtual void OnScanEnd(TArray<FLintResult>& OutResults) override
		{
			OutResults.Append(PendingFolderResults);
			PendingFolderResults.Reset();
		}

	private:
		static TArray<FLintResult> BuildFolderResults(IAssetRegistry& AssetRegistry, const UAssetLinterSettings& Settings)
		{
			TArray<FLintResult> Results;

			for (const FString& Root : Settings.ScanRoots)
			{
				if (Root.IsEmpty())
				{
					continue;
				}

				TArray<FString> FolderPaths;
				AssetRegistry.GetSubPaths(Root, FolderPaths, /*bInRecurse*/ true);

				for (const FString& FolderPath : FolderPaths)
				{
					if (Results.Num() >= MaxReportedFolders)
					{
						return Results;
					}

					if (ShouldIgnore(FolderPath, Settings))
					{
						continue;
					}

					// A folder counts as empty only when it holds no assets directly and no
					// sub-folder holds any either, so parent folders are not reported twice.
					TArray<FAssetData> DirectAssets;
					AssetRegistry.GetAssetsByPath(FName(*FolderPath), DirectAssets, /*bRecursive*/ true);
					if (DirectAssets.Num() > 0)
					{
						continue;
					}

					Results.Add(FLintResult::MakeLocationResult(
						FolderPath,
						AssetLinterRuleIds::EmptyFolder,
						LOCTEXT("RuleName", "Empty Folder"),
						ELintSeverity::Info,
						FText::Format(LOCTEXT("Message", "Folder '{0}' contains no assets"), FText::FromString(FolderPath)),
						LOCTEXT("Detail", "Empty folders are usually left behind by moves or imports and can be deleted from the Content Browser.")));
				}
			}

			return Results;
		}

		static bool ShouldIgnore(const FString& FolderPath, const UAssetLinterSettings& Settings)
		{
			for (const FString& Fragment : Settings.IgnoredPathFragments)
			{
				if (!Fragment.IsEmpty() && FolderPath.Contains(Fragment))
				{
					return true;
				}
			}

			return false;
		}

		static constexpr int32 MaxReportedFolders = 200;

		TArray<FLintResult> PendingFolderResults;
	};
}

TSharedRef<FLintRule> AssetLinterRules::MakeEmptyFolderRule()
{
	return MakeShared<FLintRule_EmptyFolder>();
}

#undef LOCTEXT_NAMESPACE
