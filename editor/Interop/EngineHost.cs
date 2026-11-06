using System.IO;
using System.Reflection;
using System.Runtime.InteropServices;

namespace GameEngine.Editor.Interop;

public sealed partial class EngineHost : IDisposable
{
    public const uint ExpectedAbiVersion = 20000;
    private static bool s_resolverConfigured;

    private IntPtr _handle;
    private readonly HostLogCallback _logCallback;
    private bool _isDisposed;

    public event Action<int, string>? LogReceived;

    public bool IsInitialized => _handle != IntPtr.Zero && NativeMethods.host_is_initialized(_handle);
    public ulong TickCount => _handle != IntPtr.Zero ? NativeMethods.host_get_tick_count(_handle) : 0;
    public ulong FrameArenaUsed => _handle != IntPtr.Zero ? NativeMethods.host_get_frame_arena_used(_handle) : 0;
    public ulong FrameArenaCapacity => _handle != IntPtr.Zero ? NativeMethods.host_get_frame_arena_capacity(_handle) : 0;
    public uint PhysicsBodyCount => _handle != IntPtr.Zero ? NativeMethods.host_get_physics_body_count(_handle) : 0;
    public IntPtr NativeHandle => _handle;

    public static void ConfigureDllResolver(string searchDirectory)
    {
        if (s_resolverConfigured) return;
        s_resolverConfigured = true;

        NativeLibrary.SetDllImportResolver(typeof(NativeMethods).Assembly, (libraryName, assembly, searchPath) =>
        {
            if (libraryName == "engine.dll" || libraryName == "engine")
            {
                string[] dirs = { searchDirectory, AppDomain.CurrentDomain.BaseDirectory };
                foreach (string d in dirs)
                {
                    string sdlPath = Path.Combine(d, "SDL3.dll");
                    if (File.Exists(sdlPath)) NativeLibrary.TryLoad(sdlPath, out _);
                    string candidate = Path.Combine(d, "engine.dll");
                    if (File.Exists(candidate) && NativeLibrary.TryLoad(candidate, out IntPtr loaded))
                    {
                        return loaded;
                    }
                }
            }
            return IntPtr.Zero;
        });
    }

    public EngineHost(string projectPath, uint viewportWidth = 1280, uint viewportHeight = 720, bool isHeadless = false)
    {
        uint actualAbi = NativeMethods.host_abi_version();
        if (actualAbi != ExpectedAbiVersion)
        {
            throw new EngineHostException($"Engine ABI mismatch: expected {ExpectedAbiVersion}, got {actualAbi}");
        }

        var config = new HostConfig
        {
            ProjectPath = projectPath,
            ViewportWidth = viewportWidth,
            ViewportHeight = viewportHeight,
            IsHeadless = isHeadless
        };

        HostResult result = NativeMethods.host_create(ref config, IntPtr.Zero, out _handle);
        if (result != HostResult.Ok || _handle == IntPtr.Zero)
        {
            throw new EngineHostException(result, "Failed to initialize native EngineHost");
        }

        _logCallback = OnNativeLog;
        NativeMethods.host_set_log_callback(_handle, _logCallback, IntPtr.Zero);
    }

    private void OnNativeLog(int level, string message, IntPtr userData)
    {
        LogReceived?.Invoke(level, message);
    }

    public void Tick(float deltaSeconds)
    {
        if (_isDisposed || _handle == IntPtr.Zero)
        {
            throw new ObjectDisposedException(nameof(EngineHost));
        }

        HostResult res = NativeMethods.host_tick(_handle, deltaSeconds);
        if (res != HostResult.Ok)
        {
            string err = GetLastError();
            throw new EngineHostException(res, $"host_tick failed: {err}");
        }
    }

    public void Undo()
    {
        ThrowIfDisposed();
        HostResult res = NativeMethods.host_history_undo(_handle);
        if (res != HostResult.Ok) throw new EngineHostException(res, "Undo failed");
    }

    public void Redo()
    {
        ThrowIfDisposed();
        HostResult res = NativeMethods.host_history_redo(_handle);
        if (res != HostResult.Ok) throw new EngineHostException(res, "Redo failed");
    }

