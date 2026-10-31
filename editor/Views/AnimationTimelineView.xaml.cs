using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Shapes;
using System.Windows.Threading;
using GameEngine.Editor.Models;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Views;

public partial class AnimationTimelineView : UserControl
{
    private readonly DispatcherTimer _timer = new();
    private float _time;
    private const float Duration = 2.0f;
    private bool _isPlaying;

    private MainViewModel? ViewModel => DataContext as MainViewModel;

    public AnimationTimelineView()
    {
        InitializeComponent();
        _timer.Interval = TimeSpan.FromMilliseconds(16);
        _timer.Tick += OnTick;
        Loaded += (_, _) => RedrawTimeline();
    }

    private void OnTick(object? sender, EventArgs e)
    {
        _time += 0.016f;
        if (_time > Duration)
        {
            if (CbLoop.IsChecked == true) _time = 0.0f;
            else { _time = Duration; Stop(); }
        }
        UpdatePlayhead();
        EvaluateTargetEntity();
    }

    private void EvaluateTargetEntity()
    {
        if (ViewModel?.SelectedEntity == null) return;
        var anim = ViewModel.SelectedEntity.GetComponent<AnimationComponent>();
        if (anim == null) return;

        foreach (var track in anim.Tracks)
        {
            float val = track.Evaluate(_time);
            if (track.PropertyName == "PositionX") ViewModel.SelectedEntity.Transform.PositionX = val;
            else if (track.PropertyName == "PositionY") ViewModel.SelectedEntity.Transform.PositionY = val;
            else if (track.PropertyName == "RotationZ") ViewModel.SelectedEntity.Transform.RotationZ = val;
        }
        Services.HostSyncService.SyncTransform(ViewModel.Host, ViewModel.SelectedEntity);
        if (Application.Current?.MainWindow is MainWindow mw) mw.ViewportPanel.Redraw();
    }

    private void UpdatePlayhead()
    {
        TxtTime.Text = $"{_time:F2}s / {Duration:F2}s";
        double x = (_time / Duration) * TimelineCanvas.ActualWidth;
        PlayheadLine.X1 = x;
        PlayheadLine.X2 = x;
        PlayheadLine.Y2 = TimelineCanvas.ActualHeight;
    }

    private void RedrawTimeline()
    {
        TimelineCanvas.Children.Clear();
        TimelineCanvas.Children.Add(PlayheadLine);
        TrackListPanel.Children.Clear();

        double w = TimelineCanvas.ActualWidth;
        double h = TimelineCanvas.ActualHeight;
        if (w <= 0 || h <= 0) return;

        for (int i = 0; i <= 20; i++)
        {
            double gx = (i / 20.0) * w;
            TimelineCanvas.Children.Add(new Line
            {
                X1 = gx, Y1 = 0, X2 = gx, Y2 = h,
                Stroke = new SolidColorBrush(Color.FromArgb(20, 255, 255, 255)),
                StrokeThickness = 1
            });
        }

        string[] tracks = ["PositionX", "PositionY", "RotationZ"];
        for (int i = 0; i < tracks.Length; i++)
        {
            var tb = new TextBlock
            {
                Text = tracks[i],
                FontSize = 10,
                Foreground = new SolidColorBrush(Color.FromRgb(200, 200, 200)),
                Margin = new Thickness(4, 8, 4, 8)
            };
            TrackListPanel.Children.Add(tb);

            double rowY = 16 + i * 32;
            TimelineCanvas.Children.Add(new Line
            {
                X1 = 0, Y1 = rowY, X2 = w, Y2 = rowY,
                Stroke = new SolidColorBrush(Color.FromArgb(40, 255, 255, 255)),
                StrokeThickness = 1
            });

            var animComp = ViewModel?.SelectedEntity?.GetComponent<AnimationComponent>();
            var matchingTrack = animComp?.Tracks.FirstOrDefault(t => t.PropertyName == tracks[i]);
            if (matchingTrack != null && matchingTrack.Keyframes.Count > 0)
            {
                foreach (var kf in matchingTrack.Keyframes)
                {
                    AddKeyMarker(Math.Clamp(kf.Time / Duration, 0.0f, 1.0f) * w, rowY);
                }
            }
            else
            {
                AddKeyMarker(0.0, rowY);
                AddKeyMarker(w, rowY);
            }
        }

        UpdatePlayhead();
    }

    private void AddKeyMarker(double x, double y)
    {
        var poly = new Polygon
        {
            Points = [new Point(x, y - 5), new Point(x + 5, y), new Point(x, y + 5), new Point(x - 5, y)],
            Fill = new SolidColorBrush(Color.FromRgb(250, 204, 21)),
            Stroke = new SolidColorBrush(Color.FromRgb(202, 138, 4)),
            StrokeThickness = 1
        };
        TimelineCanvas.Children.Add(poly);
    }

    private void OnTimelineMouseDown(object sender, MouseButtonEventArgs e)
    {
        double clickX = e.GetPosition(TimelineCanvas).X;
        _time = (float)Math.Clamp((clickX / TimelineCanvas.ActualWidth) * Duration, 0.0, Duration);
        UpdatePlayhead();
        EvaluateTargetEntity();
    }

    private void OnTimelineSizeChanged(object sender, SizeChangedEventArgs e) => RedrawTimeline();

    private void OnPlayPauseClick(object sender, RoutedEventArgs e)
    {
        if (_isPlaying) Stop();
        else
        {
            _isPlaying = true;
            BtnPlayPause.Content = "⏸ Pause";
            _timer.Start();
        }
    }

    private void Stop()
    {
        _isPlaying = false;
        BtnPlayPause.Content = "▶ Play";
        _timer.Stop();
    }

    private void OnStopClick(object sender, RoutedEventArgs e)
    {
        Stop();
        _time = 0.0f;
        UpdatePlayhead();
        EvaluateTargetEntity();
    }

    private void OnAddKeyframeClick(object sender, RoutedEventArgs e)
    {
        if (ViewModel?.SelectedEntity == null) return;
        var anim = ViewModel.SelectedEntity.GetComponent<AnimationComponent>();
        if (anim == null)
        {
            anim = new AnimationComponent();
            ViewModel.SelectedEntity.Components.Add(anim);
        }
        anim.AddKeyframe("PositionX", _time, ViewModel.SelectedEntity.Transform.PositionX);
        anim.AddKeyframe("PositionY", _time, ViewModel.SelectedEntity.Transform.PositionY);
        anim.AddKeyframe("RotationZ", _time, ViewModel.SelectedEntity.Transform.RotationZ);
        RedrawTimeline();
    }
}
