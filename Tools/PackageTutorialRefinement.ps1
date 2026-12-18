$ErrorActionPreference='Stop'
$Root='C:\Users\elain\UnrealBuild\EvergreenVentures-ReceptionMilestone'
Set-Location $Root
& 'C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\RunUAT.bat' BuildCookRun "-project=$Root\EvergreenVentures.uproject" -noP4 -platform=Win64 -clientconfig=Development -build -cook -iterate -stage -pak -archive "-archivedirectory=$Root\Builds\MotelOperations-20261216" '-map=/Game/Evergreen/Maps/DesertLantern_Motel+/Game/Evergreen/Maps/DesertLantern_Reception' -utf8output > "$Root\Saved\Logs\PackageTutorialRefinement.log" 2>&1
exit $LASTEXITCODE