    public bool CanUndo => _handle != IntPtr.Zero && NativeMethods.host_history_can_undo(_handle);
    public bool CanRedo => _handle != IntPtr.Zero && NativeMethods.host_history_can_redo(_handle);
    public uint HistoryCount => _handle != IntPtr.Zero ? NativeMethods.host_history_count(_handle) : 0;

    public void ClearHistory()
    {
        ThrowIfDisposed();
        NativeMethods.host_history_clear(_handle);
    }

    public void StartPlay()
    {
        ThrowIfDisposed();
        HostResult res = NativeMethods.host_play_start(_handle);
        if (res != HostResult.Ok) throw new EngineHostException(res, "Failed to start play");
    }

    public void PausePlay()
    {
        ThrowIfDisposed();
        HostResult res = NativeMethods.host_play_pause(_handle);
        if (res != HostResult.Ok) throw new EngineHostException(res, "Failed to pause play");
    }

    public void StepPlay()
    {
        ThrowIfDisposed();
        HostResult res = NativeMethods.host_play_step(_handle);
        if (res != HostResult.Ok) throw new EngineHostException(res, "Failed to step play");
    }

    public void StopPlay()
    {
        ThrowIfDisposed();
        HostResult res = NativeMethods.host_play_stop(_handle);
        if (res != HostResult.Ok) throw new EngineHostException(res, "Failed to stop play");
    }

    public HostPlayState PlayState => _handle != IntPtr.Zero ? NativeMethods.host_play_get_state(_handle) : HostPlayState.Stopped;
    public bool IsPlaying => _handle != IntPtr.Zero && NativeMethods.host_play_is_playing(_handle);

    public bool IsGameMode
    {
        get => _handle != IntPtr.Zero && NativeMethods.host_is_game_mode(_handle);
        set { if (_handle != IntPtr.Zero) NativeMethods.host_set_game_mode(_handle, value); }
    }

    private void ThrowIfDisposed()
    {
        if (_isDisposed || _handle == IntPtr.Zero) throw new ObjectDisposedException(nameof(EngineHost));
    }

    public string GetLastError()
    {
        if (_handle == IntPtr.Zero) return "Host handle is null";
        IntPtr ptr = NativeMethods.host_last_error(_handle);
        return ptr != IntPtr.Zero ? (Marshal.PtrToStringAnsi(ptr) ?? "") : "";
    }

    public void SendScancode(uint scancode, bool isDown)
    {
        if (_handle != IntPtr.Zero && !_isDisposed)
        {
            NativeMethods.host_input_key(_handle, scancode, isDown);
        }
    }

    public void OpenProject(string projectPath)
    {
        ThrowIfDisposed();
        HostResult res = NativeMethods.host_project_open(_handle, projectPath, (nuint)projectPath.Length);
        if (res != HostResult.Ok) throw new EngineHostException(res, $"Failed to open project: {GetLastError()}");
    }

    public void CloseProject()
    {
        ThrowIfDisposed();
        HostResult res = NativeMethods.host_project_close(_handle);
        if (res != HostResult.Ok) throw new EngineHostException(res, $"Failed to close project: {GetLastError()}");
    }

    public HostMetrics ReadMetrics()
    {
        ThrowIfDisposed();
        NativeMethods.host_metrics_read(_handle, out HostMetrics metrics);
        return metrics;
    }

    public ulong PollChanges()
    {
        ThrowIfDisposed();
        NativeMethods.host_change_poll(_handle, out ulong changes);
        return changes;
    }

    public void SubmitInput(HostInputEvent ev)
    {
        if (_handle != IntPtr.Zero && !_isDisposed)
        {
            NativeMethods.host_input_submit(_handle, ref ev);
        }
    }

    public void Dispose()
    {
        if (_isDisposed) return;
        _isDisposed = true;

        if (_handle != IntPtr.Zero)
        {
            NativeMethods.host_set_log_callback(_handle, null!, IntPtr.Zero);
            NativeMethods.host_destroy(_handle);
            _handle = IntPtr.Zero;
        }
    }
}
