param(
    [string]$ProjectRoot = 'C:\Users\elain\UnrealBuild\EvergreenVentures58',
    [string]$EngineRoot = 'C:\Program Files\Epic Games\UE_5.8'
)

$ErrorActionPreference = 'Stop'
$Build = Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat'
$Project = Join-Path $ProjectRoot 'EvergreenVentures.uproject'
$Log = Join-Path $ProjectRoot 'Saved\Logs\EvergreenPlayableCharacterBuild.log'
if (-not (Test-Path $Build)) { throw "Unreal Build.bat missing: $Build" }
if (-not (Test-Path $Project)) { throw "Evergreen project missing: $Project" }

$PreviousLocation = Get-Location
Set-Location $ProjectRoot
try {
    & $Build EvergreenVenturesEditor Win64 Development "-Project=$Project" -WaitMutex -FromMsBuild -architecture=x64 2>&1 |
        Tee-Object -FilePath $Log
    $BuildExitCode = $LASTEXITCODE
}
finally {
    Set-Location $PreviousLocation
}
if ($BuildExitCode -ne 0) { throw "EvergreenVenturesEditor build failed with exit code $BuildExitCode. See $Log" }
Write-Output "EvergreenVenturesEditor build succeeded. Log: $Log"
