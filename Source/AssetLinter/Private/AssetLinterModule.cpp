// Copyright (c) 2026 Wheno

#include "AssetLinterModule.h"

#include "AssetLinterRunner.h"
#include "AssetLinterSettings.h"
#include "Widgets/SAssetLinterPanel.h"

#include "HAL/IConsoleManager.h"
#include "Misc/App.h"

#include "ContentBrowserMenuContexts.h"
#include "ContentBrowserModule.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Commands/UIAction.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Framework/MultiBox/MultiBoxExtender.h"
#include "ISettingsModule.h"
#include "Modules/ModuleManager.h"
#include "Styling/AppStyle.h"
#include "ToolMenus.h"
#include "Widgets/Docking/SDockTab.h"
#include "WorkspaceMenuStructure.h"
#include "WorkspaceMenuStructureModule.h"

#define LOCTEXT_NAMESPACE "AssetLinterModule"

IMPLEMENT_MODULE(FAssetLinterModule, AssetLinter)

namespace AssetLinterTabs
{
	const FName ReportTab(TEXT("AssetLinterReport"));
}

static TSharedPtr<SAssetLinterPanel> GetReportPanel();

FAssetLinterModule& FAssetLinterModule::Get()
{
	return FModuleManager::LoadModuleChecked<FAssetLinterModule>(TEXT("AssetLinter"));
}

bool FAssetLinterModule::IsAvailable()
{
	return FModuleManager::Get().IsModuleLoaded(TEXT("AssetLinter"));
}

/**
 * Console command used for smoke testing and CI.
 *
 *   AssetLinter.Scan            audit the configured content roots
 *
 * Auditing just the Content Browser selection is a menu entry ("Audit Selected Assets"),
 * not a console command — it needs the panel and a live selection to do anything.
 *
 * Results are written to the log rather than the report tab so the command works
 * in commandlets and unattended runs.
 */
static FAutoConsoleCommand GAssetLinterScanCommand(
	TEXT("AssetLinter.Scan"),
	TEXT("Runs every enabled Asset Linter rule over the configured content roots and logs the results."),
	FConsoleCommandDelegate::CreateLambda([]()
	{
		const UAssetLinterSettings* Settings = GetDefault<UAssetLinterSettings>();

		TArray<FAssetData> Assets;
		FAssetLinterRunner::GatherAssets(*Settings, Assets);

		FAssetLinterRunner Runner;
		TArray<FLintResult> Results;
		FLintSummary Summary;
		Runner.Run(Assets, *Settings, Results, Summary, /*bShowProgress*/ false);

		UE_LOG(LogTemp, Display, TEXT("[AssetLinter] Scanned %d assets, found %d errors, %d warnings, %d info"),
			Summary.ScannedAssets, Summary.Errors, Summary.Warnings, Summary.Infos);

		const int32 LogLimit = FMath::Min(Results.Num(), 20);
		for (int32 Index = 0; Index < LogLimit; ++Index)
		{
			const FLintResult& Result = Results[Index];
			UE_LOG(LogTemp, Display, TEXT("[AssetLinter]   %s | %s | %s"),
				*Result.GetAssetPath(), *Result.RuleDisplayName.ToString(), *Result.Message.ToString());
		}

		if (Results.Num() > LogLimit)
		{
			UE_LOG(LogTemp, Display, TEXT("[AssetLinter]   ... and %d more"), Results.Num() - LogLimit);
		}
	}));

/**
 * Dumps the real structure of the menus this plugin extends.
 *
 *   AssetLinter.DumpMenus
 *
 * A successful RegisterMenus() log line only proves the call returned; it does not prove the
 * entries ended up reachable in the built menu. This command walks the live menu tree so the
 * generated structure can be inspected without a human opening the editor.
 */
