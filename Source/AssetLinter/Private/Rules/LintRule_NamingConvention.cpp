// Copyright (c) 2026 Wheno

#include "Rules/LintRules.h"

#include "AssetLinterSettings.h"
#include "AssetRegistry/AssetData.h"
#include "UObject/TopLevelAssetPath.h"

#define LOCTEXT_NAMESPACE "AssetLinterNamingRule"

namespace
{
	class FLintRule_NamingConvention : public FLintRule
	{
	public:
		virtual FName GetRuleId() const override
		{
			return AssetLinterRuleIds::NamingConvention;
		}

		virtual FText GetDisplayName() const override
		{
			return LOCTEXT("RuleName", "Naming Convention");
		}

		virtual FText GetDescription() const override
		{
			return LOCTEXT("RuleDescription", "Checks that assets use the class-specific prefixes configured in the project settings.");
		}

		virtual ELintSeverity GetSeverity() const override
		{
			return ELintSeverity::Warning;
		}

		virtual void LintAsset(const FAssetData& AssetData, const UAssetLinterSettings& Settings, TArray<FLintResult>& OutResults) override
		{
			const FString AssetName = AssetData.AssetName.ToString();

			// Skip assets explicitly exempted by the project settings.
			for (const FString& Fragment : Settings.IgnoredAssetNameFragments)
			{
				if (!Fragment.IsEmpty() && AssetName.Contains(Fragment))
				{
					return;
				}
			}

			// Blueprint assets export as /Script/Engine.Blueprint regardless of their parent,
			// so the class path is enough to pick a convention.
			const FString ClassPath = AssetData.AssetClassPath.ToString();

			for (const FAssetNamingRule& Rule : Settings.NamingRules)
			{
				if (!Rule.ClassPath.Equals(ClassPath, ESearchCase::IgnoreCase))
				{
					continue;
				}

				const bool bPrefixOk = Rule.RequiredPrefix.IsEmpty() || AssetName.StartsWith(Rule.RequiredPrefix, ESearchCase::CaseSensitive);
				const bool bSuffixOk = Rule.RequiredSuffix.IsEmpty() || AssetName.EndsWith(Rule.RequiredSuffix, ESearchCase::CaseSensitive);

				if (bPrefixOk && bSuffixOk)
				{
					// Only the first matching convention applies to an asset.
					return;
				}

				const FText Detail = FText::Format(
					LOCTEXT("DetailFormat", "Name: {0}\nExpected prefix: {1}\nExpected suffix: {2}"),
					FText::FromString(AssetName),
					Rule.RequiredPrefix.IsEmpty() ? LOCTEXT("None", "(none)") : FText::FromString(Rule.RequiredPrefix),
					Rule.RequiredSuffix.IsEmpty() ? LOCTEXT("None2", "(none)") : FText::FromString(Rule.RequiredSuffix));

				OutResults.Emplace(
					AssetData,
					GetRuleId(),
					GetDisplayName(),
					GetSeverity(),
					FText::Format(LOCTEXT("Message", "'{0}' does not follow the {1} naming convention"), FText::FromString(AssetName), FText::FromString(ClassPath)),
					Detail);

				return;
			}
		}
	};
}

TSharedRef<FLintRule> AssetLinterRules::MakeNamingConventionRule()
{
	return MakeShared<FLintRule_NamingConvention>();
}

#undef LOCTEXT_NAMESPACE
