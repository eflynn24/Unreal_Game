$code = @"
using System;
using System.Text;
using System.Runtime.InteropServices;
public class WinApi {
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left,Top,Right,Bottom; }
  public delegate bool EnumWindowsProc(IntPtr hWnd, IntPtr lParam);
  [DllImport("user32.dll")] public static extern bool EnumWindows(EnumWindowsProc cb, IntPtr lp);
  [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr hWnd, out uint processId);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr hWnd, StringBuilder text, int count);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetClassName(IntPtr hWnd, StringBuilder text, int count);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr hWnd);
  [DllImport("user32.dll")] public static extern bool IsIconic(IntPtr hWnd);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hWnd, out RECT rect);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern bool ShowWindowAsync(IntPtr hWnd, int cmd);
  [DllImport("user32.dll")] public static extern bool BringWindowToTop(IntPtr hWnd);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
  [DllImport("user32.dll")] public static extern bool AttachThreadInput(uint a,uint b,bool attach);
  [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
}
"@
Add-Type -TypeDefinition $code
$windows = New-Object System.Collections.Generic.List[object]
[WinApi]::EnumWindows({ param($h,$l)
  [uint32]$windowProcessId=0
  [void][WinApi]::GetWindowThreadProcessId($h,[ref]$windowProcessId)
  $p=Get-Process -Id $windowProcessId -ErrorAction SilentlyContinue
  if($p -and $p.ProcessName -in @('UnrealEditor','EpicGamesLauncher')) {
    $title=New-Object Text.StringBuilder 256; $class=New-Object Text.StringBuilder 128; $rect=New-Object WinApi+RECT
    [void][WinApi]::GetWindowText($h,$title,256); [void][WinApi]::GetClassName($h,$class,128); [void][WinApi]::GetWindowRect($h,[ref]$rect)
    $windows.Add([pscustomobject]@{Pid=$windowProcessId;Hwnd=$h;Visible=[WinApi]::IsWindowVisible($h);Minimized=[WinApi]::IsIconic($h);Title=$title.ToString();Class=$class.ToString();Rect="$($rect.Left),$($rect.Top),$($rect.Right),$($rect.Bottom)"})
  }
  return $true
},[IntPtr]::Zero)
$windows | Format-Table -AutoSize
$target=$windows | Where-Object {$_.Pid -eq (Get-Process UnrealEditor).Id -and $_.Title -eq 'EvergreenVentures - Unreal Editor'} | Select-Object -First 1
if($target) {
  [void][WinApi]::ShowWindowAsync($target.Hwnd,9)
  $foreground=[WinApi]::GetForegroundWindow(); [uint32]$fgpid=0; $fgThread=[WinApi]::GetWindowThreadProcessId($foreground,[ref]$fgpid); [uint32]$targetPid=0; $targetThread=[WinApi]::GetWindowThreadProcessId($target.Hwnd,[ref]$targetPid)
  [void][WinApi]::AttachThreadInput($fgThread,$targetThread,$true)
  [void][WinApi]::BringWindowToTop($target.Hwnd); $result=[WinApi]::SetForegroundWindow($target.Hwnd)
  [void][WinApi]::AttachThreadInput($fgThread,$targetThread,$false)
  Start-Sleep -Milliseconds 600
  $foreground=[WinApi]::GetForegroundWindow(); [uint32]$fgpid=0; [void][WinApi]::GetWindowThreadProcessId($foreground,[ref]$fgpid)
  "Foreground PID=$fgpid SetForeground=$result"
  Add-Type -TypeDefinition 'using System; using System.Runtime.InteropServices; namespace EvergreenUI { public static class MouseUI { [DllImport("user32.dll")] public static extern bool SetCursorPos(int x,int y); [DllImport("user32.dll")] public static extern void mouse_event(uint flags,uint dx,uint dy,uint data,UIntPtr extra); } }'
  Start-Sleep -Milliseconds 500
  [void][EvergreenUI.MouseUI]::SetCursorPos(1673,408)
  [EvergreenUI.MouseUI]::mouse_event(0x0002,0,0,0,[UIntPtr]::Zero)
  [EvergreenUI.MouseUI]::mouse_event(0x0004,0,0,0,[UIntPtr]::Zero)
  Start-Sleep -Milliseconds 500
}

Start-Sleep -Seconds 120
