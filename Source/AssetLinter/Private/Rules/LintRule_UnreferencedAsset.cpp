// Copyright (c) 2026 Wheno

#include "Rules/LintRules.h"

#include "AssetLinterSettings.h"
#include "AssetRegistry/AssetIdentifier.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "UObject/TopLevelAssetPath.h"

#define LOCTEXT_NAMESPACE "AssetLinterUnreferencedRule"

namespace
{
	class FLintRule_UnreferencedAsset : public FLintRule
	{
	public:
		virtual FName GetRuleId() const override
		{
			return AssetLinterRuleIds::UnreferencedAsset;
		}

		virtual FText GetDisplayName() const override
		{
			return LOCTEXT("RuleName", "Unreferenced Asset");
		}

		virtual FText GetDescription() const override
		{
			return LOCTEXT("RuleDescription", "Finds assets that nothing else references, with map and primary asset classes excluded.");
		}

		virtual ELintSeverity GetSeverity() const override
		{
			return ELintSeverity::Info;
		}

		virtual void OnScanBegin(const TArray<FAssetData>& AssetSet, const UAssetLinterSettings& Settings) override
		{
			ExcludedClassPaths.Reset();
			for (const FString& ClassPath : Settings.UnreferencedExcludedClassPaths)
			{
				ExcludedClassPaths.Add(ClassPath);
			}

			// Referencer lookups are only meaningful against a fully gathered registry.
			if (IAssetRegistry* AssetRegistry = IAssetRegistry::Get())
			{
				AssetRegistry->WaitForCompletion();
			}
		}

		virtual void LintAsset(const FAssetData& AssetData, const UAssetLinterSettings& Settings, TArray<FLintResult>& OutResults) override
		{
			if (!Settings.bReportUnreferencedAssets)
			{
				return;
			}

			const FString ClassPath = AssetData.AssetClassPath.ToString();
			if (ExcludedClassPaths.Contains(ClassPath))
			{
				return;
			}

			IAssetRegistry* AssetRegistry = IAssetRegistry::Get();
			if (!AssetRegistry)
			{
				return;
			}

			TArray<FAssetIdentifier> Referencers;
			AssetRegistry->GetReferencers(
				FAssetIdentifier(AssetData.PackageName),
				Referencers,
				UE::AssetRegistry::EDependencyCategory::Package);

			// An asset that only references itself is still unused.
			const bool bHasExternalReferencer = Referencers.ContainsByPredicate(
				[&AssetData](const FAssetIdentifier& Referencer)
				{
					return Referencer.PackageName != AssetData.PackageName;
				});

			if (bHasExternalReferencer)
			{
				return;
			}

			OutResults.Emplace(
				AssetData,
				GetRuleId(),
				GetDisplayName(),
				GetSeverity(),
				LOCTEXT("Message", "Asset is not referenced by any other package"),
				LOCTEXT("Detail", "Safe to delete if nothing loads it at runtime through a string path or soft reference outside the asset registry."));
		}

	private:
		TSet<FString> ExcludedClassPaths;
	};
}

TSharedRef<FLintRule> AssetLinterRules::MakeUnreferencedAssetRule()
{
	return MakeShared<FLintRule_UnreferencedAsset>();
}

#undef LOCTEXT_NAMESPACE
