using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using GameEngine.Editor.ViewModels;
using GameEngine.Editor.Views;
using Microsoft.Win32;

namespace GameEngine.Editor;

public partial class MainWindow : Window
{
    public MainViewModel ViewModel { get; } = new();

    public MainWindow()
    {
        InitializeComponent();
        DataContext = ViewModel;

        ViewModel.PropertyChanged += (_, e) =>
        {
            if (e.PropertyName == nameof(ViewModel.SelectedEntity))
            {
                InspectorPanel.OnEntityChanged();
                ViewportPanel.Redraw();
            }
            else if (e.PropertyName == nameof(ViewModel.ActiveScene))
            {
                HierarchyPanel.RefreshTree();
                InspectorPanel.OnEntityChanged();
                ViewportPanel.Redraw();
                StatusSceneText.Text = $"Active Scene: {ViewModel.ActiveScene.Name}";
            }
            else if (e.PropertyName == nameof(ViewModel.ActiveTool))
            {
                UpdateToolButtons(ViewModel.ActiveTool);
            }
            else if (e.PropertyName == nameof(ViewModel.IsGameRunning))
            {
                BtnPlay.Background = ViewModel.IsGameRunning ? new SolidColorBrush(Color.FromRgb(37, 99, 235)) : Brushes.Transparent;
                BtnPlay.ToolTip = ViewModel.IsGameRunning ? "Running (Click to Stop)" : "Play (Ctrl+P)";
            }
            else if (e.PropertyName == nameof(ViewModel.IsBuilding))
            {
                BuildOverlay.Visibility = ViewModel.IsBuilding ? Visibility.Visible : Visibility.Collapsed;
            }
            else if (e.PropertyName == nameof(ViewModel.BuildStatus))
            {
                TxtBuildOverlayStatus.Text = ViewModel.BuildStatus;
                TxtBuildOverlayLog.Text = ViewModel.BuildStatus;
            }
        };

        var hotReload = new Services.ScriptHotReloadService();
        hotReload.Start(System.IO.Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "data", "scripts"));
        hotReload.ScriptModified += p => Dispatcher.Invoke(() => ViewModel.AddLog($"[HOT-RELOAD] Script modified: {System.IO.Path.GetFileName(p)}."));

