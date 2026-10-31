using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using GameEngine.Editor.Services;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Views;

public partial class CommandPaletteDialog : Window
{
    public sealed class PaletteItem
    {
        public string Title { get; set; } = "";
        public string Subtitle { get; set; } = "";
        public string Category { get; set; } = "";
        public string CategoryBadge { get; set; } = "";
        public Brush BadgeBg { get; set; } = Brushes.DimGray;
        public Brush BadgeFg { get; set; } = Brushes.White;
        public string Shortcut { get; set; } = "";
        public Action? Action { get; set; }
    }

    private readonly MainViewModel _vm;
    private readonly List<PaletteItem> _allItems = [];
    private string _activeCategory = "All";

    public CommandPaletteDialog(MainViewModel vm)
    {
        InitializeComponent();
        _vm = vm;
        Loaded += (_, _) => { PopulateItems(); FilterItems(); TxtSearch.Focus(); };
        KeyDown += OnWindowKeyDown;
    }

    private void PopulateItems()
    {
        _allItems.Clear();
        foreach (var ent in _vm.ActiveScene.RootEntities)
        {
            _allItems.Add(new PaletteItem
            {
                Title = ent.Name,
                Subtitle = $"Entity [Tag: {ent.Tag}, Layer: {ent.Layer}]",
                Category = "Entities",
                CategoryBadge = "ENT",
                BadgeBg = new SolidColorBrush(Color.FromRgb(30, 58, 138)),
                BadgeFg = new SolidColorBrush(Color.FromRgb(147, 197, 253)),
                Action = () => { _vm.SelectedEntity = ent; _vm.FocusCameraOnSelected(); }
            });
        }

        AddCommand("Play/Stop Game Simulation", "Toggle live embedded gameplay in viewport", "Play", () => _vm.TogglePlayGame());
        AddCommand("Launch Standalone Game", "Run native engine executable", "F5", () => _vm.LaunchStandaloneGame());
        AddCommand("Build Game Executable", "Package standalone distribution", "Ctrl+B", () => { if (Application.Current.MainWindow is MainWindow mw) mw.OnBuildClick(this, new RoutedEventArgs()); });
        AddCommand("Save Scene", "Persist current scene layout to disk", "Ctrl+S", () => { if (Application.Current.MainWindow is MainWindow mw) mw.OnSaveSceneClick(this, new RoutedEventArgs()); });
        AddCommand("New Scene", "Create an empty scene", "Ctrl+N", () => { if (Application.Current.MainWindow is MainWindow mw) mw.OnNewSceneClick(this, new RoutedEventArgs()); });
        AddCommand("Load 3D FPS Shooter & Polygon Simulator", "Load 3D tactical polygon range, enemy bots, assault rifle & armor pickups", "FPS 3D", () => _vm.LoadTemplateFpsShooter());
        AddCommand("Load Platformer Template", "Load 2D action platformer demo", "", () => _vm.LoadTemplatePlatformer());
        AddCommand("Generate Mario Platformer Level (MCP)", "Generate Super Mario World 1-1 level via MCP", "Mario", () => _vm.LoadTemplateMarioPlatformer());
        AddCommand("Load Dungeon Template", "Load 20-level roguelike dungeon", "", () => _vm.LoadTemplateDungeon());
        AddCommand("Toggle Fullscreen Game / Viewport", "Expand viewport to full screen for game testing", "F11", () => { if (Application.Current.MainWindow is MainWindow mw) mw.ToggleFullscreenViewport(); });
        AddCommand("Close Current Project", "Close active project and reset to empty scene", "", () => _vm.CloseProject());
        AddCommand("Reset Camera", "Return camera to home origin", "H", () => _vm.ResetCamera());
        AddCommand("Toggle 2D / 3D Mode", "Switch spatial projection mode", "F2", () => _vm.Is3DMode = !_vm.Is3DMode);
        AddCommand("Clear Console", "Wipe all console output and error counts", "", () => _vm.ClearLogs());
        AddCommand("Auto-Generate Tilemap Colliders", "Generate optimized box colliders from tilemap", "", () => TilemapColliderService.GenerateColliders(_vm.ActiveScene));

        foreach (var asset in AssetDatabaseService.FlattenAssets(_vm.AssetItems))
        {
            _allItems.Add(new PaletteItem
            {
                Title = asset.Name,
                Subtitle = $"Asset [{asset.Category}: {asset.RelativePath}]",
                Category = "Assets",
                CategoryBadge = "AST",
                BadgeBg = new SolidColorBrush(Color.FromRgb(74, 4, 78)),
                BadgeFg = new SolidColorBrush(Color.FromRgb(245, 208, 254)),
                Action = () => ExecuteAssetItem(asset)
            });
        }
    }

