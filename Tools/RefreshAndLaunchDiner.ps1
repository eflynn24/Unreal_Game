$ErrorActionPreference='Stop'
$PreviousRoot='C:\Users\elain\UnrealBuild\Evergreen-Diner-Milestone-20261217\Windows'
$UpdatedRoot='C:\Users\elain\UnrealBuild\Evergreen-Diner-Milestone-20261217-Final\Windows'
$UpdatedExe=Join-Path $UpdatedRoot 'EvergreenVentures.exe'
$ProfileRoot=Join-Path ([Environment]::GetFolderPath('LocalApplicationData')) 'EvergreenVentures'
if(-not (Test-Path -LiteralPath $UpdatedExe)){throw 'Refreshed build is not available.'}
$RunningCopies=Get-CimInstance Win32_Process | Where-Object {$_.Name -eq 'EvergreenVentures.exe' -and $_.ExecutablePath -like "$PreviousRoot*"}
foreach($CopyInfo in $RunningCopies){
 $GameProcess=Get-Process -Id $CopyInfo.ProcessId -ErrorAction SilentlyContinue
 if($GameProcess){[void]$GameProcess.CloseMainWindow();Wait-Process -Id $GameProcess.Id -Timeout 20 -ErrorAction Stop}
}
foreach($RelativeFolder in @('SaveGames','Config')){
 $SourceFolder=Join-Path $PreviousRoot "EvergreenVentures\Saved\$RelativeFolder"
 $DestinationFolder=Join-Path $ProfileRoot "Saved\$RelativeFolder"
 if(Test-Path -LiteralPath $SourceFolder){
  if(Test-Path -LiteralPath $DestinationFolder){
   $BackupFolder=Join-Path $ProfileRoot ('Saved\BackupBeforeDinerRefresh\'+$RelativeFolder)
   New-Item -ItemType Directory -Force -Path $BackupFolder | Out-Null
   Copy-Item -Path "$DestinationFolder\*" -Destination $BackupFolder -Recurse -Force
  }
  New-Item -ItemType Directory -Force -Path $DestinationFolder | Out-Null
  Copy-Item -Path "$SourceFolder\*" -Destination $DestinationFolder -Recurse -Force
 }
}
$ShortcutPath=Join-Path ([Environment]::GetFolderPath('Desktop')) 'Evergreen Ventures - Diner Update.lnk'
$ShortcutShell=New-Object -ComObject WScript.Shell
$UpdatedShortcut=$ShortcutShell.CreateShortcut($ShortcutPath)
$UpdatedShortcut.TargetPath=$UpdatedExe
$UpdatedShortcut.WorkingDirectory=$UpdatedRoot
$UpdatedShortcut.Arguments='-userdir="'+$ProfileRoot+'"'
$UpdatedShortcut.Description="Evergreen Ventures - Evelyn's Diner update"
$UpdatedShortcut.Save()
Start-Process -FilePath $UpdatedExe -WorkingDirectory $UpdatedRoot -ArgumentList '-windowed','-ResX=1600','-ResY=900',"-userdir=$ProfileRoot" | Out-Null
$ReadyWindow=$null
for($WindowCheck=0;$WindowCheck -lt 40 -and -not $ReadyWindow;$WindowCheck++){
 Start-Sleep -Milliseconds 500
 $ReadyWindow=Get-Process EvergreenVentures -ErrorAction SilentlyContinue | Where-Object {$_.MainWindowHandle -ne [IntPtr]::Zero -and $_.Path -like "$UpdatedRoot*"} | Select-Object -First 1
}
if(-not $ReadyWindow){throw 'The refreshed game window has not appeared.'}
Write-Output "RUNNING PID=$($ReadyWindow.Id) TITLE=$($ReadyWindow.MainWindowTitle)"
Write-Output "EXE=$UpdatedExe"
Write-Output "PROFILE=$ProfileRoot\Saved"
Write-Output "SHORTCUT=$ShortcutPath"
