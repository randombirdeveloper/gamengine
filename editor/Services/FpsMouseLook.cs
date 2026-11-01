using System.Runtime.InteropServices;
using System.Windows;
using System.Windows.Input;

namespace GameEngine.Editor.Services;

[StructLayout(LayoutKind.Sequential)]
public struct Win32Point
{
    public int X;
    public int Y;
}

public static class FpsMouseLook
{
    [DllImport("user32.dll")]
    [return: MarshalAs(UnmanagedType.Bool)]
    public static extern bool GetCursorPos(out Win32Point lpPoint);

    [DllImport("user32.dll")]
    [return: MarshalAs(UnmanagedType.Bool)]
    public static extern bool SetCursorPos(int x, int y);

    [DllImport("user32.dll")]
    public static extern int ShowCursor([MarshalAs(UnmanagedType.Bool)] bool bShow);

    public static bool IsLocked { get; private set; }

    public static void Lock(UIElement element)
    {
        if (IsLocked) return;
        IsLocked = true;
        Mouse.OverrideCursor = Cursors.None;
        element.Focus();
        element.CaptureMouse();
        if (element.RenderSize.Width > 0 && element.RenderSize.Height > 0)
        {
            Point center = element.PointToScreen(new Point(element.RenderSize.Width * 0.5, element.RenderSize.Height * 0.5));
            SetCursorPos((int)center.X, (int)center.Y);
        }
    }

    public static void Unlock(UIElement? element = null)
    {
        if (!IsLocked) return;
        IsLocked = false;
        Mouse.OverrideCursor = null;
        element?.ReleaseMouseCapture();
    }

    public static bool GetMovement(UIElement element, out double deltaX, out double deltaY)
    {
        deltaX = 0;
        deltaY = 0;
        if (!IsLocked || !element.IsVisible || element.RenderSize.Width <= 0 || element.RenderSize.Height <= 0) return false;
        if (!GetCursorPos(out Win32Point cur)) return false;
        Point center = element.PointToScreen(new Point(element.RenderSize.Width * 0.5, element.RenderSize.Height * 0.5));
        int cx = (int)center.X, cy = (int)center.Y;
        int dx = cur.X - cx, dy = cur.Y - cy;
        if (dx == 0 && dy == 0) return false;
        SetCursorPos(cx, cy);
        deltaX = dx;
        deltaY = dy;
        return true;
    }
}
