$ErrorActionPreference='Stop'
$GameRoot='C:\Users\elain\UnrealBuild\Evergreen-Diner-Milestone-20261217\Windows'
$GameExe=Join-Path $GameRoot 'EvergreenVentures.exe'
if(-not (Test-Path -LiteralPath $GameExe)){throw 'The updated game executable is missing.'}
$DesktopPath=[Environment]::GetFolderPath('Desktop')
$ShortcutPath=Join-Path $DesktopPath 'Evergreen Ventures - Diner Update.lnk'
if(-not (Test-Path -LiteralPath $ShortcutPath)){
 $ShortcutShell=New-Object -ComObject WScript.Shell
 $GameShortcut=$ShortcutShell.CreateShortcut($ShortcutPath)
 $GameShortcut.TargetPath=$GameExe
 $GameShortcut.WorkingDirectory=$GameRoot
 $GameShortcut.Description="Evergreen Ventures - Evelyn's Diner update"
 $GameShortcut.Save()
}
$ExistingGame=Get-CimInstance Win32_Process | Where-Object {$_.Name -eq 'EvergreenVentures.exe' -and $_.ExecutablePath -like "$GameRoot*"}
if(-not $ExistingGame){Start-Process -FilePath $GameExe -WorkingDirectory $GameRoot -ArgumentList '-windowed','-ResX=1600','-ResY=900' | Out-Null}
$VisibleGame=$null
for($CheckIndex=0;$CheckIndex -lt 30 -and -not $VisibleGame;$CheckIndex++){
 Start-Sleep -Milliseconds 500
 $VisibleGame=Get-Process EvergreenVentures -ErrorAction SilentlyContinue | Where-Object {$_.MainWindowHandle -ne [IntPtr]::Zero} | Sort-Object StartTime -Descending | Select-Object -First 1
}
if(-not $VisibleGame){throw 'Game started but its window has not appeared yet.'}
Write-Output "RUNNING PID=$($VisibleGame.Id) TITLE=$($VisibleGame.MainWindowTitle)"
Write-Output "EXE=$GameExe"
Write-Output "SHORTCUT=$ShortcutPath"
