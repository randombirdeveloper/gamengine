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
    private bool _isPlaying;

    private MainViewModel? ViewModel => DataContext as MainViewModel;
    private float ActiveDuration => ViewModel?.SelectedEntity?.GetComponent<AnimationComponent>() is { Duration: > 0.01f } anim ? anim.Duration : 2.0f;

    public AnimationTimelineView()
    {
        InitializeComponent();
        _timer.Interval = TimeSpan.FromMilliseconds(16);
        _timer.Tick += OnTick;
        Loaded += (_, _) => RedrawTimeline();
    }

    private void OnTick(object? sender, EventArgs e)
    {
        float dur = ActiveDuration;
        float speed = ViewModel?.SelectedEntity?.GetComponent<AnimationComponent>()?.PlaybackSpeed ?? 1.0f;
        _time += 0.016f * Math.Max(0.1f, speed);
        if (_time > dur)
        {
            if (CbLoop.IsChecked == true) _time = 0.0f;
            else { _time = dur; Stop(); }
        }
        UpdatePlayhead();
        EvaluateTargetEntity();
    }

    private void EvaluateTargetEntity()
    {
        if (ViewModel?.SelectedEntity == null) return;
        var anim = ViewModel.SelectedEntity.GetComponent<AnimationComponent>();
        if (anim == null) return;

        anim.CurrentTime = _time;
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
        float dur = ActiveDuration;
        TxtTime.Text = $"{_time:F2}s / {dur:F2}s";
        double x = (_time / dur) * TimelineCanvas.ActualWidth;
        PlayheadLine.X1 = x;
        PlayheadLine.X2 = x;
        PlayheadLine.Y2 = TimelineCanvas.ActualHeight;
    }

    public void RedrawTimeline()
    {
        TimelineCanvas.Children.Clear();
        TimelineCanvas.Children.Add(PlayheadLine);
        TrackListPanel.Children.Clear();

        double w = TimelineCanvas.ActualWidth;
        double h = TimelineCanvas.ActualHeight;
        if (w <= 0 || h <= 0) return;

        float clipDur = ActiveDuration;
        for (int i = 0; i <= 20; i++)
        {
            double gx = (i / 20.0) * w;
            TimelineCanvas.Children.Add(new Line
            {
                X1 = gx, Y1 = 0, X2 = gx, Y2 = h,
                Stroke = new SolidColorBrush(Color.FromArgb((byte)(i % 5 == 0 ? 45 : 20), 255, 255, 255)),
                StrokeThickness = 1
            });
            if (i % 5 == 0)
            {
                var tickLbl = new TextBlock
                {
                    Text = $"{(clipDur * (i / 20.0f)):F2}s",
                    FontSize = 8,
                    Foreground = new SolidColorBrush(Color.FromRgb(140, 140, 148))
                };
                Canvas.SetLeft(tickLbl, Math.Max(2.0, gx - (i == 20 ? 28.0 : 2.0)));
                Canvas.SetTop(tickLbl, 1.0);
                TimelineCanvas.Children.Add(tickLbl);
            }
        }

        var animComp = ViewModel?.SelectedEntity?.GetComponent<AnimationComponent>();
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

            var matchingTrack = animComp?.Tracks.FirstOrDefault(t => t.PropertyName == tracks[i]);
            if (matchingTrack != null && matchingTrack.Keyframes.Count > 0)
            {
                foreach (var kf in matchingTrack.Keyframes)
                {
                    AddKeyMarker(Math.Clamp(kf.Time / clipDur, 0.0f, 1.0f) * w, rowY);
                }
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
        float dur = ActiveDuration;
        double clickX = e.GetPosition(TimelineCanvas).X;
        _time = (float)Math.Clamp((clickX / Math.Max(1.0, TimelineCanvas.ActualWidth)) * dur, 0.0, dur);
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
        if (_time > anim.Duration) anim.Duration = _time;
        anim.AddKeyframe("PositionX", _time, ViewModel.SelectedEntity.Transform.PositionX);
        anim.AddKeyframe("PositionY", _time, ViewModel.SelectedEntity.Transform.PositionY);
        anim.AddKeyframe("RotationZ", _time, ViewModel.SelectedEntity.Transform.RotationZ);
        ViewModel.ActiveScene.IsDirty = true;
        Services.HostSyncService.SyncTransform(ViewModel.Host, ViewModel.SelectedEntity);
        RedrawTimeline();
    }
}
