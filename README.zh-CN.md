# Asset Linter（资产规范检查器）

面向 Unreal Engine 5.7 的全工程资产审计工具。扫描 Content 目录，套用命名规范与资产卫生规则，
把结果汇总到一个可筛选的表格里，支持导出 CSV。

本工程同时用作 **Fab 上架插件的参考实现**：单一 Editor 模块、无运行时依赖、
通过 `-StrictIncludes` 严格编译、`BuildPlugin -Rocket` 打包验证。

英文版见 [README.md](README.md)。

---

## 功能

| 规则 | 严重级别 | 检查内容 |
|---|---|---|
| 命名规范 | Warning | 资产是否符合设置中按类配置的前缀 / 后缀 |
| 贴图尺寸 | Warning / Info | 超过尺寸上限的贴图；可选的 2 的幂检查 |
| 未被引用 | Info | 没有任何外部引用的资产 |
| 断链引用 | Error | 指向已不存在包的硬引用 |
| 空文件夹 | Info | 不含任何资产的 Content 文件夹 |

所有规则只通过 Asset Registry 查询，**扫描过程不会把资产加载进内存**。

---

## 使用方式

1. 启用插件：编辑（Edit）> 插件（Plugins）> 编辑器工具（Editor Tools）> Asset Linter
2. 打开 **工具（Tools）> Asset Linter > Asset Linter...**
3. 点 **扫描工程（Scan Project）**；或在 Content Browser 中选中资产后点 **扫描选中项（Scan Selection）**
4. 双击结果行打开对应资产，或点 **导出 CSV（Export CSV）** 分享报告

在 **项目设置（Project Settings）> 插件（Plugins）> Asset Linter** 中配置扫描范围与命名约定。

也可以在 Content Browser 里右键任意资产，选 **Audit Selected Assets** 直接审计。

---

## 架构

```
Source/AssetLinter/
  Public/
    LintTypes.h            FLintResult / FLintSummary，UI 绑定的数据模型
    LintRule.h             规则接口：OnScanBegin / LintAsset / OnScanEnd
    AssetLinterRunner.h    收集资产并驱动规则；不依赖任何 UI
    AssetLinterSettings.h  UDeveloperSettings，按工程配置
    Rules/LintRules.h      内置规则的工厂函数
    Widgets/               Slate UI（报表面板与表格行）
  Private/
    Rules/                 每条内置规则一个文件
    Widgets/               面板与行的实现
    AssetLinterModule.cpp  Tab、Tools 菜单、Content Browser 菜单注册
```

**关键设计**：`FAssetLinterRunner` 不依赖 Slate，因此同一套规则以后可以直接接到
commandlet 或自动化测试里，无需重写。

### 如何新增一条规则

```cpp
class FMyRule : public FLintRule
{
    FName GetRuleId() const override { return TEXT("MyRule"); }
    FText GetDisplayName() const override { return LOCTEXT("Name", "我的规则"); }

    void LintAsset(const FAssetData& AssetData,
                   const UAssetLinterSettings& Settings,
                   TArray<FLintResult>& OutResults) override
    {
        if (/* 发现问题 */)
        {
            OutResults.Emplace(AssetData, GetRuleId(), GetDisplayName(),
                               ELintSeverity::Warning, /* 提示信息 */ FText::GetEmpty());
        }
    }
};
```

然后在 `FAssetLinterRunner::ResetToDefaultRules()` 中注册，或在你自己模块里调用
`FAssetLinterRunner::AddRule()`。

---

## 构建

需要 UE 5.7，以及装有「使用 C++ 的游戏开发」工作负载的 Visual Studio 2022。

```bat
Scripts\BuildPlugin.bat
```

产物在 `Build\AssetLinter_UE5.7\`。若要多版本支持，把引擎路径作为第一个参数，每个引擎版本各跑一次：

```bat
Scripts\BuildPlugin.bat "D:\UE_5.6" "Build\AssetLinter_UE5.6"
```

再生成可直接上传 Fab 的 zip（会自动剔除 `Intermediate\` 和 `.pdb`）：

```bat
Scripts\MakeRelease.bat
```

### 冒烟测试

插件注册了一个控制台命令，不用点 UI 就能验证构建是否正常：

```
AssetLinter.Scan
```

它会把扫描摘要和前 20 条结果写进日志。配合 `-unattended -nullrhi` 可以直接放进 CI。

---

## 引擎版本兼容性

插件只使用了 5.4 及以后存在的 API，具体包括 `FTopLevelAssetPath`、
`FAssetData::GetSoftObjectPath` 和 ToolMenus 的上下文菜单扩展。

移植到新引擎版本时，重点检查这几个头文件：

- `AssetData.h` —— tag 读取接口偶有签名变化
- `IAssetRegistry.h` —— 引用 / 依赖查询的签名
- `ToolMenus.h` —— 菜单注册时机（必须在 `RegisterStartupCallback` 里做）

---

## 已知限制

- Asset Registry 只能看到**已注册**的包。装在未加载插件里的资产不会出现在扫描结果里。
- 「未被引用」规则依赖 Asset Registry 的磁盘引用数据，运行时通过字符串路径加载的资产会被误报。
- 空文件夹检测仅覆盖设置中 `ScanRoots` 的子路径。

---

## 许可证

本仓库内的代码以 MIT 许可证发布；通过 Fab 购买的副本适用 Fab 的上架条款。
