param([string]$Archive='C:\Users\elain\UnrealBuild\Evergreen-Diner-MetaHumanFix-20261218')
$ErrorActionPreference='Stop'
$Root='C:\Users\elain\UnrealBuild\EvergreenVentures-ReceptionMilestone'
Set-Location -LiteralPath $Root
& 'C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\RunUAT.bat' BuildCookRun "-project=$Root\EvergreenVentures.uproject" -noP4 -platform=Win64 -clientconfig=Development -build -cook -iterate -stage -pak -prereqs -nodebuginfo -archive "-archivedirectory=$Archive" '-map=/Game/Evergreen/Maps/DesertLantern_Motel+/Game/Evergreen/Maps/DesertLantern_Reception' -utf8output *> "$Root\Saved\Logs\PackageDinerMilestone.log"
if($LASTEXITCODE -ne 0){throw "Diner packaging failed: $LASTEXITCODE"}
Write-Output "$Archive\Windows\EvergreenVentures.exe"
