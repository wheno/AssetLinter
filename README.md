# Asset Linter

Project-wide asset auditing for Unreal Engine 5.7. Scans your content folder, applies
convention and hygiene rules, and reports everything in a filterable table you can export
to CSV.

Built as a reference implementation of a Fab-ready editor plugin: single Editor module,
no runtime dependency, strict-includes clean, `BuildPlugin -Rocket` verified.

## Features

| Rule | Severity | What it checks |
|---|---|---|
| Naming Convention | Warning | Assets match the per-class prefix/suffix configured in settings |
| Texture Size | Warning / Info | Textures above the size limit, optional non power-of-two check |
| Unreferenced Asset | Info | Assets with no external referencers |
| Broken Reference | Error | Hard references to packages that no longer exist |
| Empty Folder | Info | Content folders containing no assets |

Rules run through the Asset Registry only, so a scan does not load assets into memory.

## Using it

1. Enable the plugin (Edit > Plugins > Editor Tools > Asset Linter).
2. Open **Tools > Asset Linter > Asset Linter...**
3. Click **Scan Project**, or select assets in the Content Browser and click **Scan Selection**.
4. Double-click a row to open the asset, or **Export CSV** to share the report.

Any asset can also be audited straight from the Content Browser: right-click it and choose
**Audit Selected Assets**.

Configure scope and conventions in **Project Settings > Plugins > Asset Linter**.

## Architecture

```
Source/AssetLinter/
  Public/
    LintTypes.h            FLintResult / FLintSummary, the data the UI binds to
    LintRule.h             IRule interface: OnScanBegin / LintAsset / OnScanEnd
    AssetLinterRunner.h    Gathers assets and drives rules; no UI dependency
    AssetLinterSettings.h  UDeveloperSettings, editable per project
    Rules/LintRules.h      Factory functions for the built-in rules
    Widgets/               Slate UI (report panel and table row)
  Private/
    Rules/                 One file per built-in rule
    Widgets/               Panel and row implementations
    AssetLinterModule.cpp  Tab, Tools menu and Content Browser menu registration
```

Adding a rule:

```cpp
class FMyRule : public FLintRule
{
    FName GetRuleId() const override { return TEXT("MyRule"); }
    FText GetDisplayName() const override { return LOCTEXT("Name", "My Rule"); }
    void LintAsset(const FAssetData& AssetData, const UAssetLinterSettings& Settings,
                   TArray<FLintResult>& OutResults) override
    {
        if (/* problem found */)
        {
            OutResults.Emplace(AssetData, GetRuleId(), GetDisplayName(),
                               ELintSeverity::Warning, /* message */ FText::GetEmpty());
        }
    }
};
```

Register it in `FAssetLinterRunner::ResetToDefaultRules()`, or call
`FAssetLinterRunner::AddRule()` from your own module.

## Building

Requires UE 5.7 and Visual Studio 2022 with the Game Development with C++ workload.

```bat
Scripts\BuildPlugin.bat
```

Produces `Build\AssetLinter_UE5.7\` containing the compiled plugin. To build against a
different engine install, pass its root as the first argument.

Then build the upload-ready zip, which strips `Intermediate\` and `.pdb` files:

```bat
Scripts\MakeRelease.bat
```

### Smoke test

The plugin registers a console command so a build can be verified without clicking through
the UI:

```
AssetLinter.Scan
```

It logs the scan summary and the first 20 findings. Combine with `-unattended -nullrhi` to
run it in CI.

## Engine version compatibility

**Verified on Unreal Engine 5.7 only.** The source is not known to fail on other versions,
but nothing else has been compiled or tested, so treat 5.7 as the supported version.

If you want to port it, the parts most likely to need attention are:

- `AssetData.h` — tag accessors occasionally change signature
- `IAssetRegistry.h` — referencer/dependency query signatures
- `ToolMenus.h` — menu registration timing

## License

Released under the MIT license in this repository; the Fab listing terms apply to
purchased copies.
