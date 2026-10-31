using System.IO;
using System.Windows;
using System.Windows.Controls;
using GameEngine.Editor.Models;
using GameEngine.Editor.Services;
using Microsoft.Win32;

namespace GameEngine.Editor.Views;

public partial class NewProjectDialog : Window
{
    public string CreatedProjectPath { get; private set; } = "";
    public ProjectManifest? CreatedManifest { get; private set; }

    public NewProjectDialog(string defaultLocation)
    {
        InitializeComponent();
        TxtLocation.Text = Directory.Exists(defaultLocation) ? defaultLocation : Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments);
        LoadRecentProjectsList();
        UpdateTargetPath();
    }

    private void LoadRecentProjectsList()
    {
        var recents = ProjectService.GetRecentProjects();
        ComboRecentProjects.Items.Clear();
        foreach (string path in recents) ComboRecentProjects.Items.Add(path);
        if (ComboRecentProjects.Items.Count > 0)
        {
            ComboRecentProjects.SelectedIndex = 0;
            BtnOpenRecent.IsEnabled = true;
        }
        else
        {
            ComboRecentProjects.Items.Add("(Henüz kayıtlı son proje yok)");
            ComboRecentProjects.SelectedIndex = 0;
            BtnOpenRecent.IsEnabled = false;
        }
    }

    private void OnOpenRecentClick(object sender, RoutedEventArgs e)
    {
        if (ComboRecentProjects.SelectedItem is string path && Directory.Exists(path))
        {
            CreatedProjectPath = path;
            CreatedManifest = ProjectService.LoadProject(Path.Combine(path, "project.manifest"));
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
        var dlg = new OpenFolderDialog
        {
            Title = "Proje Ana Dizinini Seçin",
            InitialDirectory = TxtLocation.Text
        };
        if (dlg.ShowDialog() == true)
        {
            TxtLocation.Text = dlg.FolderName;
            UpdateTargetPath();
        }
    }

    private void OnCreateProjectClick(object sender, RoutedEventArgs e)
    {
        string name = TxtProjectName.Text.Trim();
        string loc = TxtLocation.Text.Trim();
        string author = TxtAuthor.Text.Trim();

        if (string.IsNullOrEmpty(name))
        {
            StudioDialog.ShowWarning(this, "Uyarı", "Lütfen geçerli bir proje adı girin.");
            return;
        }

        if (!Directory.Exists(loc))
        {
            try { Directory.CreateDirectory(loc); }
            catch (Exception ex)
            {
                StudioDialog.ShowError(this, "Hata", $"Dizin oluşturulamadı: {ex.Message}");
                return;
            }
        }

        string template = "2D Platformer";
        if (RbMario.IsChecked == true) template = "Super Mario World 1-1";
        else if (RbDungeon.IsChecked == true) template = "Top-Down Dungeon";
        else if (Rb3DSandbox.IsChecked == true) template = "3D Sandbox";
        else if (RbEmpty.IsChecked == true) template = "Empty Scene";

        (uint resW, uint resH) = ComboResolution.SelectedIndex switch
        {
            1 => (1600u, 900u),
            2 => (1920u, 1080u),
            _ => (1280u, 720u)
        };
        uint fps = ComboFps.SelectedIndex switch { 1 => 120u, 2 => 144u, _ => 60u };
        string locale = ComboLocale.SelectedIndex == 1 ? "en-US" : "tr-TR";

        try
        {
            CreatedManifest = ProjectService.CreateProject(loc, name, template, out string projectPath, author, resW, resH, fps, locale);
            CreatedProjectPath = projectPath;
            DialogResult = true;
            Close();
        }
        catch (Exception ex)
        {
            StudioDialog.ShowError(this, "Hata", $"Proje oluşturulurken bir hata oluştu: {ex.Message}");
        }
    }

    private void OnCancelClick(object sender, RoutedEventArgs e)
    {
        DialogResult = false;
        Close();
    }
}
