Add-Type @"
using System;
using System.Text;
using System.Runtime.InteropServices;
public static class EvergreenWindowFocus {
    [DllImport("user32.dll")] public static extern bool ShowWindowAsync(IntPtr handle, int command);
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr handle);
    [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] public static extern int GetWindowText(IntPtr handle, StringBuilder text, int count);
    [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr handle, out uint processId);
}
"@

$editor = Get-Process UnrealEditor -ErrorAction Stop | Where-Object { $_.MainWindowHandle -ne 0 } | Select-Object -First 1
[void][EvergreenWindowFocus]::ShowWindowAsync($editor.MainWindowHandle, 9)
[void][EvergreenWindowFocus]::SetForegroundWindow($editor.MainWindowHandle)
Start-Sleep -Milliseconds 800
$foreground = [EvergreenWindowFocus]::GetForegroundWindow()
$title = New-Object System.Text.StringBuilder 512
[void][EvergreenWindowFocus]::GetWindowText($foreground, $title, $title.Capacity)
[uint32]$foregroundProcessId = 0
[void][EvergreenWindowFocus]::GetWindowThreadProcessId($foreground, [ref]$foregroundProcessId)
[pscustomobject]@{ ProcessId=$foregroundProcessId; Title=$title.ToString() } | Format-List
