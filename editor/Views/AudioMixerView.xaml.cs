using System.Globalization;
using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Controls.Primitives;
using System.Windows.Media;
using System.Windows.Shapes;
using System.Windows.Threading;
using GameEngine.Editor.Models;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Views;

public sealed class MixerChannelState
{
    public string Name { get; set; } = "Master";
    public double VolumeDb { get; set; } = 0.0;
    public bool IsMuted { get; set; }
    public bool IsSolo { get; set; }
}

public partial class AudioMixerView : UserControl
{
    private readonly List<MixerChannelState> _channels = new()
    {
        new() { Name = "Master", VolumeDb = 0.0 },
        new() { Name = "BGM", VolumeDb = -3.0 },
        new() { Name = "SFX", VolumeDb = 0.0 },
        new() { Name = "Ambient", VolumeDb = -6.0 },
        new() { Name = "UI", VolumeDb = -2.0 }
    };

    private readonly List<ProgressBar> _vuBars = new();
    private readonly DispatcherTimer _timer = new();
    private double _minAttenuationDist = 1.5;
    private double _maxAttenuationDist = 45.0;
    private double _rolloffFactor = 1.0;

    private MainViewModel? ViewModel => DataContext as MainViewModel;

    public AudioMixerView()
    {
        InitializeComponent();
        Loaded += (_, _) =>
        {
            LoadMixerFromAudioConfig();
            BuildChannelStrips();
            DrawRolloffCurve();
            _timer.Interval = TimeSpan.FromMilliseconds(50);
            _timer.Tick += OnVuTick;
            _timer.Start();
        };
        Unloaded += (_, _) => _timer.Stop();
    }

    private void LoadMixerFromAudioConfig()
    {
        if (ViewModel == null || string.IsNullOrEmpty(ViewModel.WorkspaceRoot)) return;
        try
        {
            string cfgPath = System.IO.Path.Combine(ViewModel.WorkspaceRoot, "data", "configs", "audio.cfg");
            if (!File.Exists(cfgPath)) return;
            foreach (string raw in File.ReadAllLines(cfgPath))
            {
                string line = raw.Trim();
                int eq = line.IndexOf('=');
                if (eq <= 0) continue;
                string key = line[..eq].Trim();
                if (!double.TryParse(line[(eq + 1)..].Trim(), NumberStyles.Float, CultureInfo.InvariantCulture, out double val)) continue;
                int idx = key switch { "master_gain" => 0, "music_gain" => 1, "sfx_gain" => 2, "voice_gain" => 3, "ui_gain" => 4, _ => -1 };
                if (idx >= 0 && idx < _channels.Count)
                {
                    _channels[idx].IsMuted = val <= 0.0005;
                    _channels[idx].VolumeDb = val <= 0.0005 ? -60.0 : Math.Clamp(20.0 * Math.Log10(val), -60.0, 6.0);
                }
                else if (key == "min_attenuation_distance") _minAttenuationDist = Math.Max(0.1, val);
                else if (key == "max_attenuation_distance") _maxAttenuationDist = Math.Max(1.0, val);
                else if (key == "rolloff_factor") _rolloffFactor = Math.Max(0.01, val);
            }
        }
        catch { }
    }

