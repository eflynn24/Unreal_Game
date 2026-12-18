param([switch]$SkipBuild,[switch]$Gameplay,[switch]$DinerOnly,[switch]$DriveOnly)
$ErrorActionPreference='Stop'
$Root='C:\Users\elain\UnrealBuild\EvergreenVentures-ReceptionMilestone'
$Engine='C:\Program Files\Epic Games\UE_5.8\Engine'
Set-Location -LiteralPath $Root
if(-not $SkipBuild){
 & "$Engine\Build\BatchFiles\Build.bat" EvergreenVenturesEditor Win64 Development "-Project=$Root\EvergreenVentures.uproject" -WaitMutex -NoHotReloadFromIDE *> "$Root\Saved\Logs\MilestoneCompile.log"
 if($LASTEXITCODE -ne 0){throw 'Milestone editor compilation failed.'}
}
if($Gameplay){
 $TestName=if($DriveOnly){"Evergreen.Journey.VehicleDeparture"}elseif($DinerOnly){"Evergreen.Journey.DinerIntroduction"}else{"Evergreen.Journey.PostTutorialToDiner"}
 & "$Engine\Binaries\Win64\UnrealEditor.exe" "$Root\EvergreenVentures.uproject" -unattended -nosplash -RenderOffscreen -windowed -ResX=1280 -ResY=720 "-ExecCmds=Automation RunTests $TestName" '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$Root\Saved\MilestoneGameplayReport" "-abslog=$Root\Saved\Logs\MilestoneGameplay.log" '-userdir=C:\Users\elain\UnrealBuild\MilestoneGameplayUser' *> "$Root\Saved\Logs\MilestoneGameplay.console.log"
}else{
 & "$Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$Root\EvergreenVentures.uproject" -unattended -nosplash -nullrhi '-ExecCmds=Automation RunTests Evergreen.OpenWorld' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$Root\Saved\RoadStoryTests" "-abslog=$Root\Saved\Logs\RoadStoryTests.log" '-userdir=C:\Users\elain\UnrealBuild\RoadStoryTestUser' *> "$Root\Saved\Logs\RoadStoryTests.console.log"
}
exit $LASTEXITCODE
