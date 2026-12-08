// Copyright (c) 2026 Wheno

#include "Widgets/SAssetLintRow.h"

#include "Styling/AppStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "AssetLintRow"

namespace
{
	FSlateColor SeverityToColor(ELintSeverity Severity)
	{
		switch (Severity)
		{
		case ELintSeverity::Error:
			return FLinearColor(1.0f, 0.35f, 0.30f, 1.0f);
		case ELintSeverity::Warning:
			return FLinearColor(1.0f, 0.78f, 0.28f, 1.0f);
		case ELintSeverity::Info:
		default:
			return FLinearColor(0.65f, 0.78f, 0.95f, 1.0f);
		}
	}

	FText SeverityToText(ELintSeverity Severity)
	{
		switch (Severity)
		{
		case ELintSeverity::Error:
			return LOCTEXT("SeverityError", "Error");
		case ELintSeverity::Warning:
			return LOCTEXT("SeverityWarning", "Warning");
		case ELintSeverity::Info:
		default:
			return LOCTEXT("SeverityInfo", "Info");
		}
	}

	const FName SeverityColumn(TEXT("Severity"));
	const FName AssetColumn(TEXT("Asset"));
	const FName RuleColumn(TEXT("Rule"));
	const FName MessageColumn(TEXT("Message"));
}

void SAssetLintRow::Construct(const FArguments& InArgs, const TSharedRef<STableViewBase>& InOwnerTableView)
{
	LintResult = InArgs._LintResult;

	SMultiColumnTableRow<TSharedPtr<FLintResult>>::Construct(
		FSuperRowType::FArguments()
			.Style(FAppStyle::Get(), "DataTableEditor.CellListViewRow"),
		InOwnerTableView);
}

TSharedRef<SWidget> SAssetLintRow::GenerateWidgetForColumn(const FName& ColumnName)
{
	if (!LintResult.IsValid())
	{
		return SNew(STextBlock).Text(FText::GetEmpty());
	}

	if (ColumnName == SeverityColumn)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(0.0f, 0.0f, 4.0f, 0.0f)
			[
				SNew(SImage)
				.Image(FAppStyle::GetBrush("Icons.WarningWithColor"))
				.ColorAndOpacity(GetSeverityColor())
			]
			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(GetSeverityText())
				.ColorAndOpacity(GetSeverityColor())
			];
	}

	if (ColumnName == AssetColumn)
	{
		return SNew(STextBlock)
			.Text(FText::FromString(LintResult->GetDisplayName()))
			.ToolTipText(FText::FromString(LintResult->GetAssetPath()))
			.ColorAndOpacity(FSlateColor::UseForeground());
	}

	if (ColumnName == RuleColumn)
	{
		return SNew(STextBlock)
			.Text(LintResult->RuleDisplayName)
			.ColorAndOpacity(FSlateColor::UseSubduedForeground());
	}

	// Message column, with the detail text as a tooltip so long chains stay readable.
	return SNew(STextBlock)
		.Text(LintResult->Message)
		.ToolTipText(LintResult->Detail)
		.ColorAndOpacity(FSlateColor::UseForeground());
}

FSlateColor SAssetLintRow::GetSeverityColor() const
{
	return LintResult.IsValid() ? SeverityToColor(LintResult->Severity) : FSlateColor::UseForeground();
}

FText SAssetLintRow::GetSeverityText() const
{
	return LintResult.IsValid() ? SeverityToText(LintResult->Severity) : FText::GetEmpty();
}

#undef LOCTEXT_NAMESPACE
