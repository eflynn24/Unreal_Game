param(
    [Parameter(Mandatory=$true)][string]$OutputPath,
    [int]$DurationSeconds = 120
)

$ffmpeg = (Get-Command ffmpeg.exe -ErrorAction SilentlyContinue).Source
if (-not $ffmpeg) {
    $ffmpeg = "$env:LOCALAPPDATA\Microsoft\WinGet\Packages\Gyan.FFmpeg.Essentials_Microsoft.Winget.Source_8wekyb3d8bbwe\ffmpeg-9.0.2-essentials_build\bin\ffmpeg.exe"
}
if (-not (Test-Path $ffmpeg)) { throw "FFmpeg was not found." }

Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class EvergreenVideoCapture {
    public static uint DpiX = 96, DpiY = 96;
    public static int Scale = 100;
    [StructLayout(LayoutKind.Sequential)] public struct Rect { public int Left, Top, Right, Bottom; }
    [StructLayout(LayoutKind.Sequential)] public struct Point { public int X, Y; }
    [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr hWnd, out Rect rect);
    [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hWnd, out Rect rect);
    [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr hWnd, ref Point point);
    [DllImport("user32.dll")] public static extern IntPtr MonitorFromWindow(IntPtr hWnd, uint flags);
    [DllImport("shcore.dll")] public static extern int GetScaleFactorForMonitor(IntPtr monitor, out int scalePercent);
    [DllImport("shcore.dll")] public static extern int GetDpiForMonitor(IntPtr monitor, int type, out uint dpiX, out uint dpiY);
    public static void ReadDpi(IntPtr hWnd) {
        IntPtr monitor = MonitorFromWindow(hWnd, 2);
        GetScaleFactorForMonitor(monitor, out Scale);
        GetDpiForMonitor(monitor, 0, out DpiX, out DpiY);
    }
}
'@

$game = $null
for ($attempt = 0; $attempt -lt 60 -and -not $game; $attempt++) {
    $game = Get-Process EvergreenVentures -ErrorAction SilentlyContinue |
        Where-Object { $_.MainWindowHandle -ne [IntPtr]::Zero } |
        Sort-Object StartTime -Descending | Select-Object -First 1
    if (-not $game) { Start-Sleep -Milliseconds 500 }
}
if (-not $game) { throw "The Evergreen Ventures game window did not appear within 30 seconds." }
$client = New-Object EvergreenVideoCapture+Rect
$window = New-Object EvergreenVideoCapture+Rect
$origin = New-Object EvergreenVideoCapture+Point
[void][EvergreenVideoCapture]::GetClientRect($game.MainWindowHandle, [ref]$client)
[void][EvergreenVideoCapture]::GetWindowRect($game.MainWindowHandle, [ref]$window)
[void][EvergreenVideoCapture]::ClientToScreen($game.MainWindowHandle, [ref]$origin)
[void][EvergreenVideoCapture]::ReadDpi($game.MainWindowHandle)
$scale = [EvergreenVideoCapture]::Scale / 100.0
$width = [int][Math]::Round(($client.Right - $client.Left) * $scale)
$height = [int][Math]::Round(($client.Bottom - $client.Top) * $scale)
$origin.X = [int][Math]::Round(($window.Left + 8) * $scale)
$origin.Y = [int][Math]::Round(($window.Top + 31) * $scale)

$directory = Split-Path -Parent $OutputPath
New-Item -ItemType Directory -Force -Path $directory | Out-Null
$arguments = @(
    '-hide_banner','-loglevel','warning','-y','-f','gdigrab','-framerate','30','-draw_mouse','1',
    '-offset_x',"$($origin.X)",'-offset_y',"$($origin.Y)",'-video_size',"${width}x${height}",
    '-i','desktop','-t',"$DurationSeconds",'-an','-vf','pad=ceil(iw/2)*2:ceil(ih/2)*2',
    '-c:v','libx264','-preset','ultrafast',
    '-crf','25','-pix_fmt','yuv420p',$OutputPath
)
Write-Output "Recording $width x $height from $($game.MainWindowTitle) for $DurationSeconds seconds to $OutputPath"
& $ffmpeg @arguments
if ($LASTEXITCODE -ne 0) { throw "FFmpeg exited with code $LASTEXITCODE" }
