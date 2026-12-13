#Requires -Version 5.1
[CmdletBinding()]
param(
    [string]$EngineRoot = (Join-Path $env:ProgramFiles 'Epic Games\UE_5.8'),
    [switch]$ArchiveOnly
)

$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$project = Join-Path $projectRoot 'MyProject.uproject'
$exports = Join-Path $projectRoot 'Exports'
$package = Join-Path $exports 'Windows'
$zipPath = Join-Path $exports 'Aster-Residence-Windows-x64.zip'

if (-not $ArchiveOnly) {
    $uat = Join-Path $EngineRoot 'Engine\Build\BatchFiles\RunUAT.bat'
    if (-not (Test-Path -LiteralPath $uat -PathType Leaf)) {
        throw 'RunUAT.bat was not found. Set -EngineRoot to the UE_5.8 installation directory.'
    }
    $uatArgs = @(
        'BuildCookRun', "-project=$project", '-nop4', '-installed', '-utf8output',
        '-unattended', '-nocompileeditor', '-skipbuildeditor', '-platform=Win64',
        '-clientconfig=Shipping', '-target=MyProject', '-build', '-cook',
        '-map=/Game/Residence/Aster', '-stage', '-package', '-pak', '-iostore',
        '-compressed', '-prereqs', '-nodebuginfo', '-archive', "-archivedirectory=$exports",
        '-UbtArgs=-MaxParallelActions=2 -NoUBA',
        '-AdditionalCookerOptions=-NoMCP -DisablePlugins=ModelContextProtocol,AllToolsets -NoXR -NoHMD'
    )
    & $uat @uatArgs
    if ($LASTEXITCODE -ne 0) { throw "BuildCookRun failed with exit code $LASTEXITCODE." }
}

# Keep the original UE staging layout and bootstrap intact for subsequent builds.
$shipping = 'MyProject\Binaries\Win64\MyProject-Win64-Shipping.exe'
foreach ($required in @('Engine', $shipping, 'MyProject\Content\Paks')) {
    if (-not (Test-Path -LiteralPath (Join-Path $package $required))) {
        throw "Incomplete Windows package. Missing $required under $package."
    }
}
$paks = Get-ChildItem -LiteralPath (Join-Path $package 'MyProject\Content\Paks') -File
foreach ($extension in '.pak', '.utoc', '.ucas') {
    if ($paks.Extension -notcontains $extension) { throw "Missing cooked $extension data." }
}
$bootstrap = Join-Path $package 'MyProject.exe'
$launcher = 'Aster Residence.exe'
$exe = Join-Path $package $launcher
if (Test-Path -LiteralPath $bootstrap -PathType Leaf) {
    Copy-Item -LiteralPath $bootstrap -Destination $exe -Force
} elseif (-not (Test-Path -LiteralPath $exe -PathType Leaf)) {
    $launcher = $shipping
}

$guide = @"
ASTER RESIDENCE
Windows x64 | Apartment walkthrough

Extract the whole ZIP to a writable folder. Open $launcher
Keep Engine and MyProject together when moving the tour.
Unreal Editor is not required. If Windows reports missing runtime libraries,
run Engine\Extras\Redist\en-us\vc_redist.x64.exe and try again.
For missing GameInput, run GameInputRedist.msi if included in the same folder.

W A S D      Walk
Mouse        Look around
E or click   Slide a nearby door
1 / 2 / 3    Change flooring / wall paint / sofa upholstery
4            Cycle coordinated designs
L            Switch the interior lights
Wheel or +/- Adjust brightness
R            Reset finishes and lighting
H            Show or hide controls
Esc          Exit the tour

Optional PC VR requires a compatible OpenXR runtime and a connected headset.
For Quest, connect Link or Air Link, then run this from the extracted folder
in PowerShell. Headset support still needs hardware testing.

& ".\$launcher" -vr
"@
Set-Content -LiteralPath (Join-Path $package 'Start Here.txt') -Value $guide -Encoding ASCII

# Stream files into a temporary ZIP so a failed write leaves the last export usable.
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
$temporary = Join-Path $exports ("Aster-{0}.zip" -f [guid]::NewGuid())
try {
    $zip = [System.IO.Compression.ZipFile]::Open($temporary, [System.IO.Compression.ZipArchiveMode]::Create)
    try {
        $files = Get-ChildItem -LiteralPath $package -File -Force -Recurse | Sort-Object FullName
        foreach ($file in $files) {
            $relative = $file.FullName.Substring($package.Length + 1).Replace('\', '/')
            if ($relative -eq 'MyProject.exe' -or $file.Name -like 'Manifest*.txt' -or
                $relative -match '(^|/)(Saved|DebugFiles|Symbols)/' -or
                $file.Extension -in '.pdb', '.dbg', '.sym', '.map', '.debug', '.dmp', '.ilk') {
                continue
            }
            $level = [System.IO.Compression.CompressionLevel]::Fastest
            [void][System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile(
                $zip, $file.FullName, "Aster Residence/$relative", $level)
        }
    } finally {
        $zip.Dispose()
    }
    Move-Item -LiteralPath $temporary -Destination $zipPath -Force
} finally {
    if (Test-Path -LiteralPath $temporary) { Remove-Item -LiteralPath $temporary }
}
Get-Item -LiteralPath $zipPath | Select-Object FullName, Length
