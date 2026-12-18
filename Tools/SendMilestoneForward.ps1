$ErrorActionPreference='Stop'
$Root='C:\Users\elain\UnrealBuild\EvergreenVentures-ReceptionMilestone'
$Out="$Root\Evidence\Refinement"
New-Item -ItemType Directory -Force $Out | Out-Null
Add-Type @'
using System;using System.Text;using System.Collections.Generic;using System.Runtime.InteropServices;
public class EvergreenPreviewWindows {
 public static IntPtr Preview=IntPtr.Zero;
 [DllImport("user32.dll")]public static extern void keybd_event(byte key,byte scan,uint flags,UIntPtr extra);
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

$title=[EvergreenPreviewWindows]::Find();if(-not $title){throw 'No active game preview window; no input was sent.'}
[void][EvergreenPreviewWindows]::SetForegroundWindow([EvergreenPreviewWindows]::Preview)
Start-Sleep -Milliseconds 150
[EvergreenPreviewWindows]::keybd_event(0x57,0,0,[UIntPtr]::Zero)
Start-Sleep -Milliseconds 220
[EvergreenPreviewWindows]::keybd_event(0x57,0,2,[UIntPtr]::Zero)
Write-Output "Sent a short forward movement to $title"
