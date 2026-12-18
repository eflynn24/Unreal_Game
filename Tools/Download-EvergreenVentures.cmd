@echo off
setlocal
set "EVERGREEN_SETUP_FILE=%~f0"
powershell.exe -NoProfile -Command "$s=Get-Content -LiteralPath $env:EVERGREEN_SETUP_FILE -Raw; & ([ScriptBlock]::Create(($s -split '(?m)^# POWERSHELL\r?$',2)[1]))"
if errorlevel 1 (
  echo Setup failed. Read the message above, then try again.
  pause
  exit /b 1
)
exit /b 0
# POWERSHELL
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
$base = 'https://github.com/eflynn24/Unreal_Game/releases/download/unreal-windows-2026-12-17'
$parts = @(
    @{ Name = 'EvergreenVentures-Unreal-Windows-x64.zip.001'; Hash = 'e4398bdf7628036a5ba8f0cba415322fcec41e5ecaa151d99113fd7505469f3e' },
    @{ Name = 'EvergreenVentures-Unreal-Windows-x64.zip.002'; Hash = '756e47b65f505651e0dd7511b7c9510c0b332126c62288106c67449f5c7dcedc' }
)
$zipHash = 'c8e09b9fb743b14b2ec091c4223c50e1ed16d6b3cff044f278f1dc8624f4e4d7'
$cache = Join-Path $env:TEMP 'EvergreenUnreal-Diner-20261218-download'
$destination = Join-Path ([Environment]::GetFolderPath('LocalApplicationData')) 'EvergreenVentures\Unreal-Diner-20261218'
$besideScript = Split-Path -Parent $env:EVERGREEN_SETUP_FILE
New-Item -ItemType Directory -Force -Path $cache,$destination | Out-Null
foreach ($part in $parts) {
    $path = Join-Path $cache $part.Name
    $beside = Join-Path $besideScript $part.Name
    if (-not (Test-Path -LiteralPath $path) -and (Test-Path -LiteralPath $beside)) {
        Copy-Item -LiteralPath $beside -Destination $path
    }
    if ((Test-Path -LiteralPath $path) -and (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -eq $part.Hash) {
        Write-Host "Verified $($part.Name)"
        continue
    }
    Write-Host "Downloading $($part.Name)..."
    Invoke-WebRequest -UseBasicParsing -Uri "$base/$($part.Name)" -OutFile $path
    if ((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $part.Hash) {
        throw "Download checksum failed: $($part.Name). Run setup again to retry."
    }
}
$zip = Join-Path $cache 'EvergreenVentures-Unreal-Windows-x64.zip'
Write-Host 'Joining game files...'
$output = [IO.File]::Create($zip)
try {
    foreach ($part in $parts) {
        $inputFile = [IO.File]::OpenRead((Join-Path $cache $part.Name))
        try { $inputFile.CopyTo($output) } finally { $inputFile.Dispose() }
    }
} finally { $output.Dispose() }
if ((Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash -ne $zipHash) {
    throw 'Combined archive checksum failed.'
}
Write-Host 'Extracting the Unreal game...'
$tar = Get-Command tar.exe -ErrorAction Stop
& $tar.Source -xf $zip -C $destination
if ($LASTEXITCODE -ne 0) { throw 'Extraction failed. Check available disk space and run setup again.' }
$game = Join-Path $destination 'EvergreenVentures-Unreal\EvergreenVentures.exe'
if (-not (Test-Path -LiteralPath $game)) { throw 'The game executable is missing after extraction.' }
$shortcutPath = Join-Path ([Environment]::GetFolderPath('Desktop')) 'Evergreen Ventures.lnk'
$profile = Join-Path ([Environment]::GetFolderPath('LocalApplicationData')) 'EvergreenVentures'
if ($env:EVERGREEN_SETUP_NO_LAUNCH -ne '1') {
    $saveFolder = Join-Path $profile 'Saved\SaveGames'
    $oldSaveFolder = Join-Path $profile 'Unreal-20261217\EvergreenVentures-Unreal\EvergreenVentures\Saved\SaveGames'
    New-Item -ItemType Directory -Force -Path $saveFolder | Out-Null
    foreach ($oldSave in (Get-ChildItem -LiteralPath $oldSaveFolder -Filter '*.sav' -ErrorAction SilentlyContinue)) {
        $newSave = Join-Path $saveFolder $oldSave.Name
        if (-not (Test-Path -LiteralPath $newSave)) { Copy-Item -LiteralPath $oldSave.FullName -Destination $newSave }
    }
}
if ($env:EVERGREEN_SETUP_NO_SHORTCUT -ne '1') {
    $shell = New-Object -ComObject WScript.Shell
    $shortcut = $shell.CreateShortcut($shortcutPath)
    $shortcut.TargetPath = $game
    $shortcut.WorkingDirectory = Split-Path $game
    $shortcut.Arguments = '-userdir="'+$profile+'"'
    $shortcut.Save()
}
Write-Host "Installed Unreal game: $game"
Write-Host 'Diner development build. See the GitHub release notes for tested scope.'
if ($env:EVERGREEN_SETUP_NO_LAUNCH -ne '1') { Start-Process -FilePath $game -WorkingDirectory (Split-Path $game) -ArgumentList ('-userdir="'+$profile+'"') }
