using System.Runtime.InteropServices;

namespace GameEngine.Editor.Interop;

public enum HostResult : int
{
    Ok = 0,
    ErrGeneric = 1,
    ErrInvalidArgument = 2,
    ErrOutOfMemory = 3,
    ErrNotFound = 4,
    ErrCapacityExceeded = 5,
    ErrIoFailure = 6,
    ErrNotSupported = 7
}

public enum HostViewKind : int
{
    Scene = 0,
    Game = 1,
    Pip = 2
}

public enum HostPlayState : int
{
    Stopped = 0,
    Playing = 1,
    Paused = 2
}

[StructLayout(LayoutKind.Sequential)]
public struct HostFrame
{
    public IntPtr Pixels;
    public uint Width;
    public uint Height;
    public uint StrideBytes;
}

[StructLayout(LayoutKind.Sequential)]
public struct HostConfig
{
    [MarshalAs(UnmanagedType.LPUTF8Str)]
    public string? ProjectPath;
    public uint ViewportWidth;
    public uint ViewportHeight;
    [MarshalAs(UnmanagedType.I1)]
    public bool IsHeadless;
}

[StructLayout(LayoutKind.Sequential)]
public struct HostTransformData
{
    public float PosX;
    public float PosY;
    public float PosZ;
    public float RotX;
    public float RotY;
    public float RotZ;
    public float RotW;
    public float ScaleX;
    public float ScaleY;
    public float ScaleZ;
}

[UnmanagedFunctionPointer(CallingConvention.Cdecl)]
public delegate void HostLogCallback(
    int level,
    [MarshalAs(UnmanagedType.LPUTF8Str)] string message,
    IntPtr userData);

[StructLayout(LayoutKind.Sequential)]
public struct HostMetrics
{
    public ulong TickCount;
    public ulong FrameArenaUsedBytes;
    public ulong FrameArenaCapacityBytes;
    public uint ActiveEntityCount;
    public uint PhysicsBodyCount;
    public float LastDeltaTime;
    public float Fps;
}

public enum HostInputEventKind : uint
{
    None = 0,
    KeyDown = 1,
    KeyUp = 2,
    MouseMove = 3,
    MouseButtonDown = 4,
    MouseButtonUp = 5,
    MouseWheel = 6
}

[StructLayout(LayoutKind.Sequential)]
public struct HostInputEvent
{
    public uint Kind;
    public uint Scancode;
    public uint MouseButton;
    public float MouseX;
    public float MouseY;
    public float WheelDelta;
    public uint Modifiers;
}

[StructLayout(LayoutKind.Sequential)]
public struct HostPickResult
{
    public ulong HitEntity;
    public float HitX;
    public float HitY;
    public float HitZ;
    public float Distance;
    [MarshalAs(UnmanagedType.I1)]
    public bool HasHit;
}