        KeyDown += OnWindowKeyDown;
    }

    private void UpdateToolButtons(string tool)
    {
        BtnToolHand.Background = (tool == "Hand") ? new SolidColorBrush(Color.FromRgb(56, 56, 56)) : Brushes.Transparent;
        BtnToolMove.Background = (tool == "Move") ? new SolidColorBrush(Color.FromRgb(56, 56, 56)) : Brushes.Transparent;
        BtnToolRotate.Background = (tool == "Rotate") ? new SolidColorBrush(Color.FromRgb(56, 56, 56)) : Brushes.Transparent;
        BtnToolScale.Background = (tool == "Scale") ? new SolidColorBrush(Color.FromRgb(56, 56, 56)) : Brushes.Transparent;
    }

    private void OnToolHandClick(object sender, RoutedEventArgs e) { ViewModel.ActiveTool = "Hand"; ViewportPanel.Redraw(); }
    private void OnToolMoveClick(object sender, RoutedEventArgs e) { ViewModel.ActiveTool = "Move"; ViewportPanel.Redraw(); }
    private void OnToolRotateClick(object sender, RoutedEventArgs e) { ViewModel.ActiveTool = "Rotate"; ViewportPanel.Redraw(); }
    private void OnToolScaleClick(object sender, RoutedEventArgs e) { ViewModel.ActiveTool = "Scale"; ViewportPanel.Redraw(); }

    private void OnSpriteSlicerClick(object sender, RoutedEventArgs e)
    {
        var dlg = new SpriteSlicerDialog(ViewModel.WorkspaceRoot) { Owner = this };
        dlg.ShowDialog();
    }

    private void OnLocalizationClick(object sender, RoutedEventArgs e)
    {
        var dlg = new LocalizationEditorDialog(ViewModel.WorkspaceRoot) { Owner = this };
        dlg.ShowDialog();
    }

    private void OnWindowKeyDown(object sender, KeyEventArgs e)
    {
        if (Keyboard.Modifiers == ModifierKeys.Control && e.Key == Key.Z) { ViewModel.Undo(); ViewportPanel.Redraw(); e.Handled = true; }
        else if (Keyboard.Modifiers == ModifierKeys.Control && e.Key == Key.Y) { ViewModel.Redo(); ViewportPanel.Redraw(); e.Handled = true; }
        else if (Keyboard.Modifiers == ModifierKeys.Control && e.Key == Key.S) { ViewModel.SaveCurrentScene(); e.Handled = true; }
        else if (Keyboard.Modifiers == ModifierKeys.Control && e.Key == Key.B) { _ = ViewModel.BuildGameAsync(); e.Handled = true; }
        else if (Keyboard.Modifiers == ModifierKeys.Control && e.Key == Key.D) { ViewModel.DuplicateSelectedEntity(); ViewportPanel.Redraw(); e.Handled = true; }
        else if (e.Key == Key.Delete) { ViewModel.DeleteSelectedEntity(); ViewportPanel.Redraw(); e.Handled = true; }
    }

    private void OnPlayClick(object sender, RoutedEventArgs e) => ViewModel.TogglePlayGame();
    private void OnStopClick(object sender, RoutedEventArgs e) { if (ViewModel.IsGameRunning) ViewModel.TogglePlayGame(); }
    private void OnBuildClick(object sender, RoutedEventArgs e) => _ = ViewModel.BuildGameAsync();

    private void OnBuildSettingsClick(object sender, RoutedEventArgs e)
    {
        var dlg = new BuildSettingsDialog(ViewModel.WorkspaceRoot) { Owner = this };
        if (dlg.ShowDialog() == true) _ = ViewModel.BuildGameAsync();
    }

    private void OnNewProjectClick(object sender, RoutedEventArgs e)
    {
        var dlg = new NewProjectDialog(ViewModel.WorkspaceRoot) { Owner = this };
        if (dlg.ShowDialog() == true && !string.IsNullOrEmpty(dlg.CreatedProjectPath))
        {
            ViewModel.OpenProject(dlg.CreatedProjectPath);
            ViewportPanel.Redraw();
        }
    }

    private void OnOpenProjectClick(object sender, RoutedEventArgs e)
    {
        var dlg = new OpenFileDialog
        {
            Title = "Proje Manifestini Seçin",
            Filter = "Project Manifest (*.manifest)|*.manifest|All Files (*.*)|*.*",
            InitialDirectory = ViewModel.WorkspaceRoot
        };
        if (dlg.ShowDialog() == true && System.IO.Path.GetDirectoryName(dlg.FileName) is { } dir)
        {
            ViewModel.OpenProject(dir);
            ViewportPanel.Redraw();
        }
    }

    private void OnNewSceneClick(object sender, RoutedEventArgs e)
    {
        ViewModel.ActiveScene = Models.Scene.CreateDefault2D();
        ViewModel.SelectedEntity = null;
        ViewModel.History.Clear();
        ViewportPanel.Redraw();
    }

    private void OnNewPlatformerTemplateClick(object sender, RoutedEventArgs e) { ViewModel.LoadTemplatePlatformer(); ViewportPanel.Redraw(); }
    private void OnNewDungeonTemplateClick(object sender, RoutedEventArgs e) { ViewModel.LoadTemplateDungeon(); ViewportPanel.Redraw(); }

    private void OnOpenSceneClick(object sender, RoutedEventArgs e)
    {
        var dlg = new OpenFileDialog { Filter = "Scene Files (*.scene)|*.scene", InitialDirectory = System.IO.Path.Combine(ViewModel.WorkspaceRoot, "data", "scenes") };
        if (dlg.ShowDialog() == true) { ViewModel.LoadSceneFromDisk(dlg.FileName); ViewportPanel.Redraw(); }
    }

    private void OnSaveSceneClick(object sender, RoutedEventArgs e) => ViewModel.SaveCurrentScene();
    private void OnUndoClick(object sender, RoutedEventArgs e) { ViewModel.Undo(); ViewportPanel.Redraw(); }
    private void OnRedoClick(object sender, RoutedEventArgs e) { ViewModel.Redo(); ViewportPanel.Redraw(); }
    private void OnDuplicateClick(object sender, RoutedEventArgs e) { ViewModel.DuplicateSelectedEntity(); ViewportPanel.Redraw(); }
    private void OnDeleteClick(object sender, RoutedEventArgs e) { ViewModel.DeleteSelectedEntity(); ViewportPanel.Redraw(); }
    private void OnFocusClick(object sender, RoutedEventArgs e) { ViewModel.FocusCameraOnSelected(); ViewportPanel.Redraw(); }
    private void OnResetCamClick(object sender, RoutedEventArgs e) { ViewModel.ResetCamera(); ViewportPanel.Redraw(); }

    private void OnCreateEmptyClick(object sender, RoutedEventArgs e) { ViewModel.CreateNewEntity("EmptyObject"); ViewportPanel.Redraw(); }
    private void OnCreateSpriteClick(object sender, RoutedEventArgs e) { ViewModel.SpawnFromDrop("SpriteRenderer", 0, 0); ViewportPanel.Redraw(); }
    private void OnCreateLightClick(object sender, RoutedEventArgs e) { ViewModel.SpawnFromDrop("Light", 0, 80); ViewportPanel.Redraw(); }
    private void OnCreateCameraClick(object sender, RoutedEventArgs e) { ViewModel.SpawnFromDrop("Camera", 0, 0); ViewportPanel.Redraw(); }
    private void OnCreatePhysicsBodyClick(object sender, RoutedEventArgs e) { ViewModel.SpawnFromDrop("PhysicsBody", 0, 0); ViewportPanel.Redraw(); }

    private void OnLayoutDefaultClick(object sender, RoutedEventArgs e)
    {
        RowMain.Height = new GridLength(3, GridUnitType.Star);
        RowBottom.Height = new GridLength(1.5, GridUnitType.Star);
        ColHierarchy.Width = new GridLength(256);
        ColInspector.Width = new GridLength(288);
    }

    private void OnLayoutWideClick(object sender, RoutedEventArgs e)
    {
        RowMain.Height = new GridLength(4, GridUnitType.Star);
        RowBottom.Height = new GridLength(1, GridUnitType.Star);
        ColHierarchy.Width = new GridLength(200);
        ColInspector.Width = new GridLength(240);
    }

    private void OnLayoutTallClick(object sender, RoutedEventArgs e)
    {
        RowMain.Height = new GridLength(2, GridUnitType.Star);
        RowBottom.Height = new GridLength(2, GridUnitType.Star);
        ColHierarchy.Width = new GridLength(320);
        ColInspector.Width = new GridLength(320);
    }

    private void OnAboutClick(object sender, RoutedEventArgs e)
    {
        MessageBox.Show("Aether Engine Studio v2.0\n\nHigh-Performance 2D/3D Engine with Pure C17 Core, SDL3 Hardware RHI, and WPF Visual Editor.\n\nAuthor: Syrox Engine Team",
            "About Aether Engine Studio", MessageBoxButton.OK, MessageBoxImage.Information);
    }

    private void SelectBottomTab(int tabIndex)
    {
        Button[] tabs = [BtnTabProject, BtnTabConsole, BtnTabTilemap, BtnTabGraph, BtnTabAnimator, BtnTabMixer, BtnTabTimeline, BtnTabProfiler, BtnTabHistory];
        UIElement[] panels = [AssetsPanel, ConsolePanel, TilePalettePanel, NodeGraphPanel, AnimatorPanel, AudioMixerPanel, TimelinePanel, ProfilerPanel, UndoHistoryPanel];

        for (int i = 0; i < tabs.Length; i++)
        {
            bool active = (i == tabIndex);
            tabs[i].Background = active ? new SolidColorBrush(Color.FromRgb(40, 40, 40)) : Brushes.Transparent;
            tabs[i].BorderThickness = active ? new Thickness(0, 2, 0, 0) : new Thickness(0);
            tabs[i].Foreground = active ? Brushes.White : new SolidColorBrush(Color.FromRgb(160, 160, 160));
            panels[i].Visibility = active ? Visibility.Visible : Visibility.Collapsed;
        }
    }

    private void OnTabProjectClick(object sender, RoutedEventArgs e) => SelectBottomTab(0);
    private void OnTabConsoleClick(object sender, RoutedEventArgs e) => SelectBottomTab(1);
    private void OnTabTilemapClick(object sender, RoutedEventArgs e) => SelectBottomTab(2);
    private void OnTabGraphClick(object sender, RoutedEventArgs e) => SelectBottomTab(3);
    private void OnTabAnimatorClick(object sender, RoutedEventArgs e) => SelectBottomTab(4);
    private void OnTabMixerClick(object sender, RoutedEventArgs e) => SelectBottomTab(5);
    private void OnTabTimelineClick(object sender, RoutedEventArgs e) => SelectBottomTab(6);
    private void OnTabProfilerClick(object sender, RoutedEventArgs e) => SelectBottomTab(7);
    private void OnTabHistoryClick(object sender, RoutedEventArgs e) => SelectBottomTab(8);

    private void OnImportAssetClick(object sender, RoutedEventArgs e) => AssetsPanel.ImportAssetWithDialog();
    private void OnRefreshAssetsClick(object sender, RoutedEventArgs e) => ViewModel.RefreshAssets();
    private void OnExitClick(object sender, RoutedEventArgs e) => Close();
}
