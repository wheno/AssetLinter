@echo off
REM ===========================================================================
REM  Turns a BuildPlugin output folder into a zip that is safe to upload to Fab.
REM
REM  Usage:
REM    MakeRelease.bat [PackageDir] [EngineVersion]
REM
REM  Defaults:
REM    PackageDir   = ..\Build\AssetLinter_UE5.7
REM    EngineVersion = UE5.7
REM
REM  Strips build debris that reviewers reject:
REM    Intermediate\      UHT output and .lib files
REM    *.pdb              debug symbols (not needed by buyers)
REM    .vs\, Saved\        editor local state
REM ===========================================================================

setlocal

set SCRIPT_DIR=%~dp0
set PLUGIN_ROOT=%SCRIPT_DIR%..

if "%~1"=="" (
    set PACKAGE_DIR=%PLUGIN_ROOT%\Build\AssetLinter_UE5.7
) else (
    set PACKAGE_DIR=%~1
)

if "%~2"=="" (
    set ENGINE_VERSION=UE5.7
) else (
    set ENGINE_VERSION=%~2
)

if not exist "%PACKAGE_DIR%\AssetLinter.uplugin" (
    echo [ERROR] No packaged plugin at "%PACKAGE_DIR%".
    echo         Run BuildPlugin.bat first.
    exit /b 1
)

REM RELEASE_DIR holds the plugin folder itself so the zip extracts to "AssetLinter\..." as Fab expects.
set RELEASE_ROOT=%PLUGIN_ROOT%\Build\Release\%ENGINE_VERSION%
set RELEASE_DIR=%RELEASE_ROOT%\AssetLinter
set ZIP_PATH=%PLUGIN_ROOT%\Build\Release\AssetLinter_%ENGINE_VERSION%.zip

if exist "%RELEASE_ROOT%" rd /s /q "%RELEASE_ROOT%"
mkdir "%RELEASE_DIR%" 2>nul
mkdir "%PLUGIN_ROOT%\Build\Release" 2>nul

echo Cleaning package...
xcopy "%PACKAGE_DIR%\AssetLinter.uplugin" "%RELEASE_DIR%\" /Y /Q >nul
xcopy "%PACKAGE_DIR%\Resources" "%RELEASE_DIR%\Resources\" /E /Y /Q >nul
xcopy "%PACKAGE_DIR%\Source" "%RELEASE_DIR%\Source\" /E /Y /Q >nul
xcopy "%PACKAGE_DIR%\Binaries" "%RELEASE_DIR%\Binaries\" /E /Y /Q >nul

REM Fab requires Config/ and Content/ in a code plugin package. Config carries the
REM FilterPlugin rules; Content is empty by design but the folder must exist.
if exist "%PACKAGE_DIR%\Config" xcopy "%PACKAGE_DIR%\Config" "%RELEASE_DIR%\Config\" /E /Y /Q >nul
if exist "%PLUGIN_ROOT%\Config" xcopy "%PLUGIN_ROOT%\Config" "%RELEASE_DIR%\Config\" /E /Y /Q >nul
if exist "%PLUGIN_ROOT%\Content" xcopy "%PLUGIN_ROOT%\Content" "%RELEASE_DIR%\Content\" /E /Y /Q >nul
mkdir "%RELEASE_DIR%\Content" 2>nul

REM Remove intermediate build data and debug symbols.
if exist "%RELEASE_DIR%\Intermediate" rd /s /q "%RELEASE_DIR%\Intermediate"
if exist "%RELEASE_DIR%\Binaries\Win64" del /q "%RELEASE_DIR%\Binaries\Win64\*.pdb" 2>nul

REM Shipping docs alongside the compiled plugin.
for %%F in (README.md README.zh-CN.md LICENSE) do (
    if exist "%PLUGIN_ROOT%\%%F" copy /Y "%PLUGIN_ROOT%\%%F" "%RELEASE_DIR%\" >nul
)

if exist "%ZIP_PATH%" del /q "%ZIP_PATH%"

REM Archive the folder itself, not RELEASE_DIR\* — otherwise the files land at the zip root
REM and buyers end up with a loose Source/ and Binaries/ next to their other plugins.
powershell -NoProfile -Command "Compress-Archive -Path '%RELEASE_DIR%' -DestinationPath '%ZIP_PATH%' -CompressionLevel Optimal"

if errorlevel 1 (
    echo [ERROR] Zipping failed.
    exit /b 1
)

echo.
echo [OK] Release package ready:
echo      %ZIP_PATH%
echo.
echo Contents to verify before upload:
echo   - AssetLinter.uplugin at the zip root's AssetLinter folder
echo   - Binaries\Win64\UnrealEditor-AssetLinter.dll
echo   - Source\, Config\ and Content\ present (Fab requires all three)
echo   - No Intermediate\, no .pdb

endlocal
