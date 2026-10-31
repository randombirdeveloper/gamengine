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
        if (e.NewValue is AssetItem item) DisplayFolder(item);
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
        AssetGridList.ItemsSource = string.IsNullOrEmpty(filter) ?
            _currentFolderItem.Children :
            _currentFolderItem.Children.Where(c => c.Name.Contains(filter, StringComparison.OrdinalIgnoreCase)).ToList();
    }

    private void OnSearchTextChanged(object sender, TextChangedEventArgs e) => FilterItems();

    private Point _dragStartPoint;

    private void OnAssetMouseDown(object sender, MouseButtonEventArgs e)
    {
        _dragStartPoint = e.GetPosition(this);
    }

    private void OnAssetMouseMove(object sender, MouseEventArgs e)
    {
        if (e.LeftButton != MouseButtonState.Pressed) return;
        Point cur = e.GetPosition(this);
        if (Math.Abs(cur.X - _dragStartPoint.X) < 6 && Math.Abs(cur.Y - _dragStartPoint.Y) < 6) return;
        if (e.OriginalSource is FrameworkElement fe && fe.DataContext is AssetItem item && !item.IsDirectory)
        {
            DragDrop.DoDragDrop(fe, item.RelativePath, DragDropEffects.Copy);
        }
    }

    private void OnAssetDoubleClicked(object sender, MouseButtonEventArgs e)
    {
        if (AssetGridList.SelectedItem is not AssetItem item) return;
        if (item.IsDirectory) DisplayFolder(item);
        else if (item.Name.EndsWith(".scene", StringComparison.OrdinalIgnoreCase)) ViewModel?.LoadSceneFromDisk(item.FullPath);
        else if (item.Name.EndsWith(".prefab", StringComparison.OrdinalIgnoreCase))
        {
            if (ViewModel != null)
            {
                var ent = PrefabService.InstantiatePrefab(item.FullPath, ViewModel.ActiveScene, 0, 0, ViewModel.History);
                if (ent != null)
                {
                    ViewModel.SelectedEntity = ent;
                    HostSyncService.SyncEntityCreated(ViewModel.Host, ent);
                    ViewModel.LiveSync.SendEntityCreated(ent);
                    ViewModel.AddLog($"[PREFAB] Instantiated '{item.Name}' into scene.");
                }
            }
        }
        else if (item.Name.EndsWith(".png", StringComparison.OrdinalIgnoreCase) || item.Name.EndsWith(".jpg", StringComparison.OrdinalIgnoreCase))
        {
            var dlg = new SpriteSlicerDialog(ViewModel?.WorkspaceRoot ?? "", item.FullPath) { Owner = Window.GetWindow(this) };
            dlg.ShowDialog();
        }
        else if (item.Category == "Audio")
        {
            AudioPlayerService.Instance.Play(item.FullPath);
            ViewModel?.AddLog($"[AUDIO] Playing sound preview for '{item.Name}'.");
        }
        else ViewModel?.AddLog($"[ASSET] Selected asset '{item.Name}' ({item.Category}).");
    }

    private void OnDragOver(object sender, DragEventArgs e)
    {
        e.Effects = e.Data.GetDataPresent(DataFormats.FileDrop) ? DragDropEffects.Copy : DragDropEffects.None;
        e.Handled = true;
    }

    private void OnDropFiles(object sender, DragEventArgs e)
    {
        if (e.Data.GetDataPresent(DataFormats.FileDrop) && e.Data.GetData(DataFormats.FileDrop) is string[] files && files.Length > 0)
        {
            ViewModel?.ImportFilesToAssets(files, _currentFolderPath);
            if (_currentFolderItem != null) { ViewModel?.RefreshAssets(); DisplayFolder(_currentFolderItem); }
        }
    }

    public void ImportAssetWithDialog() => OnImportClick(this, new RoutedEventArgs());

    private void OnImportClick(object sender, RoutedEventArgs e)
    {
        var dlg = new OpenFileDialog
        {
            Multiselect = true,
            Title = "Import Assets into Engine",
            Filter = "All Assets|*.png;*.jpg;*.wav;*.ogg;*.mp3;*.scene;*.c;*.h;*.mat;*.prefab|Images|*.png;*.jpg|Audio|*.wav;*.ogg;*.mp3|Scenes|*.scene|All Files|*.*"
        };
        if (dlg.ShowDialog() == true && dlg.FileNames.Length > 0)
        {
            ViewModel?.ImportFilesToAssets(dlg.FileNames, _currentFolderPath);
            ViewModel?.RefreshAssets();
        }
    }

    private void OnRefreshClick(object sender, RoutedEventArgs e) => ViewModel?.RefreshAssets();

    private void OnOpenExplorerClick(object sender, RoutedEventArgs e)
    {
        string dir = _currentFolderPath ?? Path.Combine(ViewModel?.WorkspaceRoot ?? AppDomain.CurrentDomain.BaseDirectory, "data", "assets");
        if (Directory.Exists(dir)) Process.Start(new ProcessStartInfo("explorer.exe", dir) { UseShellExecute = true });
    }

    public void SetCardZoom(double size)
    {
        AssetGridList.FontSize = Math.Clamp(size / 6.0, 9.0, 14.0);
    }
}
