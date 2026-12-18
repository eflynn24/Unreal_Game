param(
    [Parameter(Mandatory=$true)][ValidateSet('W','A','S','D','Space','E','Escape')][string]$Key,
    [int]$HoldMilliseconds = 250
)

Add-Type -TypeDefinition @"
using System;
using System.Runtime.InteropServices;
public static class EvergreenTestInput {
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
    [DllImport("user32.dll")] public static extern void keybd_event(byte key, byte scan, uint flags, UIntPtr extra);
}
"@

$keyCodes = @{ W=0x57; A=0x41; S=0x53; D=0x44; Space=0x20; E=0x45; Escape=0x1B }
$game = Get-Process EvergreenVentures -ErrorAction Stop |
    Where-Object { $_.MainWindowHandle -ne [IntPtr]::Zero } |
    Sort-Object StartTime -Descending | Select-Object -First 1
[void][EvergreenTestInput]::SetForegroundWindow($game.MainWindowHandle)
Start-Sleep -Milliseconds 250
[EvergreenTestInput]::keybd_event($keyCodes[$Key], 0, 0, [UIntPtr]::Zero)
Start-Sleep -Milliseconds $HoldMilliseconds
[EvergreenTestInput]::keybd_event($keyCodes[$Key], 0, 2, [UIntPtr]::Zero)
Write-Output "Sent $Key for $HoldMilliseconds ms to $($game.MainWindowTitle)"
