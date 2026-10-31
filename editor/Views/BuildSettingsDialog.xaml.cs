using System.Diagnostics;
using System.IO;
using System.Windows;
using GameEngine.Editor.Models;
using GameEngine.Editor.Services;

namespace GameEngine.Editor.Views;

public partial class BuildSettingsDialog : Window
{
    private readonly BuildService _builder = new();
    private string _builtExePath = "";
    private readonly string _workspaceRoot;

    public BuildSettingsDialog(string workspaceRoot)
    {
        InitializeComponent();
        _workspaceRoot = workspaceRoot;
        _builder.LogReceived += OnLogReceived;
    }

    private void OnLogReceived(string log)
    {
        Dispatcher.Invoke(() =>
        {
            BuildLogList.Items.Add(log);
            BuildLogList.ScrollIntoView(log);
        });
    }

    private async void OnBuildClick(object sender, RoutedEventArgs e)
    {
        BtnBuild.IsEnabled = false;
        BuildProgress.Visibility = Visibility.Visible;
        BuildProgress.IsIndeterminate = true;
        StatusLabel.Text = "Status: Compiling C17 engine with Ninja...";
        BuildLogList.Items.Clear();

        string title = TxtGameTitle.Text.Trim();
        if (string.IsNullOrEmpty(title)) title = "AetherGame";
        int fps = (ComboFps?.SelectedIndex) switch { 0 => 30, 1 => 60, 2 => 120, 3 => 240, _ => 60 };
        var (resW, resH) = (ComboRes?.SelectedIndex) switch { 1 => (1920, 1080), 2 => (800, 600), _ => (1280, 720) };
        OnLogReceived($"[CONFIG] Target: {title} | {resW}x{resH} @ {fps} FPS");

        ApplyBuildConfigsToWorkspace(title, fps, resW, resH);

        string outDir = Path.Combine(_workspaceRoot, TxtOutputPath.Text.Trim());
        bool success = await _builder.BuildGameExecutableAsync(_workspaceRoot, outDir, title);

        BuildProgress.IsIndeterminate = false;
        BuildProgress.Visibility = Visibility.Collapsed;
        BtnBuild.IsEnabled = true;

        if (success)
        {
            var manifest = ProjectService.LoadProject(Path.Combine(_workspaceRoot, "project.manifest")) ?? new ProjectManifest();
            manifest.ProjectName = title;
            manifest.TargetFps = (uint)fps;
            manifest.WindowWidth = (uint)resW;
            manifest.WindowHeight = (uint)resH;
            manifest.StartScene = "@scenes://main.scene";
            ProjectService.SaveProject(_workspaceRoot, manifest);
            ProjectService.SaveProject(outDir, manifest);
            if (ChkBundlePkg.IsChecked == true)
            {
                string pkgPath = Path.Combine(outDir, "game_assets.pkg");
                int count = ExportPresetService.PackageAssetBundle(_workspaceRoot, pkgPath);
                OnLogReceived($"[PACKAGE] Bundled {count} asset(s) into '{Path.GetFileName(pkgPath)}'.");
            }
            _builtExePath = Path.Combine(outDir, $"{title}.exe");
            StatusLabel.Text = $"Status: Build Succeeded! Ready at {_builtExePath}";
            BtnRunGame.Visibility = Visibility.Visible;
            var resultDlg = new BuildResultDialog(true, title, _builtExePath) { Owner = this };
            resultDlg.ShowDialog();
        }
        else
        {
            StatusLabel.Text = "Status: Build Failed! Check compilation log above.";
            var resultDlg = new BuildResultDialog(false, title, "", "Ninja derleme işlemi sırasında hata oluştu.") { Owner = this };
            resultDlg.ShowDialog();
        }
    }

    private void ApplyBuildConfigsToWorkspace(string title, int fps, int resW, int resH)
    {
        try
        {
            string cfgDir = Path.Combine(_workspaceRoot, "data", "configs");
            Directory.CreateDirectory(cfgDir);
            UpdateConfigKey(Path.Combine(cfgDir, "engine.cfg"), "target_tick_hz", $"{fps}.0");
            UpdateConfigKey(Path.Combine(cfgDir, "renderer.cfg"), "width_pixels", resW.ToString());
            UpdateConfigKey(Path.Combine(cfgDir, "renderer.cfg"), "height_pixels", resH.ToString());
        }
        catch { }
    }

    private static void UpdateConfigKey(string cfgPath, string key, string newValue)
    {
        if (!File.Exists(cfgPath)) return;
        var lines = File.ReadAllLines(cfgPath);
        for (int i = 0; i < lines.Length; i++)
        {
            string trimmed = lines[i].Trim();
            int eq = trimmed.IndexOf('=');
            if (eq > 0 && trimmed[..eq].Trim() == key)
                lines[i] = $"{key} = {newValue}";
        }
        File.WriteAllLines(cfgPath, lines);
    }

    private void OnRunGameClick(object sender, RoutedEventArgs e)
    {
        if (File.Exists(_builtExePath))
        {
            Process.Start(new ProcessStartInfo(_builtExePath)
            {
                WorkingDirectory = Path.GetDirectoryName(_builtExePath)!
            });
        }
    }
}
