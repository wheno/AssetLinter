// Copyright (c) 2026 Wheno

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "AssetLinterSettings.generated.h"

/** A single naming convention entry, e.g. "Blueprint" assets must start with "BP_". */
USTRUCT()
struct ASSETLINTER_API FAssetNamingRule
{
	GENERATED_BODY()

	/** Class path name of the asset class this rule applies to, e.g. /Script/Engine.Blueprint. */
	UPROPERTY(EditAnywhere, Config, Category = "Naming")
	FString ClassPath;

	/** Required prefix. Empty means "no prefix requirement". */
	UPROPERTY(EditAnywhere, Config, Category = "Naming")
	FString RequiredPrefix;

	/** Required suffix. Empty means "no suffix requirement". */
	UPROPERTY(EditAnywhere, Config, Category = "Naming")
	FString RequiredSuffix;

	FAssetNamingRule() = default;

	FAssetNamingRule(const FString& InClassPath, const FString& InPrefix, const FString& InSuffix = FString())
		: ClassPath(InClassPath)
		, RequiredPrefix(InPrefix)
		, RequiredSuffix(InSuffix)
	{
	}
};

/**
 * Project-level settings for Asset Linter.
 *
 * Editable through Project Settings > Plugins > Asset Linter.
 */
UCLASS(Config = Editor, DefaultConfig, DisplayName = "Asset Linter")
class ASSETLINTER_API UAssetLinterSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UAssetLinterSettings();

	//~ Begin UDeveloperSettings interface
	virtual FName GetContainerName() const override;
	virtual FName GetCategoryName() const override;
	virtual FName GetSectionName() const override;
	virtual FText GetSectionText() const override;
	virtual FText GetSectionDescription() const override;
	//~ End UDeveloperSettings interface

	/** Root content paths that are scanned. Sub-paths are included recursively. */
	UPROPERTY(EditAnywhere, Config, Category = "Scope", meta = (LongPackageName))
	TArray<FString> ScanRoots;

	/** Folder name fragments ignored by every rule, e.g. "__ExternalActors__". */
	UPROPERTY(EditAnywhere, Config, Category = "Scope")
	TArray<FString> IgnoredPathFragments;

	/** Asset name fragments ignored by the naming rule, e.g. "_DEPRECATED". */
	UPROPERTY(EditAnywhere, Config, Category = "Scope")
	TArray<FString> IgnoredAssetNameFragments;

	/** Naming conventions applied by the naming rule. */
	UPROPERTY(EditAnywhere, Config, Category = "Naming")
	TArray<FAssetNamingRule> NamingRules;

	/** Textures whose source width or height exceeds this value are reported. 0 disables the check. */
	UPROPERTY(EditAnywhere, Config, Category = "Textures", meta = (ClampMin = 0, ClampMax = 16384))
	int32 MaxTextureSize = 4096;

	/** Textures that are not power-of-two in both dimensions are reported. */
	UPROPERTY(EditAnywhere, Config, Category = "Textures")
	bool bRequirePowerOfTwoTextures = false;

	/** Report assets that are not referenced by any other asset. */
	UPROPERTY(EditAnywhere, Config, Category = "References")
	bool bReportUnreferencedAssets = true;

	/** Classes excluded from the unreferenced check, e.g. /Script/Engine.World. */
	UPROPERTY(EditAnywhere, Config, Category = "References")
	TArray<FString> UnreferencedExcludedClassPaths;

	/** Report asset reference edges pointing at packages that no longer exist in the project. */
	UPROPERTY(EditAnywhere, Config, Category = "References")
	bool bReportBrokenReferences = true;

	/** Per-rule enable switch keyed by the rule id. Missing entries default to enabled. */
	UPROPERTY(EditAnywhere, Config, Category = "Rules")
	TMap<FName, bool> EnabledRules;

	/** Returns true when the rule is enabled. Unknown rules default to enabled. */
	bool IsRuleEnabled(FName RuleId) const;

	/** Applies the shipped defaults. Called by the constructor so class defaults already match a sane project. */
	static void ApplyDefaultRules(UAssetLinterSettings& Settings);
};
