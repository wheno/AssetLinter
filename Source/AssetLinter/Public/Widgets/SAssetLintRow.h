// Copyright (c) 2026 Wheno

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"
#include "LintTypes.h"

class SAssetLintRow : public SMultiColumnTableRow<TSharedPtr<FLintResult>>
{
public:
	SLATE_BEGIN_ARGS(SAssetLintRow) {}
		/** The finding this row displays. */
		SLATE_ARGUMENT(TSharedPtr<FLintResult>, LintResult)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TSharedRef<STableViewBase>& InOwnerTableView);

	virtual TSharedRef<SWidget> GenerateWidgetForColumn(const FName& ColumnName) override;

private:
	FSlateColor GetSeverityColor() const;
	FText GetSeverityText() const;

	TSharedPtr<FLintResult> LintResult;
};
