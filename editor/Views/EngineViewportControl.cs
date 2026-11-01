using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using GameEngine.Editor.Interop;

namespace GameEngine.Editor.Views;

public sealed class EngineViewportControl : Image, IDisposable
{
    private EngineHost? _host;
    private IntPtr _viewportHandle = IntPtr.Zero;
    private WriteableBitmap? _bitmap;
    private HostViewKind _kind = HostViewKind.Scene;
    private Point _lastMousePos;
    private bool _isPanning;
    private bool _isDisposed;
    private readonly System.Diagnostics.Stopwatch _frameTimer = System.Diagnostics.Stopwatch.StartNew();
    private double _lastTimeSec;
    private double _accumSec;
    private const double FixedStepSec = 1.0 / 60.0;

    public event Action<float>? FrameTicked;

    public EngineViewportControl()
    {
        Stretch = Stretch.Fill;
        Loaded += OnLoaded;
        Unloaded += OnUnloaded;
        SizeChanged += OnSizeChanged;
        MouseWheel += OnMouseWheel;
        MouseDown += OnMouseDown;
        MouseMove += OnMouseMove;
        MouseUp += OnMouseUp;
    }

    public void AttachHost(EngineHost host, HostViewKind kind = HostViewKind.Scene)
    {
        if (_host == host && _kind == kind && _viewportHandle != IntPtr.Zero) return;
        DetachHost();
        _host = host;
        _kind = kind;
        CreateNativeViewport();
    }

    public void SetCamera(float camX, float camY, float zoom)
    {
        if (_viewportHandle == IntPtr.Zero) return;
        NativeMethods.host_viewport_set_camera(_viewportHandle, camX, camY, zoom);
        RenderFrame();
    }

    public void DetachHost()
    {
        if (_viewportHandle != IntPtr.Zero)
        {
            NativeMethods.host_viewport_destroy(_viewportHandle);
            _viewportHandle = IntPtr.Zero;
        }
        _bitmap = null;
        Source = null;
    }

    private void CreateNativeViewport()
    {
        if (_host == null || _host.NativeHandle == IntPtr.Zero) return;
        int aw = (int)ActualWidth, ah = (int)ActualHeight;
        uint w = (uint)(aw >= 64 ? Math.Min(aw, 3840) : 640);
        uint h = (uint)(ah >= 64 ? Math.Min(ah, 3840) : 360);

        HostResult res = NativeMethods.host_viewport_create(_host.NativeHandle, _kind, w, h, out _viewportHandle);
        if (res == HostResult.Ok && _viewportHandle != IntPtr.Zero)
        {
            _bitmap = new WriteableBitmap((int)w, (int)h, 96, 96, PixelFormats.Bgr32, null);
            Source = _bitmap;
            RenderFrame();
        }
    }

    public void RenderFrame()
    {
        if (_viewportHandle == IntPtr.Zero) return;

        HostResult res = NativeMethods.host_viewport_render(_viewportHandle, out HostFrame frame);
        if (res == HostResult.Ok && frame.Pixels != IntPtr.Zero && frame.Width > 0 && frame.Height > 0 && frame.StrideBytes > 0)
        {
            int fw = (int)frame.Width, fh = (int)frame.Height;
            if (_bitmap == null || _bitmap.PixelWidth != fw || _bitmap.PixelHeight != fh)
            {
                _bitmap = new WriteableBitmap(fw, fh, 96, 96, PixelFormats.Bgr32, null);
                Source = _bitmap;
            }
            _bitmap.Lock();
            try
            {
                unsafe
                {
                    long totalBytes = (long)frame.StrideBytes * (long)fh;
                    long backBytes = (long)_bitmap.BackBufferStride * (long)fh;
                    long copyBytes = Math.Min(totalBytes, backBytes);
                    if (copyBytes > 0)
                    {
                        Buffer.MemoryCopy((void*)frame.Pixels, (void*)_bitmap.BackBuffer, backBytes, copyBytes);
                    }
                }
                _bitmap.AddDirtyRect(new Int32Rect(0, 0, fw, fh));
            }
            finally
            {
                _bitmap.Unlock();
            }
        }
    }

