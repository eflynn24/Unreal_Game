param(
    [string]$ProjectRoot = (Split-Path $PSScriptRoot -Parent),
    [string]$EngineRoot = 'C:\Program Files\Epic Games\UE_5.8',
    [string]$ArchiveDirectory
)
$ErrorActionPreference = 'Stop'
if ($ProjectRoot.StartsWith('\\')) {
    throw 'Copy the Unreal project to a Windows drive before compiling, then run this script there.'
}
if (-not $ArchiveDirectory) { $ArchiveDirectory = Join-Path $ProjectRoot 'Builds\UnrealWindows' }
$project = Join-Path $ProjectRoot 'EvergreenVentures.uproject'
$uat = Join-Path $EngineRoot 'Engine\Build\BatchFiles\RunUAT.bat'
if (-not (Test-Path $project) -or -not (Test-Path $uat)) { throw 'Unreal project or Unreal Engine 5.8 is missing.' }
Push-Location $ProjectRoot
try {
    & $uat BuildCookRun "-project=$project" -noP4 -platform=Win64 -clientconfig=Development -build -cook -stage -pak -prereqs -nodebuginfo -archive "-archivedirectory=$ArchiveDirectory" '-map=/Game/Evergreen/Maps/DesertLantern_Motel+/Game/Evergreen/Maps/DesertLantern_Reception' -utf8output
    if ($LASTEXITCODE -ne 0) { throw "Unreal packaging failed: $LASTEXITCODE" }
    Write-Output "Windows game: $ArchiveDirectory\Windows\EvergreenVentures.exe"
} finally { Pop-Location }
