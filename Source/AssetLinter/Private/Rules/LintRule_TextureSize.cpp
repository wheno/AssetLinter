// Copyright (c) 2026 Wheno

#include "Rules/LintRules.h"

#include "AssetLinterSettings.h"
#include "AssetRegistry/AssetData.h"
#include "UObject/TopLevelAssetPath.h"

#define LOCTEXT_NAMESPACE "AssetLinterTextureSizeRule"

namespace
{
	/** Parses the "Dimensions" registry tag that UTexture2D writes as "1024x512". */
	bool ParseTextureDimensions(const FAssetData& AssetData, int32& OutWidth, int32& OutHeight)
	{
		FString Dimensions;
		if (!AssetData.GetTagValue(TEXT("Dimensions"), Dimensions))
		{
			return false;
		}

		FString WidthToken;
		FString HeightToken;
		if (!Dimensions.Split(TEXT("x"), &WidthToken, &HeightToken))
		{
			return false;
		}

		OutWidth = FCString::Atoi(*WidthToken);
		OutHeight = FCString::Atoi(*HeightToken);
		return OutWidth > 0 && OutHeight > 0;
	}

	bool IsPowerOfTwo(int32 Value)
	{
		return Value > 0 && (Value & (Value - 1)) == 0;
	}

	class FLintRule_TextureSize : public FLintRule
	{
	public:
		virtual FName GetRuleId() const override
		{
			return AssetLinterRuleIds::TextureSize;
		}

		virtual FText GetDisplayName() const override
		{
			return LOCTEXT("RuleName", "Texture Size");
		}

		virtual FText GetDescription() const override
		{
			return LOCTEXT("RuleDescription", "Flags textures that exceed the maximum source dimensions or are not power-of-two.");
		}

		virtual ELintSeverity GetSeverity() const override
		{
			return ELintSeverity::Warning;
		}

		virtual void LintAsset(const FAssetData& AssetData, const UAssetLinterSettings& Settings, TArray<FLintResult>& OutResults) override
		{
			if (Settings.MaxTextureSize <= 0 && !Settings.bRequirePowerOfTwoTextures)
			{
				return;
			}

			int32 Width = 0;
			int32 Height = 0;
			if (!ParseTextureDimensions(AssetData, Width, Height))
			{
				// Not every texture class writes the tag, e.g. virtual textures.
				return;
			}

			if (Settings.MaxTextureSize > 0 && (Width > Settings.MaxTextureSize || Height > Settings.MaxTextureSize))
			{
				OutResults.Emplace(
					AssetData,
					GetRuleId(),
					GetDisplayName(),
					GetSeverity(),
					FText::Format(LOCTEXT("OversizeMessage", "Texture is {0}x{1}, above the {2} px limit"), Width, Height, Settings.MaxTextureSize),
					LOCTEXT("OversizeDetail", "Reduce the source resolution, or raise the limit in Project Settings > Plugins > Asset Linter."));
			}

			if (Settings.bRequirePowerOfTwoTextures && (!IsPowerOfTwo(Width) || !IsPowerOfTwo(Height)))
			{
				OutResults.Emplace(
					AssetData,
					GetRuleId(),
					GetDisplayName(),
					ELintSeverity::Info,
					FText::Format(LOCTEXT("NonPotMessage", "Texture is {0}x{1}, which is not power-of-two"), Width, Height),
					LOCTEXT("NonPotDetail", "Non power-of-two textures cannot use hardware mip streaming and waste memory on some platforms."));
			}
		}
	};
}

TSharedRef<FLintRule> AssetLinterRules::MakeTextureSizeRule()
{
	return MakeShared<FLintRule_TextureSize>();
}

#undef LOCTEXT_NAMESPACE
