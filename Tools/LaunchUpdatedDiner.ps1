param([string]$GameRoot='C:\Users\elain\UnrealBuild\Evergreen-Diner-MetaHumanFix-20261218\Windows')
$ErrorActionPreference='Stop'
$GameExe=Join-Path $GameRoot 'EvergreenVentures.exe'
if(-not (Test-Path -LiteralPath $GameExe)){throw 'Updated game executable is missing.'}
$ProfileRoot=Join-Path ([Environment]::GetFolderPath('LocalApplicationData')) 'EvergreenVentures'
# Migrate each missing save once. Never replace an existing profile save.
$LegacyRoots=@('C:\Users\elain\UnrealBuild\Evergreen-Diner-Milestone-20261217\Windows','C:\Users\elain\UnrealBuild\Evergreen-Diner-Milestone-20261217-Final\Windows')
$Running=Get-CimInstance Win32_Process | Where-Object {$_.Name -eq 'EvergreenVentures.exe'}
foreach($Copy in $Running){
 if($Copy.ExecutablePath -like "$GameRoot*"){Write-Output "Already running: $GameExe";exit 0}
 if($LegacyRoots | Where-Object {$Copy.ExecutablePath -like "$_*"}){
  $Process=Get-Process -Id $Copy.ProcessId -ErrorAction SilentlyContinue
  if($Process){[void]$Process.CloseMainWindow();Wait-Process -Id $Process.Id -Timeout 20 -ErrorAction Stop}
 }
}
$Destination=Join-Path $ProfileRoot 'Saved\SaveGames'
New-Item -ItemType Directory -Force -Path $Destination | Out-Null
$Candidates=foreach($Legacy in $LegacyRoots){Get-ChildItem -LiteralPath (Join-Path $Legacy 'EvergreenVentures\Saved\SaveGames') -Filter '*.sav' -ErrorAction SilentlyContinue}
foreach($Group in ($Candidates | Group-Object Name)){
 $Newest=$Group.Group | Sort-Object LastWriteTimeUtc -Descending | Select-Object -First 1
 $Target=Join-Path $Destination $Newest.Name
 if(-not (Test-Path -LiteralPath $Target)){Copy-Item -LiteralPath $Newest.FullName -Destination $Target;Write-Output "Preserved save: $($Newest.Name)"}
}
$ShortcutPath=Join-Path ([Environment]::GetFolderPath('Desktop')) 'Evergreen Ventures - Diner Update.lnk'
$Shell=New-Object -ComObject WScript.Shell
$Shortcut=$Shell.CreateShortcut($ShortcutPath)
$Shortcut.TargetPath=$GameExe
$Shortcut.WorkingDirectory=$GameRoot
$Shortcut.Arguments='-userdir="'+$ProfileRoot+'"'
$Shortcut.Description="Evergreen Ventures - Diner and MetaHuman update"
$Shortcut.Save()
Start-Process -FilePath $GameExe -WorkingDirectory $GameRoot -ArgumentList '-windowed','-ResX=1600','-ResY=900',"-userdir=$ProfileRoot" | Out-Null
for($Check=0;$Check -lt 40;$Check++){
 Start-Sleep -Milliseconds 500
 $Window=Get-Process EvergreenVentures -ErrorAction SilentlyContinue | Where-Object {$_.MainWindowHandle -ne [IntPtr]::Zero -and $_.Path -like "$GameRoot*"} | Select-Object -First 1
 if($Window){Write-Output "RUNNING PID=$($Window.Id) TITLE=$($Window.MainWindowTitle)";Write-Output "EXE=$GameExe";Write-Output "PROFILE=$Destination";exit 0}
}
throw 'The updated game window has not appeared.'
