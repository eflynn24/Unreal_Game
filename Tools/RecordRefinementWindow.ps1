param([int]$DurationSeconds=600)
$ErrorActionPreference='Stop'
$Root='C:\Users\elain\UnrealBuild\EvergreenVentures-ReceptionMilestone'
$Out="$Root\Evidence\Refinement"
New-Item -ItemType Directory -Force $Out | Out-Null
Add-Type @'
using System;using System.Text;using System.Collections.Generic;using System.Runtime.InteropServices;
public class EvergreenPreviewWindows {
 public static IntPtr Preview=IntPtr.Zero;
 public delegate bool Callback(IntPtr hwnd,IntPtr unused);
 [StructLayout(LayoutKind.Sequential)] public struct Rect{public int Left,Top,Right,Bottom;}
 [StructLayout(LayoutKind.Sequential)] public struct Point{public int X,Y;}
 [DllImport("user32.dll")]public static extern bool EnumWindows(Callback cb,IntPtr unused);
 [DllImport("user32.dll")]public static extern int GetWindowText(IntPtr hwnd,StringBuilder text,int size);
 [DllImport("user32.dll")]public static extern bool IsWindowVisible(IntPtr hwnd);
 [DllImport("user32.dll")]public static extern bool IsWindow(IntPtr hwnd);
 [DllImport("user32.dll")]public static extern bool SetForegroundWindow(IntPtr hwnd);
 [DllImport("user32.dll")]public static extern IntPtr SetThreadDpiAwarenessContext(IntPtr context);
 [DllImport("user32.dll")]public static extern bool SetWindowPos(IntPtr hwnd,IntPtr after,int x,int y,int w,int h,uint flags);
 [DllImport("user32.dll")]public static extern bool GetClientRect(IntPtr h,out Rect r);
 [DllImport("user32.dll")]public static extern bool ClientToScreen(IntPtr h,ref Point p);
 public static string Find(){string title=null;SetThreadDpiAwarenessContext(new IntPtr(-4));EnumWindows((h,p)=>{var s=new StringBuilder(1024);GetWindowText(h,s,1024);if(IsWindowVisible(h)&&s.ToString().Contains("EvergreenVentures Preview")){Preview=h;title=s.ToString();SetWindowPos(h,new IntPtr(-1),100,100,1280,760,0x40);SetForegroundWindow(h);}return true;},IntPtr.Zero);return title;}
}
'@
$Title=$null
for($i=0;$i -lt 240 -and -not $Title;$i++){$Title=[EvergreenPreviewWindows]::Find();if(-not $Title){Start-Sleep -Milliseconds 500}}
if(-not $Title){throw 'No game preview window appeared. No desktop recording was made.'}
[void][EvergreenPreviewWindows]::SetThreadDpiAwarenessContext([IntPtr](-4))
$r=New-Object EvergreenPreviewWindows+Rect;$origin=New-Object EvergreenPreviewWindows+Point
[void][EvergreenPreviewWindows]::GetClientRect([EvergreenPreviewWindows]::Preview,[ref]$r)
[void][EvergreenPreviewWindows]::ClientToScreen([EvergreenPreviewWindows]::Preview,[ref]$origin)
$width=$r.Right-$r.Left;$height=$r.Bottom-$r.Top
$ffmpeg="$env:LOCALAPPDATA\Microsoft\WinGet\Packages\Gyan.FFmpeg.Essentials_Microsoft.Winget.Source_8wekyb3d8bbwe\ffmpeg-9.0.2-essentials_build\bin\ffmpeg.exe"
$stop="$Out\stop-loopback.flag";Remove-Item $stop -ErrorAction SilentlyContinue
$audio=Start-Process "$Root\Saved\RecordingEnv\Scripts\python.exe" -ArgumentList @("$Root\Tools\RecordLoopback.py","$Out\Tutorial-loopback.wav",$DurationSeconds,$stop) -WindowStyle Hidden -RedirectStandardOutput "$Out\loopback.log" -RedirectStandardError "$Out\loopback-error.log" -PassThru
$psi=New-Object System.Diagnostics.ProcessStartInfo
$psi.FileName=$ffmpeg;$psi.UseShellExecute=$false;$psi.CreateNoWindow=$true;$psi.RedirectStandardInput=$true;$psi.RedirectStandardError=$true
$psi.Arguments="-hide_banner -loglevel warning -y -f gdigrab -framerate 30 -draw_mouse 0 -offset_x $($origin.X) -offset_y $($origin.Y) -video_size ${width}x${height} -i desktop -t $DurationSeconds -an -vf scale=1280:-2 -c:v libx264 -preset ultrafast -crf 24 -pix_fmt yuv420p -movflags +faststart `"$Out\Tutorial-continuous-video.mp4`""
$video=New-Object System.Diagnostics.Process;$video.StartInfo=$psi
[void]$video.Start();$errors=$video.StandardError.ReadToEndAsync();$watch=[System.Diagnostics.Stopwatch]::StartNew()
Write-Output "Recording only game client: $Title; $width x $height at $($origin.X),$($origin.Y)"
while(-not $video.HasExited -and $watch.Elapsed.TotalSeconds -lt $DurationSeconds -and [EvergreenPreviewWindows]::IsWindow([EvergreenPreviewWindows]::Preview)){Start-Sleep -Milliseconds 100}
if(-not $video.HasExited){$video.StandardInput.WriteLine('q')}
$video.WaitForExit();$errors.Result | Set-Content "$Out\video-capture.log"
Set-Content $stop 'stop';$audio.WaitForExit()
$ErrorActionPreference='Continue'
& $ffmpeg -hide_banner -loglevel error -y -i "$Out\Tutorial-continuous-video.mp4" -i "$Out\Tutorial-loopback.wav" -map 0:v -map 1:a -c:v copy -c:a aac -b:a 160k -shortest "$Out\Tutorial-continuous.mp4"
Write-Output "Continuous recording saved. Video exit=$($video.ExitCode), audio exit=$($audio.ExitCode)"