static FAutoConsoleCommand GAssetLinterDumpMenusCommand(
	TEXT("AssetLinter.DumpMenus"),
	TEXT("Dumps the sections and entries the Asset Linter contributed to the editor menus."),
	FConsoleCommandDelegate::CreateLambda([]()
	{
		UToolMenus* ToolMenus = UToolMenus::Get();
		if (!ToolMenus)
		{
			UE_LOG(LogTemp, Warning, TEXT("[AssetLinter] DumpMenus: UToolMenus unavailable"));
			return;
		}

		const FName MenusToDump[] = { TEXT("LevelEditor.MainMenu.Tools"), TEXT("ContentBrowser.AssetContextMenu") };
		for (const FName MenuName : MenusToDump)
		{
			UToolMenu* Menu = ToolMenus->FindMenu(MenuName);
			if (!Menu)
			{
				UE_LOG(LogTemp, Warning, TEXT("[AssetLinter] DumpMenus: menu '%s' does not exist"), *MenuName.ToString());
				continue;
			}

			UE_LOG(LogTemp, Display, TEXT("[AssetLinter] DumpMenus: menu '%s' has %d section(s)"),
				*MenuName.ToString(), Menu->Sections.Num());

			for (const FToolMenuSection& MenuSection : Menu->Sections)
			{
				UE_LOG(LogTemp, Display, TEXT("[AssetLinter]   section '%s' label '%s' blocks=%d"),
					*MenuSection.Name.ToString(), *MenuSection.Label.Get().ToString(), MenuSection.Blocks.Num());

				for (const FToolMenuEntry& Entry : MenuSection.Blocks)
				{
					UE_LOG(LogTemp, Display, TEXT("[AssetLinter]     entry '%s' label '%s'"),
						*Entry.Name.ToString(), *Entry.Label.Get().ToString());
				}
			}
		}
	}));

/**
 * Opens the report tab and runs a full scan into it.
 *
 *   AssetLinter.ShowReport
 *
 * Unlike AssetLinter.Scan this needs a real Slate application, so it is meant for a GUI session
 * (including scripted -ExecCmds runs used to capture UI screenshots), not for commandlets.
 */
static FAutoConsoleCommand GAssetLinterShowReportCommand(
	TEXT("AssetLinter.ShowReport"),
	TEXT("Opens the Asset Linter report tab and scans the project into it."),
	FConsoleCommandDelegate::CreateLambda([]()
	{
		FAssetLinterModule::OpenReportTab();
		if (TSharedPtr<SAssetLinterPanel> Panel = GetReportPanel())
		{
			Panel->ScanAll();
			UE_LOG(LogTemp, Display, TEXT("[AssetLinter] ShowReport: report tab opened and scanned"));
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("[AssetLinter] ShowReport: report tab could not be created"));
		}
	}));

/**
 * Opens the plugin's Project Settings page.
 *
 *   AssetLinter.OpenSettings
 */
static FAutoConsoleCommand GAssetLinterOpenSettingsCommand(
	TEXT("AssetLinter.OpenSettings"),
	TEXT("Opens the Asset Linter section of Project Settings."),
	FConsoleCommandDelegate::CreateLambda([]()
	{
		if (ISettingsModule* SettingsModule = FModuleManager::GetModulePtr<ISettingsModule>(TEXT("Settings")))
		{
			SettingsModule->ShowViewer(TEXT("Project"), TEXT("Plugins"), TEXT("AssetLinter"));
			UE_LOG(LogTemp, Display, TEXT("[AssetLinter] OpenSettings: Project Settings viewer requested"));
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("[AssetLinter] OpenSettings: Settings module unavailable"));
		}
	}));

