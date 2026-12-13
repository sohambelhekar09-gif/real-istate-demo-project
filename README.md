# Real Istate Demo Project

**Aster Residence** is a first-person tour of an original one-bedroom apartment built with Unreal Engine 5.8 for Windows. Walk from the kitchen to the terrace, open sliding doors, and compare flooring, wall paint, upholstery and lighting in real time.

![Aster Residence living room](Preview/02-Living.png)

[Arrival](Preview/01-Arrival.png) · [Grove finishes](Preview/03-Grove.png) · [Kitchen](Preview/04-Kitchen.png) · [Bedroom](Preview/05-Bedroom.png) · [Bathroom](Preview/06-Bath.png) · [Terrace](Preview/07-Terrace.png)

## Build and run

1. Install Unreal Engine 5.8 and Visual Studio with the **Game development with C++** workload and a Windows SDK.
2. Right-click `MyProject.uproject` and select **Generate Visual Studio project files**. Open the solution and build **MyProject** using **Development Editor** and **Win64**.
3. Open `MyProject.uproject`, load **Content → Residence → Aster** and press **Play**.

For a separate game window, choose **Standalone Game** in the editor’s Play menu or run `Play Aster.cmd` with a default UE 5.8 installation. Both options use the installed engine. The repository includes the source and apartment assets.

## Portable Windows build

After building the editor target, run `.\Tools\PackageWindows.ps1` in PowerShell from the project root. Use `-EngineRoot` for a custom UE 5.8 installation or `-ArchiveOnly` to zip an existing Shipping build in `Exports\Windows`.

Extract all of `Exports\Aster-Residence-Windows-x64.zip`, then open **Aster Residence.exe**. Keep the **Engine** and **MyProject** folders beside it. The destination PC can run the tour without Unreal Editor.

## Desktop controls

| Action | Input |
| --- | --- |
| Walk and look | WASD and mouse |
| Open or close a nearby door | E or left click |
| Cycle flooring, walls or sofa | 1, 2 or 3 |
| Switch design collection | 4 |
| Toggle lights or adjust brightness | L or mouse wheel |
| Reset finishes and lighting | R |
| Show or hide controls | H |
| Exit the packaged tour | Esc |

## PC VR

Connect a Meta Quest through Quest Link or Air Link, activate an OpenXR runtime and select **VR Preview** or run `Play Aster VR.cmd`. Headset tracking, Touch controls, comfort and performance still need hardware testing. This setup runs on the PC.

See the [Aster guide](Aster.md) for controller bindings and editing instructions.