    private void BuildChannelStrips()
    {
        ChannelsPanel.Children.Clear();
        _vuBars.Clear();

        foreach (var ch in _channels)
        {
            var strip = new Border
            {
                Width = 90,
                Background = new SolidColorBrush(Color.FromRgb(30, 30, 32)),
                BorderBrush = new SolidColorBrush(Color.FromRgb(50, 50, 54)),
                BorderThickness = new Thickness(1),
                CornerRadius = new CornerRadius(3),
                Margin = new Thickness(0, 0, 8, 0),
                Padding = new Thickness(6)
            };

            var sp = new StackPanel();
            sp.Children.Add(new TextBlock { Text = ch.Name, FontWeight = FontWeights.Bold, Foreground = Brushes.White, HorizontalAlignment = HorizontalAlignment.Center, Margin = new Thickness(0, 0, 0, 8) });

            var meterRow = new Grid { Height = 140, Margin = new Thickness(0, 0, 0, 8) };
            meterRow.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });
            meterRow.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(14) });

            var slider = new Slider
            {
                Orientation = Orientation.Vertical,
                Minimum = -60.0,
                Maximum = 6.0,
                Value = ch.VolumeDb,
                HorizontalAlignment = HorizontalAlignment.Center
            };
            var txtDb = new TextBlock { Text = $"{ch.VolumeDb:F1} dB", Foreground = new SolidColorBrush(Color.FromRgb(56, 189, 248)), FontSize = 9, HorizontalAlignment = HorizontalAlignment.Center, Margin = new Thickness(0, 4, 0, 4) };
            slider.ValueChanged += (_, e) =>
            {
                ch.VolumeDb = e.NewValue;
                txtDb.Text = $"{e.NewValue:F1} dB";
                SaveMixerToAudioConfig();
            };
            Grid.SetColumn(slider, 0);
            meterRow.Children.Add(slider);

            var vuBar = new ProgressBar
            {
                Orientation = Orientation.Vertical,
                Minimum = 0,
                Maximum = 100,
                Value = 0,
                Foreground = new SolidColorBrush(Color.FromRgb(52, 211, 153)),
                Background = new SolidColorBrush(Color.FromRgb(20, 20, 20)),
                Width = 10
            };
            Grid.SetColumn(vuBar, 1);
            meterRow.Children.Add(vuBar);
            _vuBars.Add(vuBar);

            sp.Children.Add(meterRow);
            sp.Children.Add(txtDb);

            var btnRow = new UniformGrid { Columns = 2, Margin = new Thickness(0, 4, 0, 0) };
            var btnMute = new Button { Content = "M", Background = ch.IsMuted ? new SolidColorBrush(Color.FromRgb(239, 68, 68)) : new SolidColorBrush(Color.FromRgb(50, 50, 50)), Foreground = Brushes.White, Margin = new Thickness(1) };
            btnMute.Click += (_, _) =>
            {
                ch.IsMuted = !ch.IsMuted;
                btnMute.Background = ch.IsMuted ? new SolidColorBrush(Color.FromRgb(239, 68, 68)) : new SolidColorBrush(Color.FromRgb(50, 50, 50));
                SaveMixerToAudioConfig();
            };
            var btnSolo = new Button { Content = "S", Background = new SolidColorBrush(Color.FromRgb(50, 50, 50)), Foreground = Brushes.White, Margin = new Thickness(1) };
            btnSolo.Click += (_, _) =>
            {
                ch.IsSolo = !ch.IsSolo;
                btnSolo.Background = ch.IsSolo ? new SolidColorBrush(Color.FromRgb(245, 158, 11)) : new SolidColorBrush(Color.FromRgb(50, 50, 50));
            };
            btnRow.Children.Add(btnMute);
            btnRow.Children.Add(btnSolo);
            sp.Children.Add(btnRow);

            strip.Child = sp;
            ChannelsPanel.Children.Add(strip);
        }
    }

    private void SaveMixerToAudioConfig()
    {
        if (ViewModel == null || string.IsNullOrEmpty(ViewModel.WorkspaceRoot)) return;
        try
        {
            string cfgPath = System.IO.Path.Combine(ViewModel.WorkspaceRoot, "data", "configs", "audio.cfg");
            if (!File.Exists(cfgPath)) return;
            static string GainStr(MixerChannelState c) => (c.IsMuted ? 0.0 : Math.Clamp(Math.Pow(10.0, c.VolumeDb / 20.0), 0.0, 2.0)).ToString("F2", CultureInfo.InvariantCulture);
            var existingLines = File.ReadAllLines(cfgPath);
            var updatedLines = new List<string>(existingLines.Length);
            foreach (string line in existingLines)
            {
                string trimmed = line.Trim();
                int eq = trimmed.IndexOf('=');
                string key = eq > 0 ? trimmed[..eq].Trim() : "";
                string replacement = key switch
                {
                    "master_gain" => $"master_gain = {GainStr(_channels[0])}",
                    "music_gain" => $"music_gain = {GainStr(_channels[1])}",
                    "sfx_gain" => $"sfx_gain = {GainStr(_channels[2])}",
                    "voice_gain" => $"voice_gain = {GainStr(_channels[3])}",
                    "ui_gain" => $"ui_gain = {GainStr(_channels[4])}",
                    _ => line
                };
                updatedLines.Add(replacement);
            }
            File.WriteAllLines(cfgPath, updatedLines);
        }
        catch { }
    }

    private void OnVuTick(object? sender, EventArgs e)
    {
        if (!IsVisible) return;
        bool anySolo = _channels.Any(c => c.IsSolo);
        bool masterMuted = _channels.Count > 0 && (_channels[0].IsMuted || _channels[0].VolumeDb <= -59.5);
        var vm = ViewModel;
        bool isPlayingAudio = Services.AudioPlayerService.Instance.IsPlaying || (vm != null && vm.IsPlayingInEditor);
        int activeAudioEntities = vm?.ActiveScene.RootEntities.Count(ent => ent.IsActive && ent.HasComponent<AudioSourceComponent>()) ?? 0;
        double avgSourceGain = 0.0;
        if (vm != null && activeAudioEntities > 0)
        {
            avgSourceGain = vm.ActiveScene.RootEntities
                .Where(ent => ent.IsActive && ent.HasComponent<AudioSourceComponent>())
                .Select(ent => ent.GetComponent<AudioSourceComponent>()!.Volume)
                .DefaultIfEmpty(0.0f)
                .Average();
        }

        ulong tick = vm?.Host?.TickCount ?? 0;
        double phase = Math.Sin(tick * 0.15) * 4.0;

        for (int i = 0; i < _vuBars.Count && i < _channels.Count; i++)
        {
            var ch = _channels[i];
            if (!isPlayingAudio || masterMuted || ch.IsMuted || ch.VolumeDb <= -59.5 || (anySolo && !ch.IsSolo && i > 0))
            {
                _vuBars[i].Value = 0;
            }
            else
            {
                double baseLevel = (activeAudioEntities > 0 ? (avgSourceGain * 70.0) : 50.0) + (ch.VolumeDb * 1.4) + phase;
                _vuBars[i].Value = Math.Clamp(baseLevel, 0, 100);
            }
        }
    }

    private void DrawRolloffCurve()
    {
        if (RolloffCanvas == null) return;
        RolloffCanvas.Children.Clear();
        double w = RolloffCanvas.ActualWidth > 0 ? RolloffCanvas.ActualWidth : 250;
        double h = RolloffCanvas.ActualHeight > 0 ? RolloffCanvas.ActualHeight : 140;

        var polyline = new Polyline
        {
            Stroke = new SolidColorBrush(Color.FromRgb(56, 189, 248)),
            StrokeThickness = 2.0
        };

        for (int x = 10; x < w - 10; x += 4)
        {
            double distNorm = (x - 10.0) / Math.Max(1.0, w - 20.0);
            double dist = distNorm * _maxAttenuationDist;
            double gain = dist <= _minAttenuationDist
                ? 1.0
                : _minAttenuationDist / (_minAttenuationDist + _rolloffFactor * (dist - _minAttenuationDist));
            double y = (h - 20.0) - (Math.Clamp(gain, 0.0, 1.0) * (h - 30.0));
            polyline.Points.Add(new Point(x, y));
        }

        RolloffCanvas.Children.Add(polyline);
    }
}
