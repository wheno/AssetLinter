// Copyright (c) 2026 Wheno

#include "AssetLinterSettings.h"

#include "AssetRegistry/AssetData.h"

#define LOCTEXT_NAMESPACE "AssetLinterSettings"

UAssetLinterSettings::UAssetLinterSettings()
{
	ApplyDefaultRules(*this);
}

void UAssetLinterSettings::ApplyDefaultRules(UAssetLinterSettings& Settings)
{
	if (Settings.ScanRoots.Num() == 0)
	{
		Settings.ScanRoots.Add(TEXT("/Game"));
	}

	if (Settings.IgnoredPathFragments.Num() == 0)
	{
		Settings.IgnoredPathFragments = { TEXT("__ExternalActors__"), TEXT("__ExternalObjects__"), TEXT("Developers") };
	}

	if (Settings.IgnoredAssetNameFragments.Num() == 0)
	{
		Settings.IgnoredAssetNameFragments = { TEXT("_DEPRECATED"), TEXT("_OLD") };
	}

	if (Settings.NamingRules.Num() == 0)
	{
		// Class paths are written out in full so the rule keeps working when assets are
		// re-parented to a Blueprint subclass.
		Settings.NamingRules =
		{
			FAssetNamingRule(TEXT("/Script/Engine.Blueprint"), TEXT("BP_")),
			FAssetNamingRule(TEXT("/Script/Engine.Material"), TEXT("M_")),
			FAssetNamingRule(TEXT("/Script/Engine.MaterialInstanceConstant"), TEXT("MI_")),
			FAssetNamingRule(TEXT("/Script/Engine.MaterialFunction"), TEXT("MF_")),
			FAssetNamingRule(TEXT("/Script/Engine.Texture2D"), TEXT("T_")),
			FAssetNamingRule(TEXT("/Script/Engine.StaticMesh"), TEXT("SM_")),
			FAssetNamingRule(TEXT("/Script/Engine.SkeletalMesh"), TEXT("SK_")),
			FAssetNamingRule(TEXT("/Script/Engine.ParticleSystem"), TEXT("PS_")),
			FAssetNamingRule(TEXT("/Script/Engine.AnimationAsset"), TEXT("A_")),
			FAssetNamingRule(TEXT("/Script/EngineDataAsset"), TEXT("DA_")),
			FAssetNamingRule(TEXT("/Script/EngineUserDefinedStruct"), TEXT("S_")),
		};
	}

	if (Settings.UnreferencedExcludedClassPaths.Num() == 0)
	{
		Settings.UnreferencedExcludedClassPaths =
		{
			TEXT("/Script/Engine.World"),
			TEXT("/Script/Engine.MapBuildDataRegistry"),
		};
	}

	if (Settings.EnabledRules.Num() == 0)
	{
		Settings.EnabledRules.Add(TEXT("NamingConvention"), true);
		Settings.EnabledRules.Add(TEXT("TextureSize"), true);
		Settings.EnabledRules.Add(TEXT("UnreferencedAsset"), true);
		Settings.EnabledRules.Add(TEXT("BrokenReference"), true);
		Settings.EnabledRules.Add(TEXT("EmptyFolder"), true);
	}
}

bool UAssetLinterSettings::IsRuleEnabled(FName RuleId) const
{
	if (const bool* bEnabled = EnabledRules.Find(RuleId))
	{
		return *bEnabled;
	}

	return true;
}

FName UAssetLinterSettings::GetContainerName() const
{
	return FName(TEXT("Project"));
}

FName UAssetLinterSettings::GetCategoryName() const
{
	return FName(TEXT("Plugins"));
}

FName UAssetLinterSettings::GetSectionName() const
{
	return FName(TEXT("AssetLinter"));
}

FText UAssetLinterSettings::GetSectionText() const
{
	return LOCTEXT("SettingsSectionText", "Asset Linter");
}

FText UAssetLinterSettings::GetSectionDescription() const
{
	return LOCTEXT("SettingsSectionDescription", "Configure which content paths are audited and which convention rules are enforced.");
}

#undef LOCTEXT_NAMESPACE
