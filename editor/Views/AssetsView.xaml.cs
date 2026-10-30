using System.Diagnostics;
using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using GameEngine.Editor.Services;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Views;

public partial class AssetsView : UserControl
{
    private MainViewModel? ViewModel => DataContext as MainViewModel;

    public AssetsView()
    {
        InitializeComponent();
    }

    private void OnFolderSelected(object sender, RoutedPropertyChangedEventArgs<object> e)
    {
        if (e.NewValue is AssetItem item)
        {
            FilesList.ItemsSource = item.Children;
        }
    }

    private void OnFileListMouseDown(object sender, MouseButtonEventArgs e)
    {
        if (e.OriginalSource is FrameworkElement fe && fe.DataContext is AssetItem item && !item.IsDirectory)
        {
            string dragPayload = item.RelativePath;
            DragDrop.DoDragDrop(fe, dragPayload, DragDropEffects.Copy);
        }
    }

    private void OnFileDoubleClicked(object sender, MouseButtonEventArgs e)
    {
        if (FilesList.SelectedItem is AssetItem item && !item.IsDirectory)
        {
            if (item.Name.EndsWith(".scene", StringComparison.OrdinalIgnoreCase))
            {
                ViewModel?.LoadSceneFromDisk(item.FullPath);
            }
            else
            {
                ViewModel?.AddLog($"[ASSET] Selected asset '{item.Name}' ({item.Category}).");
            }
        }
    }

    private void OnRefreshClick(object sender, RoutedEventArgs e)
    {
        ViewModel?.RefreshAssets();
    }

    private void OnOpenExplorerClick(object sender, RoutedEventArgs e)
    {
        string dataDir = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "data");
        if (Directory.Exists(dataDir))
        {
            Process.Start(new ProcessStartInfo("explorer.exe", dataDir) { UseShellExecute = true });
        }
    }
}