    private void ExecuteAssetItem(AssetItem asset)
    {
        string ext = Path.GetExtension(asset.FullPath).ToLowerInvariant();
        if (ext == ".scene")
        {
            _vm.LoadSceneFromDisk(asset.FullPath);
        }
        else if (ext is ".prefab" or ".png" or ".jpg" or ".obj" or ".gltf" or ".glb" or ".c" or ".bp")
        {
            _vm.SpawnFromDrop(asset.FullPath, 0, 0);
        }
        else if (ext is ".wav" or ".ogg")
        {
            AudioPlayerService.Instance.Play(asset.FullPath);
            _vm.AddLog($"[PALETTE] Playing audio asset '{asset.Name}'.");
        }
        else
        {
            _vm.AddLog($"[PALETTE] Selected asset '{asset.Name}' ({asset.RelativePath}).");
        }
    }

    private void AddCommand(string name, string desc, string shortcut, Action action)
    {
        _allItems.Add(new PaletteItem
        {
            Title = name,
            Subtitle = desc,
            Category = "Commands",
            CategoryBadge = "CMD",
            BadgeBg = new SolidColorBrush(Color.FromRgb(20, 83, 45)),
            BadgeFg = new SolidColorBrush(Color.FromRgb(134, 239, 172)),
            Shortcut = shortcut,
            Action = action
        });
    }

    private void FilterItems()
    {
        string q = TxtSearch.Text.Trim().ToLowerInvariant();
        var matches = _allItems.Where(item =>
        {
            if (_activeCategory != "All" && item.Category != _activeCategory) return false;
            if (string.IsNullOrEmpty(q)) return true;
            return item.Title.ToLowerInvariant().Contains(q) || item.Subtitle.ToLowerInvariant().Contains(q);
        }).ToList();

        ListResults.ItemsSource = matches;
        TxtMatchCount.Text = $"{matches.Count} matches";
        if (matches.Count > 0) ListResults.SelectedIndex = 0;
    }

    private void ExecuteSelected()
    {
        if (ListResults.SelectedItem is PaletteItem item)
        {
            Close();
            item.Action?.Invoke();
        }
    }

    private void OnSearchTextChanged(object sender, TextChangedEventArgs e) => FilterItems();

    private void OnSearchPreviewKeyDown(object sender, KeyEventArgs e)
    {
        if (e.Key == Key.Down && ListResults.SelectedIndex < ListResults.Items.Count - 1)
        {
            ListResults.SelectedIndex++;
            ListResults.ScrollIntoView(ListResults.SelectedItem);
            e.Handled = true;
        }
        else if (e.Key == Key.Up && ListResults.SelectedIndex > 0)
        {
            ListResults.SelectedIndex--;
            ListResults.ScrollIntoView(ListResults.SelectedItem);
            e.Handled = true;
        }
        else if (e.Key == Key.Enter)
        {
            ExecuteSelected();
            e.Handled = true;
        }
    }

    private void OnWindowKeyDown(object sender, KeyEventArgs e)
    {
        if (e.Key == Key.Escape) Close();
    }

    private void OnResultDoubleClick(object sender, MouseButtonEventArgs e) => ExecuteSelected();

    private void SetCategory(string cat, Button activeBtn)
    {
        _activeCategory = cat;
        BtnFilterAll.Background = BtnFilterEntities.Background = BtnFilterAssets.Background = BtnFilterCommands.Background = Brushes.Transparent;
        BtnFilterAll.Foreground = BtnFilterEntities.Foreground = BtnFilterAssets.Foreground = BtnFilterCommands.Foreground = new SolidColorBrush(Color.FromRgb(161, 161, 170));
        activeBtn.Background = new SolidColorBrush(Color.FromRgb(46, 46, 52));
        activeBtn.Foreground = Brushes.White;
        FilterItems();
    }

    private void OnFilterAllClick(object sender, RoutedEventArgs e) => SetCategory("All", BtnFilterAll);
    private void OnFilterEntitiesClick(object sender, RoutedEventArgs e) => SetCategory("Entities", BtnFilterEntities);
    private void OnFilterAssetsClick(object sender, RoutedEventArgs e) => SetCategory("Assets", BtnFilterAssets);
    private void OnFilterCommandsClick(object sender, RoutedEventArgs e) => SetCategory("Commands", BtnFilterCommands);
}
