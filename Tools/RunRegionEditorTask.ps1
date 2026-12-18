param([string]$Script,[string]$Name='RegionTask')
$Root='C:\Users\elain\UnrealBuild\EvergreenVentures-ReceptionMilestone'
& 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe' "$Root\EvergreenVentures.uproject" -run=pythonscript "-script=$Root\$Script" -unattended -nosplash -nullrhi "-abslog=$Root\Saved\Logs\$Name.log" > "$Root\Saved\Logs\$Name.console.log" 2>&1
exit $LASTEXITCODE