    private void OnSizeChanged(object sender, SizeChangedEventArgs e)
    {
        if (_viewportHandle == IntPtr.Zero)
        {
            CreateNativeViewport();
            return;
        }

        int ew = (int)e.NewSize.Width, eh = (int)e.NewSize.Height;
        if (ew < 64 || eh < 64) return;
        uint nw = (uint)Math.Min(ew, 3840);
        uint nh = (uint)Math.Min(eh, 3840);

        HostResult res = NativeMethods.host_viewport_resize(_viewportHandle, nw, nh);
        if (res == HostResult.Ok)
        {
            _bitmap = new WriteableBitmap((int)nw, (int)nh, 96, 96, PixelFormats.Bgr32, null);
            Source = _bitmap;
            RenderFrame();
        }
    }

    private void OnLoaded(object sender, RoutedEventArgs e)
    {
        CompositionTarget.Rendering -= OnRendering;
        CompositionTarget.Rendering += OnRendering;
        _lastTimeSec = _frameTimer.Elapsed.TotalSeconds;
        _accumSec = 0.0;
    }

    private void OnUnloaded(object sender, RoutedEventArgs e)
    {
        CompositionTarget.Rendering -= OnRendering;
    }

    private void OnRendering(object? sender, EventArgs e)
    {
        if (!IsVisible || Visibility != Visibility.Visible || _viewportHandle == IntPtr.Zero || (_kind == HostViewKind.Scene && (_host == null || !_host.IsPlaying)))
        {
            _lastTimeSec = _frameTimer.Elapsed.TotalSeconds;
            return;
        }
        double nowSec = _frameTimer.Elapsed.TotalSeconds;
        double elapsed = nowSec - _lastTimeSec;
        _lastTimeSec = nowSec;
        if (elapsed <= 0.0) return;
        if (elapsed > 0.05) elapsed = 0.05;

        _accumSec += elapsed;
        int steps = 0;
        while (_accumSec >= FixedStepSec && steps < 2)
        {
            _accumSec -= FixedStepSec;
            steps++;
            if (_host != null && !_isDisposed && _host.IsPlaying)
            {
                try
                {
                    _host.Tick((float)FixedStepSec);
                    NativeMethods.host_viewport_update_camera_follow(_viewportHandle, (float)FixedStepSec);
                    FrameTicked?.Invoke((float)FixedStepSec);
                }
                catch { }
            }
        }
        if (_accumSec >= FixedStepSec) _accumSec = 0.0;

        RenderFrame();
    }

    private void OnMouseWheel(object sender, MouseWheelEventArgs e)
    {
        if (_viewportHandle == IntPtr.Zero) return;
        float factor = e.Delta > 0 ? 1.15f : 0.85f;
        NativeMethods.host_viewport_zoom(_viewportHandle, factor);
        RenderFrame();
    }

    private void OnMouseDown(object sender, MouseButtonEventArgs e)
    {
        if (e.MiddleButton == MouseButtonState.Pressed || (e.LeftButton == MouseButtonState.Pressed && Keyboard.IsKeyDown(Key.LeftAlt)))
        {
            _isPanning = true;
            _lastMousePos = e.GetPosition(this);
            CaptureMouse();
        }
    }

    private void OnMouseMove(object sender, MouseEventArgs e)
    {
        if (_isPanning && _viewportHandle != IntPtr.Zero)
        {
            Point current = e.GetPosition(this);
            float dx = (float)(current.X - _lastMousePos.X);
            float dy = (float)(current.Y - _lastMousePos.Y);
            _lastMousePos = current;

            NativeMethods.host_viewport_pan(_viewportHandle, dx, -dy);
            RenderFrame();
        }
    }

    private void OnMouseUp(object sender, MouseButtonEventArgs e)
    {
        if (_isPanning)
        {
            _isPanning = false;
            ReleaseMouseCapture();
        }
    }

    public void Dispose()
    {
        if (_isDisposed) return;
        _isDisposed = true;
        DetachHost();
    }
}
