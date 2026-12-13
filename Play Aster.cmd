
@echo off
setlocal
set "UE=%ProgramFiles%\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe"
if not exist "%UE%" (
    echo Open MyProject.uproject with Unreal Engine 5.8 and press Play.
    pause
    exit /b 1
)
start "Aster Residence" "%UE%" "%~dp0MyProject.uproject" /Game/Residence/Aster -game -NoHMD -windowed -ResX=1280 -ResY=720 -NoSplash -NoLiveCoding -NoScreenMessages -DisablePlugins=ModelContextProtocol,AllToolsets
