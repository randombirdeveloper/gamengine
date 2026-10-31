using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Threading;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Views;

public partial class ProfilerGraphView : UserControl
{
    private readonly DispatcherTimer _timer = new();
    private readonly System.Diagnostics.Stopwatch _stopwatch = System.Diagnostics.Stopwatch.StartNew();
    private readonly List<double> _fpsHistory = [];
    private readonly List<double> _msHistory = [];
    private const int MaxSamples = 80;
    private long _lastElapsedTicks;
    private int _renderedFramesSinceLastTick;

    private MainViewModel? ViewModel => DataContext as MainViewModel;

    public ProfilerGraphView()
    {
        InitializeComponent();
        _timer.Interval = TimeSpan.FromMilliseconds(200);
        _timer.Tick += OnTick;
        Loaded += (_, _) =>
        {
            _lastElapsedTicks = _stopwatch.ElapsedTicks;
            _renderedFramesSinceLastTick = 0;
            CompositionTarget.Rendering += OnCompositionRendering;
            _timer.Start();
        };
        Unloaded += (_, _) =>
        {
            CompositionTarget.Rendering -= OnCompositionRendering;
            _timer.Stop();
        };
    }

    private void OnCompositionRendering(object? sender, EventArgs e) => _renderedFramesSinceLastTick++;

    private void OnTick(object? sender, EventArgs e)
    {
        long nowTicks = _stopwatch.ElapsedTicks;
        double elapsedSec = Math.Max(0.001, (double)(nowTicks - _lastElapsedTicks) / System.Diagnostics.Stopwatch.Frequency);
        _lastElapsedTicks = nowTicks;
        int frames = Math.Max(1, _renderedFramesSinceLastTick);
        _renderedFramesSinceLastTick = 0;
        double fps = Math.Clamp(frames / elapsedSec, 15.0, 120.0);
        double ms = 1000.0 / fps;

        _fpsHistory.Add(fps);
        _msHistory.Add(ms);

        if (_fpsHistory.Count > MaxSamples) _fpsHistory.RemoveAt(0);
        if (_msHistory.Count > MaxSamples) _msHistory.RemoveAt(0);

        TxtFps.Text = $"{fps:F1} FPS";
        TxtFrameTime.Text = $"{ms:F1} ms";
        if (ViewModel != null) { ViewModel.MeasuredFps = (float)fps; ViewModel.MeasuredFrameTimeMs = (float)ms; }
        if (!IsVisible) return;

        var host = ViewModel?.Host;
        uint ecsEntCount = host != null ? host.EntityCount : (uint)(ViewModel?.ActiveScene.RootEntities.Count ?? 0);
        int drawCalls = ViewModel?.ActiveScene.RootEntities.Count(ent => ent.IsActive && (ent.HasComponent<Models.SpriteRendererComponent>() || ent.HasComponent<Models.Mesh3DComponent>() || ent.HasComponent<Models.TilemapComponent>())) ?? 0;
        TxtEntities.Text = $"ECS Entities: {ecsEntCount}";
        TxtDrawCalls.Text = $"Draw Calls: {Math.Max(1, drawCalls)}";

        if (host != null)
        {
            double usedKb = host.FrameArenaUsed / 1024.0;
            double capKb = Math.Max(1.0, host.FrameArenaCapacity / 1024.0);
            TxtFrameArena.Text = $"Frame Arena: {usedKb:F1} KB / {capKb:F0} KB";
            BarFrameArena.Value = Math.Clamp((usedKb / capKb) * 100.0, 2.0, 100.0);

            uint bodies = host.PhysicsBodyCount;
            TxtPhysicsBodies.Text = $"World2D Bodies: {bodies} / 256";
            BarPhysicsBodies.Value = bodies;

            ulong ticks = host.TickCount;
            TxtHostTicks.Text = $"C17 Host Ticks: {ticks}";
            BarHostTicks.Value = (ticks % 100);
        }

        RedrawLines();
    }

    private void RedrawLines()
    {
        double w = ChartCanvas.ActualWidth;
        double h = ChartCanvas.ActualHeight;
        if (w <= 0 || h <= 0 || _fpsHistory.Count < 2) return;

        var fpsPoints = new PointCollection();
        var msPoints = new PointCollection();

        double dx = w / (MaxSamples - 1);
        for (int i = 0; i < _fpsHistory.Count; i++)
        {
            double x = i * dx;
            double normFps = Math.Clamp(_fpsHistory[i] / 120.0, 0.0, 1.0);
            double yFps = h - (normFps * h);
            fpsPoints.Add(new Point(x, yFps));

            double normMs = Math.Clamp(_msHistory[i] / 33.3, 0.0, 1.0);
            double yMs = h - (normMs * h);
            msPoints.Add(new Point(x, yMs));
        }

        FpsLine.Points = fpsPoints;
        MsLine.Points = msPoints;
    }
}
