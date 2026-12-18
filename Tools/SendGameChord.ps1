param(
    [Parameter(Mandatory=$true)][string[]]$Keys,
    [int]$HoldMilliseconds = 250
)

$Keys = @($Keys | ForEach-Object { $_ -split ',' } | ForEach-Object { $_.Trim() })
$valid = @('W','A','S','D','Space','E','Escape')
foreach ($key in $Keys) { if ($key -notin $valid) { throw "Unsupported key: $key" } }
Add-Type -TypeDefinition @"
using System;
using System.Runtime.InteropServices;
public static class EvergreenChordInput {
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
    [DllImport("user32.dll")] public static extern void keybd_event(byte key, byte scan, uint flags, UIntPtr extra);
}
"@
$codes = @{ W=0x57; A=0x41; S=0x53; D=0x44; Space=0x20; E=0x45; Escape=0x1B }
$game = Get-Process EvergreenVentures -ErrorAction Stop |
    Where-Object { $_.MainWindowHandle -ne [IntPtr]::Zero } |
    Sort-Object StartTime -Descending | Select-Object -First 1
[void][EvergreenChordInput]::SetForegroundWindow($game.MainWindowHandle)
Start-Sleep -Milliseconds 200
foreach ($key in $Keys) { [EvergreenChordInput]::keybd_event($codes[$key], 0, 0, [UIntPtr]::Zero) }
Start-Sleep -Milliseconds $HoldMilliseconds
foreach ($key in $Keys) { [EvergreenChordInput]::keybd_event($codes[$key], 0, 2, [UIntPtr]::Zero) }
Write-Output "Sent $($Keys -join '+') for $HoldMilliseconds ms to $($game.MainWindowTitle)"