void FAssetLinterModule::StartupModule()
{
	UE_LOG(LogTemp, Display, TEXT("[AssetLinter] StartupModule beginning"));

	// Project Settings > Plugins > Asset Linter
	if (ISettingsModule* SettingsModule = FModuleManager::GetModulePtr<ISettingsModule>(TEXT("Settings")))
	{
		SettingsModule->RegisterSettings(
			TEXT("Project"),
			TEXT("Plugins"),
			TEXT("AssetLinter"),
			LOCTEXT("SettingsName", "Asset Linter"),
			LOCTEXT("SettingsDescription", "Configure asset auditing rules and scope."),
			GetMutableDefault<UAssetLinterSettings>());
		UE_LOG(LogTemp, Display, TEXT("[AssetLinter] Settings page registered"));
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[AssetLinter] Settings module unavailable, Project Settings page not registered"));
	}

	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(
		AssetLinterTabs::ReportTab,
		FOnSpawnTab::CreateRaw(this, &FAssetLinterModule::SpawnReportTab))
		.SetDisplayName(LOCTEXT("ReportTabTitle", "Asset Linter"))
		.SetTooltipText(LOCTEXT("ReportTabTooltip", "Audit the project's content against naming and reference rules."))
		.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Validate"))
		.SetGroup(WorkspaceMenu::GetMenuStructure().GetToolsCategory());
	UE_LOG(LogTemp, Display, TEXT("[AssetLinter] Report tab spawner registered"));

	// Tool menus are only safe to extend once they have finished initialising, and the same
	// callback is the earliest point at which the Content Browser menus exist.
	UToolMenus::RegisterStartupCallback(
		FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FAssetLinterModule::RegisterMenus));

	UE_LOG(LogTemp, Display, TEXT("[AssetLinter] StartupModule complete"));
}

void FAssetLinterModule::ShutdownModule()
{
	UToolMenus::UnRegisterStartupCallback(this);
	UToolMenus::UnregisterOwner(this);

	if (FSlateApplication::IsInitialized())
	{
		FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(AssetLinterTabs::ReportTab);
	}

	if (ISettingsModule* SettingsModule = FModuleManager::GetModulePtr<ISettingsModule>(TEXT("Settings")))
	{
		SettingsModule->UnregisterSettings(TEXT("Project"), TEXT("Plugins"), TEXT("AssetLinter"));
	}
}

TSharedRef<SDockTab> FAssetLinterModule::SpawnReportTab(const FSpawnTabArgs& Args)
{
	return SNew(SDockTab)
		.TabRole(ETabRole::NomadTab)
		[
			SNew(SAssetLinterPanel)
		];
}

void FAssetLinterModule::OpenReportTab()
{
	if (FSlateApplication::IsInitialized())
	{
		FGlobalTabmanager::Get()->TryInvokeTab(AssetLinterTabs::ReportTab);
	}
}

void FAssetLinterModule::RegisterMenus()
{
	FToolMenuOwnerScoped OwnerScoped(this);

	UToolMenus* ToolMenus = UToolMenus::Get();
	if (!ToolMenus)
	{
		UE_LOG(LogTemp, Warning, TEXT("[AssetLinter] RegisterMenus: UToolMenus unavailable"));
		return;
	}

	// ExtendMenu returns null when the menu has not been registered yet; logging the outcome
	// makes it obvious in the log when the startup ordering is wrong.
	UToolMenu* ToolsMenu = ToolMenus->ExtendMenu(TEXT("LevelEditor.MainMenu.Tools"));
	if (!ToolsMenu)
	{
		UE_LOG(LogTemp, Warning, TEXT("[AssetLinter] RegisterMenus: LevelEditor.MainMenu.Tools not found, menu entries skipped"));
		return;
	}

	{
		// The section key must be unique. The label is deliberately not "Audit" because the
		// engine already contributes its own audit entries and duplicate labels read as one
		// merged section to the user.
		FToolMenuSection& Section = ToolsMenu->FindOrAddSection(TEXT("AssetLinter"), LOCTEXT("MenuSection", "Asset Linter"));

		Section.AddMenuEntry(
			TEXT("AssetLinterOpen"),
			LOCTEXT("OpenReport", "Asset Linter..."),
			LOCTEXT("OpenReportTooltip", "Open the asset audit report."),
			FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Validate"),
			FUIAction(FExecuteAction::CreateLambda([]()
			{
				FAssetLinterModule::OpenReportTab();
			})));

		Section.AddMenuEntry(
			TEXT("AssetLinterScanProject"),
			LOCTEXT("ScanProject", "Audit Project Content"),
			LOCTEXT("ScanProjectTooltip", "Run every enabled rule across the configured content roots."),
			FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Search"),
			FUIAction(FExecuteAction::CreateRaw(this, &FAssetLinterModule::OnScanProjectMenuAction)));

		Section.AddMenuEntry(
			TEXT("AssetLinterScanSelection"),
			LOCTEXT("ScanSelection", "Audit Selected Assets"),
			LOCTEXT("ScanSelectionTooltip", "Run every enabled rule against the current Content Browser selection."),
			FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Filter"),
			FUIAction(FExecuteAction::CreateRaw(this, &FAssetLinterModule::OnScanSelectedMenuAction)));

		UE_LOG(LogTemp, Display, TEXT("[AssetLinter] RegisterMenus: 3 entries added to Tools menu"));
	}

	// Runs inside the same startup callback so the Content Browser menus already exist.
	RegisterContentBrowserMenu();
}

