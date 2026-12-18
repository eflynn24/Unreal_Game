param([string]$OutputPath)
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

Add-Type -AssemblyName System.Drawing
$title=[EvergreenPreviewWindows]::Find();if(-not $title){throw 'No game preview found'}
$r=New-Object EvergreenPreviewWindows+Rect;$p=New-Object EvergreenPreviewWindows+Point
[void][EvergreenPreviewWindows]::GetClientRect([EvergreenPreviewWindows]::Preview,[ref]$r)
[void][EvergreenPreviewWindows]::ClientToScreen([EvergreenPreviewWindows]::Preview,[ref]$p)
$im=New-Object Drawing.Bitmap ($r.Right-$r.Left),($r.Bottom-$r.Top)
$g=[Drawing.Graphics]::FromImage($im);$g.CopyFromScreen($p.X,$p.Y,0,0,$im.Size)
$im.Save($OutputPath,[Drawing.Imaging.ImageFormat]::Png);$g.Dispose();$im.Dispose()
