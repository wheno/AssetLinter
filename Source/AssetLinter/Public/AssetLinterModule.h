// Copyright (c) 2026 Wheno

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"

class SDockTab;
class FSpawnTabArgs;

/** Names used to reach the plugin's tab and menu entries. */
namespace AssetLinterTabs
{
	extern ASSETLINTER_API const FName ReportTab;
}

/**
 * Asset Linter editor module.
 *
 * Registers the report tab, the Tools menu entry and the Content Browser context menu action.
 */
class ASSETLINTER_API FAssetLinterModule : public IModuleInterface
{
public:
	static FAssetLinterModule& Get();
	static bool IsAvailable();

	//~ Begin IModuleInterface
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
	//~ End IModuleInterface

	/** Opens (or focuses) the report tab. */
	static void OpenReportTab();

private:
	void RegisterMenus();
	void RegisterContentBrowserMenu();

	TSharedRef<SDockTab> SpawnReportTab(const FSpawnTabArgs& Args);

	void OnScanProjectMenuAction();
	void OnScanSelectedMenuAction();
};
