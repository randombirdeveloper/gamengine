using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Threading;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Views;

public partial class ProfilerGraphView : UserControl
{
    private readonly DispatcherTimer _timer = new();
    private readonly List<double> _fpsHistory = [];
    private readonly List<double> _msHistory = [];
    private const int MaxSamples = 80;

    private MainViewModel? ViewModel => DataContext as MainViewModel;

    public ProfilerGraphView()
    {
        InitializeComponent();
        _timer.Interval = TimeSpan.FromMilliseconds(100);
        _timer.Tick += OnTick;
        Loaded += (_, _) => _timer.Start();
        Unloaded += (_, _) => _timer.Stop();
    }

    private void OnTick(object? sender, EventArgs e)
    {
        double fps = 58.0 + Random.Shared.NextDouble() * 4.0;
        double ms = 1000.0 / fps;

        _fpsHistory.Add(fps);
        _msHistory.Add(ms);

        if (_fpsHistory.Count > MaxSamples) _fpsHistory.RemoveAt(0);
        if (_msHistory.Count > MaxSamples) _msHistory.RemoveAt(0);

        TxtFps.Text = $"{fps:F1} FPS";
        TxtFrameTime.Text = $"{ms:F1} ms";

        int entCount = ViewModel?.ActiveScene.RootEntities.Count ?? 0;
        TxtEntities.Text = $"Entities: {entCount}";
        TxtDrawCalls.Text = $"Draw Calls: {Math.Max(12, entCount * 2)}";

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