void FAssetLinterModule::RegisterContentBrowserMenu()
{
	// ToolMenus-based extension: works for every asset type without registering an FExtender per class.
	UToolMenus* ToolMenus = UToolMenus::Get();
	if (!ToolMenus)
	{
		return;
	}

	// ContentBrowser.AssetContextMenu is registered lazily, the first time an asset context
	// menu is built. ExtendMenu creates the menu object when it does not exist yet and the
	// extension survives the later registration, so no pre-check is needed here.

	FToolMenuOwnerScoped OwnerScoped(this);

	UToolMenu* Menu = ToolMenus->ExtendMenu(TEXT("ContentBrowser.AssetContextMenu"));
	FToolMenuSection& Section = Menu->FindOrAddSection(TEXT("AssetLinter"));
	Section.AddDynamicEntry(
		TEXT("AssetLinterAuditEntry"),
		FNewToolMenuSectionDelegate::CreateLambda([](FToolMenuSection& InSection)
		{
			const UContentBrowserAssetContextMenuContext* Context = InSection.FindContext<UContentBrowserAssetContextMenuContext>();
			if (!Context || Context->SelectedAssets.Num() == 0)
			{
				return;
			}

			InSection.AddMenuEntry(
				TEXT("AssetLinterAuditSelected"),
				LOCTEXT("AuditSelectedAssets", "Audit Selected Assets"),
				LOCTEXT("AuditSelectedAssetsTooltip", "Open the Asset Linter report and audit the selected assets."),
				FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Validate"),
				FUIAction(FExecuteAction::CreateLambda([]()
				{
					if (FAssetLinterModule::IsAvailable())
					{
						FAssetLinterModule::Get().OnScanSelectedMenuAction();
					}
				})));
		}));

	UE_LOG(LogTemp, Display, TEXT("[AssetLinter] RegisterContentBrowserMenu: context menu extended"));
}

/** Returns the live report panel, or null when the tab is not open. */
static TSharedPtr<SAssetLinterPanel> GetReportPanel()

{
	TSharedPtr<SDockTab> Tab = FGlobalTabmanager::Get()->TryInvokeTab(AssetLinterTabs::ReportTab);
	if (!Tab.IsValid())
	{
		return nullptr;
	}

	TSharedRef<SWidget> Content = Tab->GetContent();
	if (Content->GetType() != FName(TEXT("SAssetLinterPanel")))
	{
		return nullptr;
	}

	return StaticCastSharedRef<SAssetLinterPanel>(Content);
}

void FAssetLinterModule::OnScanProjectMenuAction()
{
	OpenReportTab();
	if (TSharedPtr<SAssetLinterPanel> Panel = GetReportPanel())
	{
		Panel->ScanAll();
	}
}

void FAssetLinterModule::OnScanSelectedMenuAction()
{
	OpenReportTab();
	if (TSharedPtr<SAssetLinterPanel> Panel = GetReportPanel())
	{
		Panel->ScanSelection();
	}
}

#undef LOCTEXT_NAMESPACE
