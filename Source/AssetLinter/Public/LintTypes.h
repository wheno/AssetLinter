// Copyright (c) 2026 Wheno

#pragma once

#include "CoreMinimal.h"
#include "AssetRegistry/AssetData.h"
#include "Misc/Paths.h"

/** Severity of a single lint result. */
UENUM()
enum class ELintSeverity : uint8
{
	Info,
	Warning,
	Error,
};

/** A single finding produced by a lint rule. */
struct ASSETLINTER_API FLintResult
{
	/** The asset this finding belongs to. */
	FAssetData AssetData;

	/** Which rule produced this finding. */
	FName RuleId;

	/** Human readable rule name, used in the report. */
	FText RuleDisplayName;

	/** Severity used for sorting and highlighting. */
	ELintSeverity Severity = ELintSeverity::Warning;

	/** One line description of the problem. */
	FText Message;

	/** Optional extra context, e.g. the offending name or the reference chain. */
	FText Detail;

	/**
	 * Set for findings that are not tied to a single asset, such as empty folders.
	 * When empty, the location is derived from AssetData.
	 */
	FString CustomLocation;

	/** Name shown in the Asset column. */
	FString CustomDisplayName;

	FLintResult() = default;

	FLintResult(const FAssetData& InAssetData, FName InRuleId, const FText& InRuleDisplayName, ELintSeverity InSeverity, const FText& InMessage, const FText& InDetail = FText::GetEmpty())
		: AssetData(InAssetData)
		, RuleId(InRuleId)
		, RuleDisplayName(InRuleDisplayName)
		, Severity(InSeverity)
		, Message(InMessage)
		, Detail(InDetail)
	{
	}

	/** Builds a finding for a location that is not an asset, e.g. a content folder. */
	static FLintResult MakeLocationResult(const FString& InLocation, FName InRuleId, const FText& InRuleDisplayName, ELintSeverity InSeverity, const FText& InMessage, const FText& InDetail = FText::GetEmpty())
	{
		FLintResult Result;
		Result.CustomLocation = InLocation;
		Result.CustomDisplayName = FPaths::GetCleanFilename(InLocation);
		Result.RuleId = InRuleId;
		Result.RuleDisplayName = InRuleDisplayName;
		Result.Severity = InSeverity;
		Result.Message = InMessage;
		Result.Detail = InDetail;
		return Result;
	}

	/** True when the finding points at a real asset that can be opened. */
	bool HasAsset() const
	{
		return AssetData.IsValid();
	}

	/** Name shown in the Asset column. */
	FString GetDisplayName() const
	{
		if (!CustomDisplayName.IsEmpty())
		{
			return CustomDisplayName;
		}

		return AssetData.AssetName.ToString();
	}

	/** Path used for grouping and CSV output. */
	FString GetAssetPath() const
	{
		if (!CustomLocation.IsEmpty())
		{
			return CustomLocation;
		}

		return AssetData.GetObjectPathString();
	}
};

/** Aggregate counts for a finished scan, used by the status bar and summary row. */
struct ASSETLINTER_API FLintSummary
{
	int32 ScannedAssets = 0;
	int32 Errors = 0;
	int32 Warnings = 0;
	int32 Infos = 0;

	int32 TotalFindings() const { return Errors + Warnings + Infos; }

	void Reset()
	{
		ScannedAssets = 0;
		Errors = 0;
		Warnings = 0;
		Infos = 0;
	}

	void Add(const FLintResult& Result)
	{
		switch (Result.Severity)
		{
		case ELintSeverity::Error:		++Errors; break;
		case ELintSeverity::Warning:	++Warnings; break;
		case ELintSeverity::Info:		++Infos; break;
		}
	}
};
