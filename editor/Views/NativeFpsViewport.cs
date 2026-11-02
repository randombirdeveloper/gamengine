using System.Diagnostics;
using System.IO;
using System.Runtime.InteropServices;
using System.Windows;
using System.Windows.Interop;
using System.Windows.Threading;
using GameEngine.Editor.Models;
using GameEngine.Editor.Services;

namespace GameEngine.Editor.Views;

public sealed class NativeFpsViewport : HwndHost
{
    private const uint ChildStyle = 0x40000000 | 0x10000000 | 0x02000000;
    private const uint CloseMessage = 0x0010;
    private readonly DispatcherTimer _attachmentTimer = new() { Interval = TimeSpan.FromMilliseconds(50) };
    private readonly Stopwatch _startup = new();
    private Process? _process;
    private IntPtr _parentWindow;
    private IntPtr _gameWindow;
    private string? _snapshotPath;
    private string? _engineRoot;
    private Scene? _pendingScene;
    public bool IsRunning => _pendingScene != null || (_process is { HasExited: false });
    public bool IsAttached => _gameWindow != IntPtr.Zero && _process is { HasExited: false };
    public event Action<string>? Failed;

    [DllImport("user32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    private static extern IntPtr CreateWindowEx(uint extendedStyle, string className, string title, uint style,
        int x, int y, int width, int height, IntPtr parent, IntPtr menu, IntPtr instance, IntPtr parameter);
    [DllImport("user32.dll")]
    private static extern bool DestroyWindow(IntPtr window);
    [DllImport("user32.dll")]
    private static extern bool PostMessage(IntPtr window, uint message, IntPtr wParam, IntPtr lParam);

    public NativeFpsViewport()
    {
        Focusable = true;
        _attachmentTimer.Tick += OnAttachTick;
        SizeChanged += (_, _) => ResizeGame();
        Unloaded += (_, _) => Stop();
    }

    public void Start(string workspace, Scene scene)
    {
        Stop();
        try
        {
            _engineRoot = NativeRuntimePaths.ResolveEngineRoot(workspace);
            _pendingScene = scene.Clone();
            if (_parentWindow != IntPtr.Zero) Launch();
        }
        catch (Exception exception) { Stop(); Failed?.Invoke(exception.Message); }
    }

    protected override HandleRef BuildWindowCore(HandleRef parent)
    {
        _parentWindow = CreateWindowEx(0, "STATIC", "", ChildStyle, 0, 0, 640, 360,
            parent.Handle, IntPtr.Zero, IntPtr.Zero, IntPtr.Zero);
        if (_parentWindow == IntPtr.Zero) throw new System.ComponentModel.Win32Exception(Marshal.GetLastWin32Error());
        if (_pendingScene != null) Launch();
        return new HandleRef(this, _parentWindow);
    }

    private void Launch()
    {
        if (_pendingScene == null || _engineRoot == null) return;
        try
        {
            string userRoot = Path.Combine(_engineRoot, "data", "user");
            Directory.CreateDirectory(userRoot);
            string snapshotName = "editor_play_" + Guid.NewGuid().ToString("N") + ".scene";
            _snapshotPath = Path.Combine(userRoot, snapshotName);
            SceneSerializer.SaveScene(_pendingScene, _snapshotPath);
            _pendingScene = null;
            var start = new ProcessStartInfo(NativeRuntimePaths.FindExecutable(_engineRoot))
            {
                WorkingDirectory = _engineRoot, UseShellExecute = false, CreateNoWindow = true,
                WindowStyle = ProcessWindowStyle.Hidden
            };
            foreach (string argument in new[] { "--scene", "@user://" + snapshotName }) start.ArgumentList.Add(argument);
            _process = Process.Start(start) ?? throw new InvalidOperationException("Native FPS process did not start.");
            _startup.Restart();
            _attachmentTimer.Start();
        }
        catch (Exception exception) { Stop(); Failed?.Invoke(exception.Message); }
    }

    private void OnAttachTick(object? sender, EventArgs arguments)
    {
        if (_process == null) return;
        _process.Refresh();
        if (_process.HasExited || _startup.Elapsed > TimeSpan.FromSeconds(30))
        {
            string reason = _process.HasExited ? $"Native FPS stopped with exit code {_process.ExitCode}." : "Native FPS startup timed out.";
            Stop(); Failed?.Invoke(reason); return;
        }
        IntPtr window = _process.MainWindowHandle;
        if (window == IntPtr.Zero) return;
        if (!NativeViewportService.EmbedWindow(window, _parentWindow, PixelWidth, PixelHeight))
        {
            Stop(); Failed?.Invoke("Native FPS window could not be attached."); return;
        }
        _gameWindow = window;
        _attachmentTimer.Stop();
    }

    private int PixelWidth => Math.Max(1, (int)Math.Ceiling(ActualWidth * System.Windows.Media.VisualTreeHelper.GetDpi(this).DpiScaleX));
    private int PixelHeight => Math.Max(1, (int)Math.Ceiling(ActualHeight * System.Windows.Media.VisualTreeHelper.GetDpi(this).DpiScaleY));
    private void ResizeGame()
    {
        if (_gameWindow != IntPtr.Zero) NativeViewportService.ResizeEmbeddedWindow(_gameWindow, PixelWidth, PixelHeight);
    }

    public void Stop()
    {
        _pendingScene = null;
        _attachmentTimer.Stop();
        Process? process = _process;
        _process = null;
        if (process != null)
        {
            try
            {
                if (!process.HasExited)
                {
                    if (_gameWindow != IntPtr.Zero) PostMessage(_gameWindow, CloseMessage, IntPtr.Zero, IntPtr.Zero);
                    else process.CloseMainWindow();
                    if (!process.WaitForExit(2000)) { process.Kill(true); process.WaitForExit(); }
                }
            }
            catch (InvalidOperationException) { }
            finally { process.Dispose(); }
        }
        _gameWindow = IntPtr.Zero;
        if (_snapshotPath != null && File.Exists(_snapshotPath)) File.Delete(_snapshotPath);
        _snapshotPath = null;
    }

    protected override void DestroyWindowCore(HandleRef window)
    {
        Stop();
        DestroyWindow(window.Handle);
        _parentWindow = IntPtr.Zero;
    }
}
