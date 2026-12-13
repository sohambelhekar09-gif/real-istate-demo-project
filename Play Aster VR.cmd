@echo off
setlocal
set "UE=%ProgramFiles%\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe"
if not exist "%UE%" (
    echo Open MyProject.uproject with Unreal Engine 5.8 and select VR Preview.
    pause
    exit /b 1
)
start "Aster VR" "%UE%" "%~dp0MyProject.uproject" /Game/Residence/Aster -game -vr -NoSplash -NoLiveCoding -NoScreenMessages -NoRayTracing -DisablePlugins=ModelContextProtocol,AllToolsets -ExecCmds="sg.ShadowQuality 1,sg.EffectsQuality 1,sg.PostProcessQuality 1,sg.ReflectionQuality 0,sg.GlobalIlluminationQuality 0"
