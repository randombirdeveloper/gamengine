using System.Diagnostics;
using System.IO;
using System.Windows;
using System.Windows.Controls;
using GameEngine.Editor.Models;
using GameEngine.Editor.Services;

namespace GameEngine.Editor.Views;

public partial class BuildSettingsDialog : Window
{
    private readonly BuildService _builder = new();
    private string _builtArtifactPath = "";
    private readonly string _workspaceRoot;
    private readonly List<ExportPreset> _presets = ExportPresetService.GetAvailablePresets();

    public BuildSettingsDialog(string workspaceRoot)
    {
        InitializeComponent();
        _workspaceRoot = workspaceRoot;
        _builder.LogReceived += OnLogReceived;
        var manifest = ProjectService.LoadProject(Path.Combine(_workspaceRoot, "project.manifest"));
        if (manifest != null)
        {
            if (!string.IsNullOrWhiteSpace(manifest.ProjectName)) TxtGameTitle.Text = manifest.ProjectName;
            ComboFps.SelectedIndex = manifest.TargetFps switch { 30 => 0, 120 => 2, >= 200 => 3, _ => 1 };
            ComboRes.SelectedIndex = (manifest.WindowWidth, manifest.WindowHeight) switch
            {
                (1920, 1080) => 1,
                (800, 600) => 2,
                _ => 0
            };
        }
    }

    private void OnPlatformSelectionChanged(object sender, SelectionChangedEventArgs e)
    {
        if (TxtOutputPath == null || TxtPlatformHint == null || ComboPlatform == null) return;
        int idx = Math.Clamp(ComboPlatform.SelectedIndex, 0, _presets.Count - 1);
        var preset = _presets[idx];
        TxtOutputPath.Text = preset.DefaultSubfolder;
        TxtPlatformHint.Text = preset.TargetPlatform switch
        {
            "wasm-web" => "Generates playable HTML5 + WebGL2 Canvas + WebAssembly (.html, .wasm, .js) bundle for browsers.",
            "android-apk" => "Packages ARM64 Android APK archive (.apk) with SDLActivity manifest, assets.pkg, and ADB installer script.",
            "linux-x64" => "Packages POSIX x64 ELF binary (.elf) with launch.sh shell script and VFS data directory.",
            "macos-universal" => "Packages macOS Universal .app bundle (Contents/MacOS + Info.plist + VFS assets).",
            _ => "Builds native C17 Windows x64 standalone executable (.exe) with SDL3.dll and VFS data bundle."
        };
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
        int idx = Math.Clamp(ComboPlatform?.SelectedIndex ?? 0, 0, _presets.Count - 1);
        var preset = _presets[idx];
        StatusLabel.Text = $"Status: Building & packaging for {preset.Name}...";
        BuildLogList.Items.Clear();

        string title = TxtGameTitle.Text.Trim();
        if (string.IsNullOrEmpty(title)) title = "CrimsonWard";
        int fps = (ComboFps?.SelectedIndex) switch { 0 => 30, 1 => 60, 2 => 120, 3 => 240, _ => 60 };
        var (resW, resH) = (ComboRes?.SelectedIndex) switch { 1 => (1920, 1080), 2 => (800, 600), _ => (1280, 720) };
        OnLogReceived($"[CONFIG] Target: {title} | Platform: {preset.TargetPlatform} | {resW}x{resH} @ {fps} FPS");

        if (Owner is MainWindow mw && mw.ViewModel?.ActiveScene != null)
        {
            string mainScenePath = Path.Combine(_workspaceRoot, "data", "scenes", "main.scene");
            Directory.CreateDirectory(Path.GetDirectoryName(mainScenePath)!);
            SceneSerializer.SaveScene(mw.ViewModel.ActiveScene, mainScenePath);
        }

        var manifest = ProjectService.LoadProject(Path.Combine(_workspaceRoot, "project.manifest")) ?? new ProjectManifest();
        manifest.ProjectName = title;
        manifest.TargetFps = (uint)fps;
        manifest.WindowWidth = (uint)resW;
        manifest.WindowHeight = (uint)resH;
        manifest.StartScene = "@scenes://main.scene";
        ProjectService.SaveProject(_workspaceRoot, manifest);
        ApplyBuildConfigsToWorkspace(title, fps, resW, resH);

        string outDir = Path.Combine(_workspaceRoot, TxtOutputPath.Text.Trim());
        bool success = await _builder.BuildGameExecutableAsync(_workspaceRoot, outDir, title, preset.TargetPlatform);

        BuildProgress.IsIndeterminate = false;
        BuildProgress.Visibility = Visibility.Collapsed;
        BtnBuild.IsEnabled = true;

        if (success)
        {
            ProjectService.SaveProject(outDir, manifest);
            if (ChkBundlePkg.IsChecked == true)
            {
                string pkgPath = Path.Combine(outDir, "game_assets.pkg");
                int count = ExportPresetService.PackageAssetBundle(_workspaceRoot, pkgPath);
                OnLogReceived($"[PACKAGE] Bundled {count} asset(s) into '{Path.GetFileName(pkgPath)}'.");
            }
            _builtArtifactPath = Path.Combine(outDir, $"{title}{preset.BinaryExtension}");
            StatusLabel.Text = $"Status: Build Succeeded! Output: {_builtArtifactPath}";
            BtnRunGame.Visibility = Visibility.Visible;
            var resultDlg = new BuildResultDialog(true, $"{title} ({preset.TargetPlatform})", _builtArtifactPath) { Owner = this };
            resultDlg.ShowDialog();
        }
        else
        {
            StatusLabel.Text = "Status: Build Failed! Check compilation log above.";
            var resultDlg = new BuildResultDialog(false, title, "", "Ninja derleme veya paketleme işlemi sırasında hata oluştu.") { Owner = this };
            resultDlg.ShowDialog();
        }
    }

