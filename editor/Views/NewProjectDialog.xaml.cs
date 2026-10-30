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
        UpdateTargetPath();
    }

    private void OnInputsChanged(object sender, TextChangedEventArgs e)
    {
        UpdateTargetPath();
    }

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

        if (string.IsNullOrEmpty(name))
        {
            MessageBox.Show("Lütfen geçerli bir proje adı girin.", "Uyarı", MessageBoxButton.OK, MessageBoxImage.Warning);
            return;
        }

        if (!Directory.Exists(loc))
        {
            try
            {
                Directory.CreateDirectory(loc);
            }
            catch (Exception ex)
            {
                MessageBox.Show($"Dizin oluşturulamadı: {ex.Message}", "Hata", MessageBoxButton.OK, MessageBoxImage.Error);
                return;
            }
        }

        string template = "2D Platformer";
        if (RbDungeon.IsChecked == true) template = "Top-Down Dungeon";
        else if (RbEmpty.IsChecked == true) template = "Empty Scene";

        try
        {
            CreatedManifest = ProjectService.CreateProject(loc, name, template, out string projectPath);
            CreatedProjectPath = projectPath;
            DialogResult = true;
            Close();
        }
        catch (Exception ex)
        {
            MessageBox.Show($"Proje oluşturulurken bir hata oluştu: {ex.Message}", "Hata", MessageBoxButton.OK, MessageBoxImage.Error);
        }
    }

    private void OnCancelClick(object sender, RoutedEventArgs e)
    {
        DialogResult = false;
        Close();
    }
}
