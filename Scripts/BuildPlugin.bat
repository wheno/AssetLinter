@echo off
REM ===========================================================================
REM  Builds a Fab-ready package of the Asset Linter plugin.
REM
REM  Usage:
REM    BuildPlugin.bat [EngineRoot] [OutputDir]
REM
REM  Defaults:
REM    EngineRoot = E:\UE_5.7
REM    OutputDir  = <repo>\Build\AssetLinter_UE5.7
REM
REM  Run this once per engine version you want to publish. Fab expects one
REM  package per supported engine version, so the output folder name carries
REM  the version number.
REM ===========================================================================

setlocal

set SCRIPT_DIR=%~dp0
set PLUGIN_ROOT=%SCRIPT_DIR%..
set PLUGIN_FILE=%PLUGIN_ROOT%\AssetLinter.uplugin

if "%~1"=="" (
    set ENGINE_ROOT=E:\UE_5.7
) else (
    set ENGINE_ROOT=%~1
)

if "%~2"=="" (
    set OUTPUT_DIR=%PLUGIN_ROOT%\Build\AssetLinter_UE5.7
) else (
    set OUTPUT_DIR=%~2
)

set UAT=%ENGINE_ROOT%\Engine\Build\BatchFiles\RunUAT.bat

if not exist "%UAT%" (
    echo [ERROR] RunUAT.bat not found at "%UAT%".
    echo         Pass the engine root as the first argument.
    exit /b 1
)

if not exist "%PLUGIN_FILE%" (
    echo [ERROR] Plugin descriptor not found at "%PLUGIN_FILE%".
    exit /b 1
)

echo.
echo   Plugin : %PLUGIN_FILE%
echo   Engine : %ENGINE_ROOT%
echo   Output : %OUTPUT_DIR%
echo.

call "%UAT%" BuildPlugin ^
    -Plugin="%PLUGIN_FILE%" ^
    -Package="%OUTPUT_DIR%" ^
    -TargetPlatforms=Win64 ^
    -Rocket ^
    -StrictIncludes

if errorlevel 1 (
    echo.
    echo [ERROR] BuildPlugin failed.
    exit /b 1
)

echo.
echo [OK] Packaged to %OUTPUT_DIR%
echo.
echo Next steps:
echo   1. Copy the packaged folder into a clean project's Plugins folder and
echo      confirm the plugin loads and the report tab opens.
echo   2. Zip the folder; the zip is what you upload to Fab.
echo   3. Repeat for each engine version you support.

endlocal
