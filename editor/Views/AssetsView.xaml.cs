using System.Diagnostics;
using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using GameEngine.Editor.Services;
using GameEngine.Editor.ViewModels;
using Microsoft.Win32;

namespace GameEngine.Editor.Views;

public partial class AssetsView : UserControl
{
    private MainViewModel? ViewModel => DataContext as MainViewModel;
    private string? _currentFolderPath;
    private AssetItem? _currentFolderItem;

    public AssetsView()
    {
        InitializeComponent();
        Loaded += OnLoaded;
    }

    private void OnLoaded(object sender, RoutedEventArgs e)
    {
        if (FolderTree.Items.Count > 0 && FolderTree.SelectedItem == null)
        {
            if (FolderTree.Items[0] is AssetItem root)
            {
                DisplayFolder(root);
            }
        }
    }

    private void OnFolderSelected(object sender, RoutedPropertyChangedEventArgs<object> e)
    {
        if (e.NewValue is AssetItem item)
        {
            DisplayFolder(item);
        }
    }

    private void DisplayFolder(AssetItem folder)
    {
        _currentFolderItem = folder;
        _currentFolderPath = folder.FullPath;
        BreadcrumbText.Text = string.IsNullOrEmpty(folder.RelativePath) ? "Assets" : $"Assets > {folder.RelativePath}";
        FilterItems();
    }

    private void FilterItems()
    {
        if (_currentFolderItem == null) return;
        string filter = SearchBox.Text.Trim();
        if (string.IsNullOrEmpty(filter))
        {
            AssetGridList.ItemsSource = _currentFolderItem.Children;
        }
        else
        {
            AssetGridList.ItemsSource = _currentFolderItem.Children
                .Where(c => c.Name.Contains(filter, StringComparison.OrdinalIgnoreCase))
                .ToList();
        }
    }

    private void OnSearchTextChanged(object sender, TextChangedEventArgs e)
    {
        FilterItems();
    }

    private void OnAssetMouseDown(object sender, MouseButtonEventArgs e)
    {
        if (e.OriginalSource is FrameworkElement fe && fe.DataContext is AssetItem item && !item.IsDirectory)
        {
            DragDrop.DoDragDrop(fe, item.RelativePath, DragDropEffects.Copy);
        }
    }

    private void OnAssetDoubleClicked(object sender, MouseButtonEventArgs e)
    {
        if (AssetGridList.SelectedItem is AssetItem item)
        {
            if (item.IsDirectory)
            {
                DisplayFolder(item);
            }
            else if (item.Name.EndsWith(".scene", StringComparison.OrdinalIgnoreCase))
            {
                ViewModel?.LoadSceneFromDisk(item.FullPath);
            }
            else
            {
                ViewModel?.AddLog($"[ASSET] Selected asset '{item.Name}' ({item.Category}).");
            }
        }
    }

    private void OnDragOver(object sender, DragEventArgs e)
    {
        if (e.Data.GetDataPresent(DataFormats.FileDrop))
        {
            e.Effects = DragDropEffects.Copy;
            e.Handled = true;
        }
    }

    private void OnDropFiles(object sender, DragEventArgs e)
    {
        if (e.Data.GetDataPresent(DataFormats.FileDrop))
        {
            var files = e.Data.GetData(DataFormats.FileDrop) as string[];
            if (files != null && files.Length > 0)
            {
                ViewModel?.ImportFilesToAssets(files, _currentFolderPath);
                if (_currentFolderItem != null)
                {
                    ViewModel?.RefreshAssets();
                    DisplayFolder(_currentFolderItem);
                }
            }
        }
    }

    public void ImportAssetWithDialog()
    {
        OnImportClick(this, new RoutedEventArgs());
    }

    private void OnImportClick(object sender, RoutedEventArgs e)
    {
        var dlg = new OpenFileDialog
        {
            Multiselect = true,
            Title = "Import Assets into Engine",
            Filter = "All Assets|*.png;*.jpg;*.wav;*.ogg;*.mp3;*.scene;*.c;*.h;*.mat;*.prefab|Images|*.png;*.jpg;*.bmp|Audio|*.wav;*.ogg;*.mp3|Scenes|*.scene|Scripts|*.c;*.h;*.cs;*.lua|All Files|*.*"
        };

        if (dlg.ShowDialog() == true && dlg.FileNames.Length > 0)
        {
            ViewModel?.ImportFilesToAssets(dlg.FileNames, _currentFolderPath);
            ViewModel?.RefreshAssets();
        }
    }

    private void OnRefreshClick(object sender, RoutedEventArgs e)
    {
        ViewModel?.RefreshAssets();
    }

    private void OnOpenExplorerClick(object sender, RoutedEventArgs e)
    {
        string dir = _currentFolderPath ?? Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "data", "assets");
        if (Directory.Exists(dir))
        {
            Process.Start(new ProcessStartInfo("explorer.exe", dir) { UseShellExecute = true });
        }
    }
}
