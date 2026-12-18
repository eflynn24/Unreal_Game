$code = @"
using System;
using System.Runtime.InteropServices;
public static class DelayedMouse {
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x,int y);
  [DllImport("user32.dll")] public static extern void mouse_event(uint flags,uint dx,uint dy,uint data,UIntPtr extra);
}
"@
Add-Type -TypeDefinition $code
Start-Sleep -Seconds 8
[void][DelayedMouse]::SetCursorPos(292,862)
[DelayedMouse]::mouse_event(0x0002,0,0,0,[UIntPtr]::Zero)
[DelayedMouse]::mouse_event(0x0004,0,0,0,[UIntPtr]::Zero)
Start-Sleep -Seconds 30
