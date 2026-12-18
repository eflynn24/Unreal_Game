param(
    [Parameter(Mandatory=$true)][string]$OutputPath,
    [int]$WaitSeconds = 3
)

Start-Sleep -Seconds $WaitSeconds
Add-Type -AssemblyName System.Drawing
Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class EvergreenWindowCapture {
    public static uint MonitorDpiX = 96, MonitorDpiY = 96;
    public static int MonitorScalePercent = 100;
    [StructLayout(LayoutKind.Sequential)] public struct Rect { public int Left, Top, Right, Bottom; }
    [StructLayout(LayoutKind.Sequential)] public struct Point { public int X, Y; }
    [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr hWnd, out Rect rect);
    [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hWnd, out Rect rect);
    [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr hWnd, ref Point point);
    [DllImport("user32.dll")] public static extern uint GetDpiForWindow(IntPtr hWnd);
    [DllImport("user32.dll")] public static extern IntPtr MonitorFromWindow(IntPtr hWnd, uint flags);
    [DllImport("shcore.dll")] public static extern int GetDpiForMonitor(IntPtr monitor, int type, out uint dpiX, out uint dpiY);
    [DllImport("shcore.dll")] public static extern int GetScaleFactorForMonitor(IntPtr monitor, out int scalePercent);
    public static int ReadMonitorDpi(IntPtr hWnd) {
        IntPtr monitor = MonitorFromWindow(hWnd, 2);
        int result = GetScaleFactorForMonitor(monitor, out MonitorScalePercent);
        GetDpiForMonitor(monitor, 0, out MonitorDpiX, out MonitorDpiY);
        return result;
    }
}
'@

$game = Get-Process EvergreenVentures -ErrorAction Stop |
    Where-Object { $_.MainWindowHandle -ne [IntPtr]::Zero } |
    Sort-Object StartTime -Descending | Select-Object -First 1
$rect = New-Object EvergreenWindowCapture+Rect
$origin = New-Object EvergreenWindowCapture+Point
[void][EvergreenWindowCapture]::GetClientRect($game.MainWindowHandle, [ref]$rect)
[void][EvergreenWindowCapture]::ClientToScreen($game.MainWindowHandle, [ref]$origin)
$windowRect = New-Object EvergreenWindowCapture+Rect
[void][EvergreenWindowCapture]::GetWindowRect($game.MainWindowHandle, [ref]$windowRect)
$width = $rect.Right - $rect.Left
$height = $rect.Bottom - $rect.Top
[void][EvergreenWindowCapture]::ReadMonitorDpi($game.MainWindowHandle)
$dpiScale = [EvergreenWindowCapture]::MonitorScalePercent / 100.0
$width = [int][Math]::Round($width * $dpiScale)
$height = [int][Math]::Round($height * $dpiScale)
$origin.X = [int][Math]::Round(($windowRect.Left + 8) * $dpiScale)
$origin.Y = [int][Math]::Round(($windowRect.Top + 31) * $dpiScale)
$bitmap = New-Object System.Drawing.Bitmap $width, $height
$graphics = [System.Drawing.Graphics]::FromImage($bitmap)
$graphics.CopyFromScreen($origin.X, $origin.Y, 0, 0, $bitmap.Size)
$directory = Split-Path -Parent $OutputPath
New-Item -ItemType Directory -Force -Path $directory | Out-Null
$bitmap.Save($OutputPath, [System.Drawing.Imaging.ImageFormat]::Png)
$graphics.Dispose()
$bitmap.Dispose()
Write-Output "Captured $width x $height from $($game.MainWindowTitle) at ($($origin.X),$($origin.Y)) dpiScale=$dpiScale to $OutputPath"
