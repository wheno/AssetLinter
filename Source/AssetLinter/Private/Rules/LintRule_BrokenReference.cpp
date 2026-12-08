// Copyright (c) 2026 Wheno

#include "Rules/LintRules.h"

#include "AssetLinterSettings.h"
#include "AssetRegistry/AssetIdentifier.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "UObject/TopLevelAssetPath.h"

#define LOCTEXT_NAMESPACE "AssetLinterBrokenReferenceRule"

namespace
{
	class FLintRule_BrokenReference : public FLintRule
	{
	public:
		virtual FName GetRuleId() const override
		{
			return AssetLinterRuleIds::BrokenReference;
		}

		virtual FText GetDisplayName() const override
		{
			return LOCTEXT("RuleName", "Broken Reference");
		}

		virtual FText GetDescription() const override
		{
			return LOCTEXT("RuleDescription", "Finds hard references to packages that were deleted or renamed without a redirector.");
		}

		virtual ELintSeverity GetSeverity() const override
		{
			return ELintSeverity::Error;
		}

		virtual void LintAsset(const FAssetData& AssetData, const UAssetLinterSettings& Settings, TArray<FLintResult>& OutResults) override
		{
			if (!Settings.bReportBrokenReferences)
			{
				return;
			}

			IAssetRegistry* AssetRegistry = IAssetRegistry::Get();
			if (!AssetRegistry)
			{
				return;
			}

			TArray<FAssetIdentifier> Dependencies;
			AssetRegistry->GetDependencies(
				FAssetIdentifier(AssetData.PackageName),
				Dependencies,
				UE::AssetRegistry::EDependencyCategory::Package);

			int32 MissingCount = 0;
			FString MissingList;
			for (const FAssetIdentifier& Dependency : Dependencies)
			{
				if (Dependency.PackageName.IsNone())
				{
					continue;
				}

				// Packages can be legitimately absent from the registry when they live in an
				// unloaded plugin, so only count references that are not resolvable at all.
				TArray<FAssetData> PackageAssets;
				if (AssetRegistry->GetAssetsByPackageName(Dependency.PackageName, PackageAssets))
				{
					continue;
				}

				++MissingCount;
				if (MissingCount <= 5)
				{
					if (!MissingList.IsEmpty())
					{
						MissingList += TEXT("\n");
					}
					MissingList += Dependency.PackageName.ToString();
				}
			}

			if (MissingCount == 0)
			{
				return;
			}

			if (MissingCount > 5)
			{
				MissingList += FString::Printf(TEXT("\n... and %d more"), MissingCount - 5);
			}

			OutResults.Emplace(
				AssetData,
				GetRuleId(),
				GetDisplayName(),
				GetSeverity(),
				FText::Format(LOCTEXT("Message", "Asset has {0} unresolved package reference(s)"), MissingCount),
				FText::FromString(MissingList));
		}
	};
}

TSharedRef<FLintRule> AssetLinterRules::MakeBrokenReferenceRule()
{
	return MakeShared<FLintRule_BrokenReference>();
}

#undef LOCTEXT_NAMESPACE
