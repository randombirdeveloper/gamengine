using System.Runtime.InteropServices;

namespace GameEngine.Editor.Services;

public static class NativeViewportService
{
    private const int GwlStyle = -16;
    private const uint WsChild = 0x40000000;
    private const uint WsVisible = 0x10000000;
    private const uint WsThickFrame = 0x00040000;
    private const uint WsCaption = 0x00C00000;
    private const int SwShow = 5;

    [DllImport("user32.dll", SetLastError = true)]
    private static extern IntPtr SetParent(IntPtr hWndChild, IntPtr hWndNewParent);

    [DllImport("user32.dll", SetLastError = true)]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static extern bool MoveWindow(IntPtr hWnd, int x, int y, int nWidth, int nHeight, [MarshalAs(UnmanagedType.Bool)] bool bRepaint);

    [DllImport("user32.dll", EntryPoint = "GetWindowLongW", SetLastError = true)]
    private static extern int GetWindowLong32(IntPtr hWnd, int nIndex);

    [DllImport("user32.dll", EntryPoint = "SetWindowLongW", SetLastError = true)]
    private static extern int SetWindowLong32(IntPtr hWnd, int nIndex, int dwNewLong);

    [DllImport("user32.dll", SetLastError = true)]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static extern bool ShowWindow(IntPtr hWnd, int nCmdShow);

    public static bool EmbedWindow(IntPtr childHwnd, IntPtr parentHwnd, int width, int height)
    {
        if (childHwnd == IntPtr.Zero || parentHwnd == IntPtr.Zero)
        {
            return false;
        }

        int style = GetWindowLong32(childHwnd, GwlStyle);
        style &= ~(int)(WsCaption | WsThickFrame);
        style |= (int)(WsChild | WsVisible);
        SetWindowLong32(childHwnd, GwlStyle, style);

        Marshal.SetLastPInvokeError(0);
        IntPtr previousParent = SetParent(childHwnd, parentHwnd);
        if (previousParent == IntPtr.Zero && Marshal.GetLastWin32Error() != 0) return false;
        ShowWindow(childHwnd, SwShow);
        return MoveWindow(childHwnd, 0, 0, width, height, true);
    }

    public static bool ResizeEmbeddedWindow(IntPtr childHwnd, int width, int height)
    {
        if (childHwnd == IntPtr.Zero)
        {
            return false;
        }
        return MoveWindow(childHwnd, 0, 0, width, height, true);
    }
}
