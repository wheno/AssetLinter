// Copyright (c) 2026 Wheno

#pragma once

#include "CoreMinimal.h"
#include "LintRule.h"

/**
 * Built-in rules shipped with the plugin.
 *
 * Each rule is a plain class so third parties can register their own by calling
 * FAssetLinterModule::RegisterRule().
 */
namespace AssetLinterRules
{
	/** Enforces the per-class prefix/suffix conventions from the settings. */
	ASSETLINTER_API TSharedRef<FLintRule> MakeNamingConventionRule();

	/** Reports textures exceeding MaxTextureSize and optionally non power-of-two sizes. */
	ASSETLINTER_API TSharedRef<FLintRule> MakeTextureSizeRule();

	/** Reports assets with no referencers anywhere in content. */
	ASSETLINTER_API TSharedRef<FLintRule> MakeUnreferencedAssetRule();

	/** Reports hard references pointing at packages that are no longer in the asset registry. */
	ASSETLINTER_API TSharedRef<FLintRule> MakeBrokenReferenceRule();

	/** Reports content folders that contain no assets. */
	ASSETLINTER_API TSharedRef<FLintRule> MakeEmptyFolderRule();
}

/** Rule ids, kept in one place so settings keys and UI labels cannot drift apart. */
namespace AssetLinterRuleIds
{
	inline const FName NamingConvention(TEXT("NamingConvention"));
	inline const FName TextureSize(TEXT("TextureSize"));
	inline const FName UnreferencedAsset(TEXT("UnreferencedAsset"));
	inline const FName BrokenReference(TEXT("BrokenReference"));
	inline const FName EmptyFolder(TEXT("EmptyFolder"));
}
