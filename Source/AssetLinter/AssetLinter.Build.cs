// Copyright (c) 2026 Wheno

using UnrealBuildTool;

public class AssetLinter : ModuleRules
{
	public AssetLinter(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
			}
		);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"Engine",
				"UnrealEd",
				"AssetRegistry",
				"Slate",
				"SlateCore",
				"EditorStyle",
				"EditorFramework",
				"ToolMenus",
				"WorkspaceMenuStructure",
				"DeveloperSettings",
				"Projects",
				"DesktopPlatform",
				"InputCore",
				"ApplicationCore",
				"ContentBrowser",
				"AssetTools",
				"MainFrame",
				"ToolWidgets",
			}
		);
	}
}
