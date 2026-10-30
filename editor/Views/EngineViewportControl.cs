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
        if (_host == host && _kind == kind) return;
        DetachHost();
        _host = host;
        _kind = kind;
        CreateNativeViewport();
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
        uint w = Math.Clamp((uint)ActualWidth, 64, 3840);
        uint h = Math.Clamp((uint)ActualHeight, 64, 3840);
        if (w < 64) w = 640;
        if (h < 64) h = 360;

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
        if (_viewportHandle == IntPtr.Zero || _bitmap == null) return;

        HostResult res = NativeMethods.host_viewport_render(_viewportHandle, out HostFrame frame);
        if (res == HostResult.Ok && frame.Pixels != IntPtr.Zero)
        {
            _bitmap.Lock();
            try
            {
                unsafe
                {
                    Buffer.MemoryCopy(
                        (void*)frame.Pixels,
                        (void*)_bitmap.BackBuffer,
                        (long)frame.StrideBytes * (long)frame.Height,
                        (long)frame.StrideBytes * (long)frame.Height);
                }
                _bitmap.AddDirtyRect(new Int32Rect(0, 0, (int)frame.Width, (int)frame.Height));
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

        uint nw = Math.Clamp((uint)e.NewSize.Width, 64, 3840);
        uint nh = Math.Clamp((uint)e.NewSize.Height, 64, 3840);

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
        CompositionTarget.Rendering += OnRendering;
    }

    private void OnUnloaded(object sender, RoutedEventArgs e)
    {
        CompositionTarget.Rendering -= OnRendering;
    }

    private void OnRendering(object? sender, EventArgs e)
    {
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
