# Aster Residence

A one-bedroom apartment walkthrough for Unreal Engine 5.8. The layout is an original concept. The dimensions and finishes are illustrative.

## Start the tour

For the exported Windows app, extract the entire ZIP and double-click **Aster Residence.exe**. Keep the adjacent folders with the executable. Press **Esc** to exit the packaged app.

For a separate game window from a source checkout, build the editor target and double-click **Play Aster.cmd**. This launcher uses the installed Unreal Engine. Give Unreal time to prepare shaders on the first launch. Press **Alt + F4** to leave the standalone window.

For editing, open **MyProject.uproject**, press **Play**, and click inside the game view. The **ASTER / 01** label and controls along the bottom confirm that the apartment is running in first person. The map is **Content → Residence → Aster**.

If a mannequin appears instead, stop Play and reopen the project in a fresh editor session. Check **World Settings → GameMode Override** on Aster. It should use **ResidenceMode** or inherit the project default. If Unreal reports a missing **ResidenceDirector** class, avoid saving the affected map or Blueprint until the project module has loaded.

## Try the options

Walk up to the wooden door beside the TV. At about two metres, **E Open / Bedroom** appears. Tap **E** or left-click once, then walk through. To close the door, move clear of the opening and tap **E** again. The panel reopens if you stand in its path. The other wooden door leads to the bathroom. The sliding glass door leads to the terrace.

| Action | Keyboard and mouse | Quest Touch via PC |
| --- | --- | --- |
| Walk | W A S D | Left stick |
| Look or turn | Mouse | Head tracking and right stick left or right |
| Slide nearest door | E or left click | Right trigger |
| Cycle marble and two oak finishes | 1 | X |
| Cycle chalk, sage and clay walls | 2 | Y |
| Cycle oat, juniper and cognac upholstery | 3 | A |
| Try three coordinated collections | 4 | Left trigger |
| Switch the interior lights | L | B |
| Adjust brightness | Scroll or plus and minus | Flick the right stick up or down |
| Restore finishes and lighting | R | Left grip |
| Show or hide controls | H | Right grip |

Finishes and lighting apply throughout the apartment. Daylight remains when you turn the lamps off. Changes last until you reset or exit.

The project now uses conventional shadow maps. This avoids a virtual shadow map queue overflow observed on the test laptop with the room-sized meshes. Both launchers share this setting.

## Quest testing

Use **Play Aster VR.cmd** with Quest Link or Air Link connected to the PC and an active OpenXR runtime. In the editor, use **VR Preview**. The visitor uses floor tracking, head-relative walking and 30-degree snap turns. The guide starts hidden in VR.

The VR launcher reduces rendering quality to lower GPU load. The project still needs headset testing for tracking, controller bindings, comfort and frame timing. The launchers use a local Windows installation of UE 5.8. A standalone Android build is outside these launchers.

## Editing the apartment

- **BP_Apartment** routes commands through a Switch on Name node. Its parent class in **Source/MyProject/ResidenceDirector.cpp** changes materials and light output and moves the door panels.
- On **Design options** in the level, the Residence properties hold finish arrays, door travel distances and lamp references. Keep three materials per finish group, in the same order as the guide.
- **IMC_Residence** in **Residence/Input** stores the desktop, gamepad and Touch bindings. **ResidenceVisitor.cpp** handles the camera and movement.
- **Residence/Meshes** contains assemblies grouped by room and function. The project uses simple collision volumes. The environment outside the railing is background scenery.
- **Tools/Residence** holds the dimensioned geometry and surface sources. Running **scene.py** with the bundled Python generates intermediate geometry under **Saved/Residence**. The editor commandlet **-run=BuildResidence -nullrhi** regenerates the map and its assets. Back up hand edits first because regeneration replaces them. Ordinary play and editing do not require regeneration.

## Repeat the checks

After building the MyProjectEditor target, run these commands in PowerShell from the project directory.

```powershell
$engine = 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
& $engine "$PWD\MyProject.uproject" -game -nullrhi -NoHMD -unattended -ResidenceCheck "-abslog=$PWD\Saved\Logs\ResidenceCheck.log"
& $engine "$PWD\MyProject.uproject" -game -RenderOffscreen -NoHMD -windowed -ResX=1280 -ResY=720 -ForceRes -NoScreenMessages -unattended -ResidencePreview
```

The first run drives the visitor and checks the mesh materials, lamp intensities, panel animations and doorway clearance. The second saves seven game views under **Preview**. Both modes close automatically.
