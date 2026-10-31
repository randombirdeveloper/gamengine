using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using GameEngine.Editor.Models;
using GameEngine.Editor.Services;
using Microsoft.Win32;

namespace GameEngine.Editor.Views;

public partial class NewProjectDialog : Window
{
    public string CreatedProjectPath { get; private set; } = "";
    public ProjectManifest? CreatedManifest { get; private set; }
    private readonly List<string> _discoveredPaths = [];
    private bool _syncingSelection;

    public NewProjectDialog(string defaultLocation)
    {
        InitializeComponent();
        TxtLocation.Text = Directory.Exists(defaultLocation) ? defaultLocation : Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments);
        LoadDiscoveredAndRecentProjects(defaultLocation);
        UpdateTargetPath();
    }

    private void LoadDiscoveredAndRecentProjects(string workspaceRoot)
    {
        _discoveredPaths.Clear();
        ComboRecentProjects.Items.Clear();
        ListInstalledProjects.Items.Clear();

        var recents = ProjectService.GetRecentProjects();
        var installed = ProjectService.DiscoverInstalledProjects(workspaceRoot);
        var recentSet = new HashSet<string>(recents, StringComparer.OrdinalIgnoreCase);

        foreach (string path in installed)
        {
            var mf = ProjectService.LoadProject(Path.Combine(path, "project.manifest"));
            string name = !string.IsNullOrWhiteSpace(mf?.ProjectName) ? mf.ProjectName : Path.GetFileName(path);
            string template = !string.IsNullOrWhiteSpace(mf?.TemplateType) ? mf.TemplateType : (mf?.Is3DMode == true ? "3D" : "2D");
            _discoveredPaths.Add(path);
            string tag = recentSet.Contains(path) ? "★ SON PROJE" : "📦 SİSTEM PROJESİ";
            string label = $"{tag} | {name} [{template}] — {path}";
            ComboRecentProjects.Items.Add(label);
            ListInstalledProjects.Items.Add(label);
        }

        if (_discoveredPaths.Count > 0)
        {
            ComboRecentProjects.SelectedIndex = 0;
            ListInstalledProjects.SelectedIndex = 0;
            BtnOpenRecent.IsEnabled = true;
        }
        else
        {
            ComboRecentProjects.Items.Add("(Henüz kayıtlı proje bulunamadı)");
            ComboRecentProjects.SelectedIndex = 0;
            BtnOpenRecent.IsEnabled = false;
        }
    }

    private void OnRecentComboSelectionChanged(object sender, SelectionChangedEventArgs e)
    {
        if (_syncingSelection || ComboRecentProjects.SelectedIndex < 0 || ComboRecentProjects.SelectedIndex >= _discoveredPaths.Count) return;
        _syncingSelection = true;
        ListInstalledProjects.SelectedIndex = ComboRecentProjects.SelectedIndex;
        _syncingSelection = false;
    }

    private void OnInstalledListSelectionChanged(object sender, SelectionChangedEventArgs e)
    {
        if (_syncingSelection || ListInstalledProjects.SelectedIndex < 0 || ListInstalledProjects.SelectedIndex >= _discoveredPaths.Count) return;
        _syncingSelection = true;
        ComboRecentProjects.SelectedIndex = ListInstalledProjects.SelectedIndex;
        _syncingSelection = false;
    }

    private void OnInstalledProjectDoubleClick(object sender, MouseButtonEventArgs e) => OpenSelectedDiscoveredProject();
    private void OnOpenRecentClick(object sender, RoutedEventArgs e) => OpenSelectedDiscoveredProject();

    private void OpenSelectedDiscoveredProject()
    {
        int idx = ListInstalledProjects.SelectedIndex >= 0 ? ListInstalledProjects.SelectedIndex : ComboRecentProjects.SelectedIndex;
        if (idx >= 0 && idx < _discoveredPaths.Count)
        {
            string path = _discoveredPaths[idx];
            if (Directory.Exists(path))
            {
                CreatedProjectPath = path;
                CreatedManifest = ProjectService.LoadProject(Path.Combine(path, "project.manifest"));
                DialogResult = true;
                Close();
            }
        }
    }

    private void OnBrowseExistingProjectClick(object sender, RoutedEventArgs e)
    {
        var dlg = new OpenFileDialog
        {
            Title = "Mevcut Proje Manifestini Seçin (project.manifest)",
            Filter = "Project Manifest (project.manifest)|*.manifest",
            InitialDirectory = TxtLocation.Text
        };
        if (dlg.ShowDialog() == true && Path.GetDirectoryName(dlg.FileName) is { } dir)
        {
            CreatedProjectPath = dir;
            CreatedManifest = ProjectService.LoadProject(dlg.FileName);
            DialogResult = true;
            Close();
        }
    }

    private void OnInputsChanged(object sender, TextChangedEventArgs e) => UpdateTargetPath();

    private void UpdateTargetPath()
    {
        if (TxtTargetPath == null || TxtLocation == null || TxtProjectName == null) return;
        string name = string.IsNullOrWhiteSpace(TxtProjectName.Text) ? "NewGame" : TxtProjectName.Text.Trim();
        TxtTargetPath.Text = Path.Combine(TxtLocation.Text.Trim(), name);
    }

    private void OnBrowseLocationClick(object sender, RoutedEventArgs e)
    {
        var dlg = new OpenFolderDialog { Title = "Proje Ana Dizinini Seçin", InitialDirectory = TxtLocation.Text };
        if (dlg.ShowDialog() == true) { TxtLocation.Text = dlg.FolderName; UpdateTargetPath(); }
    }

    private void OnCreateProjectClick(object sender, RoutedEventArgs e)
    {
        string name = TxtProjectName.Text.Trim();
        string loc = TxtLocation.Text.Trim();
        string author = TxtAuthor.Text.Trim();
        if (string.IsNullOrEmpty(name)) { StudioDialog.ShowWarning(this, "Uyarı", "Lütfen geçerli bir proje adı girin."); return; }
        if (!Directory.Exists(loc))
        {
            try { Directory.CreateDirectory(loc); }
            catch (Exception ex) { StudioDialog.ShowError(this, "Hata", $"Dizin oluşturulamadı: {ex.Message}"); return; }
        }

        string template = "2D Platformer";
        if (RbFpsShooter.IsChecked == true) template = "3D FPS Shooter & Polygon";
        else if (RbMario.IsChecked == true) template = "Super Mario World 1-1";
        else if (RbDungeon.IsChecked == true) template = "Top-Down Dungeon";
        else if (Rb3DSandbox.IsChecked == true) template = "3D Sandbox";
        else if (RbEmpty.IsChecked == true) template = "Empty Scene";

        (uint resW, uint resH) = ComboResolution.SelectedIndex switch { 1 => (1600u, 900u), 2 => (1920u, 1080u), _ => (1280u, 720u) };
        uint fps = ComboFps.SelectedIndex switch { 1 => 120u, 2 => 144u, _ => 60u };
        string locale = ComboLocale.SelectedIndex == 1 ? "en-US" : "tr-TR";

        try
        {
            CreatedManifest = ProjectService.CreateProject(loc, name, template, out string projectPath, author, resW, resH, fps, locale);
            CreatedProjectPath = projectPath;
            DialogResult = true;
            Close();
        }
        catch (Exception ex) { StudioDialog.ShowError(this, "Hata", $"Proje oluşturulurken bir hata oluştu: {ex.Message}"); }
    }

    private void OnCancelClick(object sender, RoutedEventArgs e) { DialogResult = false; Close(); }
}
