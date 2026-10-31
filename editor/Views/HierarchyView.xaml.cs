using System.Windows;
using System.Windows.Controls;
using GameEngine.Editor.Models;
using GameEngine.Editor.Services;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Views;

public partial class HierarchyView : UserControl
{
    private MainViewModel? ViewModel => DataContext as MainViewModel;

    public HierarchyView()
    {
        InitializeComponent();
        DataContextChanged += (_, _) => RefreshTree();
    }

    public void RefreshTree()
    {
        if (ViewModel != null)
        {
            EntityTree.ItemsSource = ViewModel.ActiveScene.RootEntities;
        }
    }

    private void OnTreeSelectedItemChanged(object sender, RoutedPropertyChangedEventArgs<object> e)
    {
        if (ViewModel != null && e.NewValue is Entity ent)
        {
            ViewModel.SelectedEntity = ent;
        }
    }

    private void OnVisibilityOrLockChanged(object sender, RoutedEventArgs e)
    {
        if (ViewModel != null) ViewModel.ActiveScene.IsDirty = true;
        if (Application.Current?.MainWindow is MainWindow mw)
        {
            mw.ViewportPanel.Redraw();
            mw.InspectorPanel.OnEntityChanged();
        }
    }

    private void OnSearchTextChanged(object sender, TextChangedEventArgs e)
    {
        string query = SearchBox.Text.Trim().ToLowerInvariant();
        if (ViewModel == null) return;

        if (string.IsNullOrEmpty(query))
        {
            EntityTree.ItemsSource = ViewModel.ActiveScene.RootEntities;
        }
        else
        {
            var filtered = ViewModel.ActiveScene.RootEntities.Where(x => x.Name.ToLowerInvariant().Contains(query)).ToList();
            EntityTree.ItemsSource = filtered;
        }
    }

    private void OnAddEntityMenuClick(object sender, RoutedEventArgs e)
    {
        ViewModel?.CreateNewEntity("GameObject");
    }

    private void OnCreateEmptyClick(object sender, RoutedEventArgs e)
    {
        ViewModel?.CreateNewEntity("EmptyObject");
    }

    private void OnCreateSpriteClick(object sender, RoutedEventArgs e)
    {
        ViewModel?.SpawnFromDrop("SpriteRenderer", 0, 0);
    }

    private void OnCreateLightClick(object sender, RoutedEventArgs e)
    {
        ViewModel?.SpawnFromDrop("Light", 0, 50);
    }

    private void OnCreateCameraClick(object sender, RoutedEventArgs e)
    {
        ViewModel?.SpawnFromDrop("Camera", 0, 0);
    }

    private void OnDuplicateClick(object sender, RoutedEventArgs e)
    {
        ViewModel?.DuplicateSelectedEntity();
    }

    private void OnDeleteClick(object sender, RoutedEventArgs e)
    {
        ViewModel?.DeleteSelectedEntity();
    }

    private void OnCreatePhysicsBodyClick(object sender, RoutedEventArgs e)
    {
        ViewModel?.SpawnFromDrop("PhysicsBody", 0, 0);
    }

    private void OnCreateAudioClick(object sender, RoutedEventArgs e)
    {
        if (ViewModel?.SelectedEntity != null)
        {
            ViewModel.SelectedEntity.Components.Add(new AudioSourceComponent());
        }
    }

    private void OnFocusClick(object sender, RoutedEventArgs e) => ViewModel?.FocusCameraOnSelected();

    private void OnSaveAsPrefabClick(object sender, RoutedEventArgs e)
    {
        if (ViewModel?.SelectedEntity != null)
        {
            string prefabsDir = System.IO.Path.Combine(ViewModel.WorkspaceRoot, "data", "assets", "prefabs");
            string path = PrefabService.SaveEntityAsPrefab(ViewModel.SelectedEntity, prefabsDir);
            string rootPrefabsDir = System.IO.Path.Combine(ViewModel.WorkspaceRoot, "data", "prefabs");
            PrefabService.SaveEntityAsPrefab(ViewModel.SelectedEntity, rootPrefabsDir);
            ViewModel.RefreshAssets();
            ViewModel.AddLog($"[PREFAB] Saved entity '{ViewModel.SelectedEntity.Name}' to {path}.");
        }
    }
}
