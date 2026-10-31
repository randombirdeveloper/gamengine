using System.Diagnostics;
using System.IO;
using System.Windows;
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
        int fps = (ComboFps?.SelectedIndex == 1) ? 120 : ((ComboFps?.SelectedIndex == 2) ? 30 : 60);
        var (resW, resH) = (ComboRes?.SelectedIndex) switch { 1 => (1920, 1080), 2 => (2560, 1440), _ => (1280, 720) };
        OnLogReceived($"[CONFIG] Target: {title} | {resW}x{resH} @ {fps} FPS");

        string outDir = Path.Combine(_workspaceRoot, TxtOutputPath.Text.Trim());
        bool success = await _builder.BuildGameExecutableAsync(_workspaceRoot, outDir, title);

        BuildProgress.IsIndeterminate = false;
        BuildProgress.Visibility = Visibility.Collapsed;
        BtnBuild.IsEnabled = true;

        if (success)
        {
            string manifestPath = Path.Combine(outDir, "project.manifest");
            File.WriteAllText(manifestPath, $"{{\n  \"ProjectName\": \"{title}\",\n  \"TargetFps\": {fps},\n  \"WindowWidth\": {resW},\n  \"WindowHeight\": {resH},\n  \"StartScene\": \"@scenes://main.scene\"\n}}\n");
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