    private void ApplyBuildConfigsToWorkspace(string title, int fps, int resW, int resH)
    {
        try
        {
            string cfgDir = Path.Combine(_workspaceRoot, "data", "configs");
            Directory.CreateDirectory(cfgDir);
            UpdateConfigKey(Path.Combine(cfgDir, "engine.cfg"), ["fixed_simulation_hz", "target_tick_hz"], $"{fps}.0");
            UpdateConfigKey(Path.Combine(cfgDir, "renderer.cfg"), ["initial_width_pixels", "width_pixels"], resW.ToString());
            UpdateConfigKey(Path.Combine(cfgDir, "renderer.cfg"), ["initial_height_pixels", "height_pixels"], resH.ToString());
            string locDir = Path.Combine(_workspaceRoot, "data", "locales");
            UpdateConfigKey(Path.Combine(locDir, "tr-TR.loc"), ["title"], $"\"{title}\"");
            UpdateConfigKey(Path.Combine(locDir, "en-US.loc"), ["title"], $"\"{title}\"");
        }
        catch { }
    }

    private static void UpdateConfigKey(string cfgPath, string[] keys, string newValue)
    {
        if (!File.Exists(cfgPath)) return;
        var lines = File.ReadAllLines(cfgPath).ToList();
        bool updated = false;
        for (int i = 0; i < lines.Count; i++)
        {
            string trimmed = lines[i].Trim();
            int eq = trimmed.IndexOf('=');
            if (eq <= 0) continue;
            string currentKey = trimmed[..eq].Trim();
            if (keys.Contains(currentKey, StringComparer.OrdinalIgnoreCase))
            {
                lines[i] = $"{keys[0]} = {newValue}";
                updated = true;
            }
        }
        if (!updated && keys.Length > 0) lines.Add($"{keys[0]} = {newValue}");
        File.WriteAllLines(cfgPath, lines);
    }

    private void OnRunGameClick(object sender, RoutedEventArgs e)
    {
        if (string.IsNullOrEmpty(_builtArtifactPath)) return;
        if (_builtArtifactPath.EndsWith(".exe", StringComparison.OrdinalIgnoreCase) && File.Exists(_builtArtifactPath))
        {
            Process.Start(new ProcessStartInfo(_builtArtifactPath) { WorkingDirectory = Path.GetDirectoryName(_builtArtifactPath)! });
        }
        else if (_builtArtifactPath.EndsWith(".html", StringComparison.OrdinalIgnoreCase) && File.Exists(_builtArtifactPath))
        {
            Process.Start(new ProcessStartInfo(_builtArtifactPath) { UseShellExecute = true });
        }
        else if (File.Exists(_builtArtifactPath) || Directory.Exists(_builtArtifactPath))
        {
            Process.Start("explorer.exe", $"/select,\"{_builtArtifactPath}\"");
        }
    }
}
