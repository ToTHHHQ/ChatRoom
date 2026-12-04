param(
    [int]$ProcessId,
    [int]$X,
    [int]$Y
)

Add-Type @"
using System;
using System.Runtime.InteropServices;
public class WinClick {
    [StructLayout(LayoutKind.Sequential)]
    public struct POINT { public int X, Y; }
    [StructLayout(LayoutKind.Sequential)]
    public struct RECT { public int Left, Top, Right, Bottom; }
    [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hWnd, out RECT lpRect);
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
    [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
    [DllImport("user32.dll")] public static extern void mouse_event(uint dwFlags, uint dx, uint dy, uint dwData, IntPtr dwExtraInfo);
    [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
}
"@

[WinClick]::SetProcessDPIAware() | Out-Null

$proc = Get-Process -Id $ProcessId
$hwnd = $proc.MainWindowHandle
$rect = New-Object WinClick+RECT
[WinClick]::GetWindowRect($hwnd, [ref]$rect) | Out-Null

[WinClick]::SetForegroundWindow($hwnd) | Out-Null
Start-Sleep -Milliseconds 400

$sx = $rect.Left + $X
$sy = $rect.Top + $Y
[WinClick]::SetCursorPos($sx, $sy) | Out-Null
Start-Sleep -Milliseconds 150
[WinClick]::mouse_event(0x0002, 0, 0, 0, [IntPtr]::Zero)
Start-Sleep -Milliseconds 80
[WinClick]::mouse_event(0x0004, 0, 0, 0, [IntPtr]::Zero)

"clicked at $sx,$sy (window origin $($rect.Left),$($rect.Top))"
