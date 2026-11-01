using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Threading;
using GameEngine.Editor.ViewModels;
using GameEngine.Editor.Views;
using Microsoft.Win32;

namespace GameEngine.Editor;

public partial class MainWindow : Window
{
    public MainViewModel ViewModel { get; } = new();
    private readonly DispatcherTimer _statusTimer;
    private bool _isFullscreenViewport, _suppressSceneComboChange;
    private WindowState _prevWindowState = WindowState.Normal;

    public MainWindow()
    {
        InitializeComponent();
        DataContext = ViewModel;
        BindPluginMenuItems();
        RefreshSceneSwitcher();

        _statusTimer = new DispatcherTimer { Interval = TimeSpan.FromSeconds(1.5) };
        _statusTimer.Tick += (_, _) => UpdateTitleAndSaveBadge();
        _statusTimer.Start();

        ViewModel.PropertyChanged += (_, e) =>
        {
            if (e.PropertyName == nameof(ViewModel.SelectedEntity))
            {
                InspectorPanel.OnEntityChanged(); ViewportPanel.Redraw(); TimelinePanel.RedrawTimeline();
                AnimatorPanel.SyncFromEntity(ViewModel.SelectedEntity); NodeGraphPanel.SyncFromEntity(ViewModel.SelectedEntity); AiStatePanel.SyncFromEntity(ViewModel.SelectedEntity);
                StatusSelectionText.Text = ViewModel.SelectedEntity != null ? $"Selected: {ViewModel.SelectedEntity.Name}" : "Selected: None";
            }
            else if (e.PropertyName is nameof(ViewModel.CameraX) or nameof(ViewModel.CameraY) or nameof(ViewModel.CameraZoom))
                StatusCameraText.Text = $"Cam: ({ViewModel.CameraX:F1}, {ViewModel.CameraY:F1}) | {ViewModel.CameraZoom:F1}x";
            else if (e.PropertyName is nameof(ViewModel.ActiveScene) or nameof(ViewModel.LastSavedTimeText))
            {
                HierarchyPanel.RefreshTree(); InspectorPanel.OnEntityChanged(); ViewportPanel.Redraw();
                TimelinePanel.RedrawTimeline(); RefreshSceneSwitcher(); UpdateTitleAndSaveBadge();
            }
            else if (e.PropertyName == nameof(ViewModel.ActiveTool)) UpdateToolButtons(ViewModel.ActiveTool);
            else if (e.PropertyName == nameof(ViewModel.IsPlayingInEditor))
            {
                ViewportPanel.SetTab(!ViewModel.IsPlayingInEditor);
                BtnPlay.Background = ViewModel.IsPlayingInEditor ? new SolidColorBrush(Color.FromRgb(37, 99, 235)) : Brushes.Transparent;
                if (BtnPlay.Content is System.Windows.Shapes.Path playPath) playPath.Fill = ViewModel.IsPlayingInEditor ? Brushes.White : new SolidColorBrush(Color.FromRgb(204, 204, 204));
                if (BtnPause.Content is System.Windows.Shapes.Path pausePath) pausePath.Fill = ViewModel.IsPlayingInEditor ? new SolidColorBrush(Color.FromRgb(204, 204, 204)) : new SolidColorBrush(Color.FromRgb(136, 136, 136));
                if (BtnStop.Content is System.Windows.Shapes.Path stopPath) stopPath.Fill = ViewModel.IsPlayingInEditor ? new SolidColorBrush(Color.FromRgb(239, 68, 68)) : new SolidColorBrush(Color.FromRgb(136, 136, 136));
                BtnPlay.ToolTip = ViewModel.IsPlayingInEditor ? "Simulating in Viewport (Click to Stop)" : "Play (Ctrl+P)";
            }
            else if (e.PropertyName == nameof(ViewModel.IsGameRunning))
                BtnPlay.Background = ViewModel.IsGameRunning ? new SolidColorBrush(Color.FromRgb(37, 99, 235)) : Brushes.Transparent;
            else if (e.PropertyName == nameof(ViewModel.IsBuilding))
                BuildOverlay.Visibility = ViewModel.IsBuilding ? Visibility.Visible : Visibility.Collapsed;
            else if (e.PropertyName == nameof(ViewModel.BuildStatus))
                TxtBuildOverlayStatus.Text = TxtBuildOverlayLog.Text = ViewModel.BuildStatus;
        };

        var hotReload = new Services.ScriptHotReloadService();
        hotReload.Start(Path.Combine(ViewModel.WorkspaceRoot, "data", "scripts"));
        hotReload.ScriptModified += p => Dispatcher.Invoke(() => { Services.HostSyncService.SyncFullScene(ViewModel.Host, ViewModel.ActiveScene); ViewModel.AddLog($"[HOT-RELOAD] Script modified & synced: {Path.GetFileName(p)}."); });
        PreviewKeyDown += OnWindowPreviewKeyDown; PreviewKeyUp += OnWindowPreviewKeyUp;
        UpdateTitleAndSaveBadge();
    }

    public void ToggleFullscreenViewport()
    {
        _isFullscreenViewport = !_isFullscreenViewport;
        if (_isFullscreenViewport)
        {
            _prevWindowState = WindowState; WindowStyle = WindowStyle.None; WindowState = WindowState.Maximized;
            TopMenuBorder.Visibility = TopToolbarBorder.Visibility = StatusBarBorder.Visibility = Visibility.Collapsed;
            HierarchyPanel.Visibility = InspectorPanel.Visibility = BottomPanelBorder.Visibility = Visibility.Collapsed;
            SplitLeft.Visibility = SplitRight.Visibility = SplitBottom.Visibility = Visibility.Collapsed;
            RowTopMenu.Height = RowTopToolbar.Height = RowStatusBar.Height = RowSplitBottom.Height = RowBottom.Height = new GridLength(0);
            ColHierarchy.MinWidth = ColInspector.MinWidth = 0; ColHierarchy.Width = ColSplitLeft.Width = ColInspector.Width = ColSplitRight.Width = new GridLength(0);
            ViewportPanel.BtnFullscreen.Content = "🗗 Exit Fullscreen (F11/Esc)";
            ViewModel.AddLog("[VIEWPORT] Entered Fullscreen Game / Viewport mode (Press F11 or Esc to exit).");
        }
        else
        {
            WindowStyle = WindowStyle.SingleBorderWindow; WindowState = _prevWindowState;
            TopMenuBorder.Visibility = TopToolbarBorder.Visibility = StatusBarBorder.Visibility = Visibility.Visible;
            HierarchyPanel.Visibility = InspectorPanel.Visibility = BottomPanelBorder.Visibility = Visibility.Visible;
            SplitLeft.Visibility = SplitRight.Visibility = SplitBottom.Visibility = Visibility.Visible;
            RowTopMenu.Height = new GridLength(26); RowTopToolbar.Height = new GridLength(40); RowStatusBar.Height = new GridLength(22);
            RowSplitBottom.Height = new GridLength(4); ColSplitLeft.Width = ColSplitRight.Width = new GridLength(4);
            ColHierarchy.MinWidth = 200; ColInspector.MinWidth = 240;
            OnLayoutDefaultClick(this, new RoutedEventArgs());
            ViewportPanel.BtnFullscreen.Content = "⛶ Fullscreen (F11)";
            ViewModel.AddLog("[VIEWPORT] Exited Fullscreen mode.");
        }
        Dispatcher.BeginInvoke(() => ViewportPanel.Redraw(), DispatcherPriority.Loaded);
    }

    public void RefreshSceneSwitcher()
    {
        if (ComboSceneSwitcher == null) return;
        _suppressSceneComboChange = true;
        ComboSceneSwitcher.Items.Clear();
        string scenesDir = Path.Combine(ViewModel.WorkspaceRoot, "data", "scenes");
        if (Directory.Exists(scenesDir))
            foreach (string f in Directory.GetFiles(scenesDir, "*.scene").OrderBy(Path.GetFileName))
                ComboSceneSwitcher.Items.Add($"📄 {Path.GetFileName(f)}");
        ComboSceneSwitcher.Items.Add("🎯 [Template] 3D FPS Shooter & Polygon");
        ComboSceneSwitcher.Items.Add("🍄 [Template] Super Mario World 1-1");
        ComboSceneSwitcher.Items.Add("🏃 [Template] 2D Platformer Deluxe");
        ComboSceneSwitcher.Items.Add("⚔ [Template] Multi-Room RPG Dungeon");
        string activeFile = !string.IsNullOrEmpty(ViewModel.ActiveScene.FilePath) ? $"📄 {Path.GetFileName(ViewModel.ActiveScene.FilePath)}" : "";
        int idx = !string.IsNullOrEmpty(activeFile) ? ComboSceneSwitcher.Items.IndexOf(activeFile) : -1;
        ComboSceneSwitcher.SelectedIndex = idx >= 0 ? idx : 0;
        _suppressSceneComboChange = false;
    }

    private void OnSceneSwitcherChanged(object sender, SelectionChangedEventArgs e)
    {
        if (_suppressSceneComboChange || ComboSceneSwitcher.SelectedItem is not string item) return;
        if (item.StartsWith("📄 "))
        {
            string fullPath = Path.Combine(ViewModel.WorkspaceRoot, "data", "scenes", item[2..].Trim());
            if (File.Exists(fullPath)) ViewModel.LoadSceneFromDisk(fullPath);
        }
        else if (item.Contains("3D FPS")) ViewModel.LoadTemplateFpsShooter();
        else if (item.Contains("Mario")) ViewModel.LoadTemplateMarioPlatformer();
        else if (item.Contains("Platformer")) ViewModel.LoadTemplatePlatformer();
        else if (item.Contains("Dungeon")) ViewModel.LoadTemplateDungeon();
        ViewportPanel.RefreshActiveTabOnSceneChange(); UpdateTitleAndSaveBadge();
    }

    private void BindPluginMenuItems()
    {
        MenuPlugins.Items.Clear();
        foreach (var item in ViewModel.Plugins.CustomMenuItems)
        {
            var mi = new MenuItem { Header = item.MenuPath };
            mi.Click += (_, _) => { item.Action(); ViewportPanel.Redraw(); HierarchyPanel.RefreshTree(); UpdateTitleAndSaveBadge(); };
            MenuPlugins.Items.Add(mi);
        }
        var toggleSim = new MenuItem { Header = "Toggle Native C17 / Canvas Simulation" };
        toggleSim.Click += (_, _) => ViewportPanel.ToggleCanvasSimMode(); MenuPlugins.Items.Add(toggleSim);
    }

    private void UpdateTitleAndSaveBadge()
    {
        bool dirty = ViewModel.ActiveScene.IsDirty;
        string projName = ViewModel.CurrentManifest?.ProjectName ?? Path.GetFileName(ViewModel.WorkspaceRoot), star = dirty ? " *" : "";
        Title = $"Aether Engine Studio — {projName} [{ViewModel.ActiveScene.Name}{star}]";
        StatusSceneText.Text = $"Scene: {ViewModel.ActiveScene.Name}{star} ({ViewModel.ActiveScene.GameModule})";
        StatusSaveText.Text = dirty ? "● Unsaved Changes (Ctrl+S)" : $"✔ {ViewModel.LastSavedTimeText}";
        StatusSaveText.Foreground = dirty ? new SolidColorBrush(Color.FromRgb(251, 191, 36)) : new SolidColorBrush(Color.FromRgb(52, 211, 153));
        TxtBtnSaveScene.Text = dirty ? "💾 Save Scene *" : "💾 Save Scene";
        BtnSaveScene.Background = dirty ? new SolidColorBrush(Color.FromRgb(180, 83, 9)) : new SolidColorBrush(Color.FromRgb(6, 95, 70));
        BtnSaveScene.BorderBrush = dirty ? new SolidColorBrush(Color.FromRgb(245, 158, 11)) : new SolidColorBrush(Color.FromRgb(16, 185, 129));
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
    private void OnFullscreenViewportClick(object sender, RoutedEventArgs e) => ToggleFullscreenViewport();
    private void OnSpriteSlicerClick(object sender, RoutedEventArgs e) => new SpriteSlicerDialog(ViewModel.WorkspaceRoot) { Owner = this }.ShowDialog();
    private void OnLocalizationClick(object sender, RoutedEventArgs e) => new LocalizationEditorDialog(ViewModel.WorkspaceRoot) { Owner = this }.ShowDialog();

    private void OnWindowPreviewKeyDown(object sender, KeyEventArgs e)
    {
        Key key = e.Key == Key.System ? e.SystemKey : e.Key;
        ModifierKeys mods = Keyboard.Modifiers;
        if (key == Key.F11 || (key == Key.Escape && _isFullscreenViewport)) { ToggleFullscreenViewport(); e.Handled = true; return; }
        if (key == Key.F5 && mods == ModifierKeys.None) { ViewModel.TogglePlayGame(); e.Handled = true; return; }
        if (key == Key.F5 && mods == ModifierKeys.Shift) { if (ViewModel.IsPlayingInEditor || ViewModel.IsGameRunning) ViewModel.TogglePlayGame(); e.Handled = true; return; }
        if (key == Key.F5 && mods == ModifierKeys.Control) { _ = ViewModel.BuildGameAsync(); e.Handled = true; return; }
        if (key == Key.F6) { ViewModel.LaunchStandaloneGame(); e.Handled = true; return; }
        if (mods == ModifierKeys.Control && key == Key.P) { ViewModel.TogglePlayGame(); e.Handled = true; return; }
        if (mods == ModifierKeys.Control && key == Key.K) { OpenCommandPalette(); e.Handled = true; return; }
        if (ViewModel.IsPlayingInEditor && (mods is ModifierKeys.None or ModifierKeys.Shift || key is Key.LeftCtrl or Key.RightCtrl) && ViewportPanel.HandleGameKeyDown(e)) return;
        if (Keyboard.FocusedElement is TextBox) return;

        if (mods == (ModifierKeys.Control | ModifierKeys.Shift) && key == Key.N) { OnNewProjectClick(this, new RoutedEventArgs()); e.Handled = true; }
        else if (mods == (ModifierKeys.Control | ModifierKeys.Shift) && key == Key.O) { OnOpenProjectClick(this, new RoutedEventArgs()); e.Handled = true; }
        else if (mods == (ModifierKeys.Control | ModifierKeys.Shift) && key == Key.S) { OnSaveSceneAsClick(this, new RoutedEventArgs()); e.Handled = true; }
        else if (mods == (ModifierKeys.Control | ModifierKeys.Alt) && key == Key.S) { OnSaveProjectClick(this, new RoutedEventArgs()); e.Handled = true; }
        else if (mods == ModifierKeys.Control && key == Key.N) { OnNewSceneClick(this, new RoutedEventArgs()); e.Handled = true; }
        else if (mods == ModifierKeys.Control && key == Key.O) { OnOpenSceneClick(this, new RoutedEventArgs()); e.Handled = true; }
        else if (mods == ModifierKeys.Control && key == Key.Z) { ViewModel.Undo(); ViewportPanel.Redraw(); e.Handled = true; }
        else if (mods == ModifierKeys.Control && key == Key.Y) { ViewModel.Redo(); ViewportPanel.Redraw(); e.Handled = true; }
        else if (mods == ModifierKeys.Control && key == Key.S) { OnSaveSceneClick(this, new RoutedEventArgs()); e.Handled = true; }
        else if (mods == ModifierKeys.Control && key == Key.B) { _ = ViewModel.BuildGameAsync(); e.Handled = true; }
        else if (mods == ModifierKeys.Control && key == Key.D) { ViewModel.DuplicateSelectedEntity(); ViewportPanel.Redraw(); e.Handled = true; }
        else ViewportPanel.HandleSceneShortcut(e);
    }

    private void OnWindowPreviewKeyUp(object sender, KeyEventArgs e) { if (ViewModel.IsPlayingInEditor) ViewportPanel.HandleGameKeyUp(e); }
    private void OnPlayClick(object sender, RoutedEventArgs e) => ViewModel.TogglePlayGame();
    private void OnRunStandaloneClick(object sender, RoutedEventArgs e) => ViewModel.LaunchStandaloneGame();
    private void OnPauseClick(object sender, RoutedEventArgs e) { ViewportPanel.TogglePauseSimulation(); ViewModel.AddLog("[SIMULATION] Simulation paused/resumed."); }
    private void OnStopClick(object sender, RoutedEventArgs e) { if (ViewModel.IsPlayingInEditor || ViewModel.IsGameRunning) ViewModel.TogglePlayGame(); }
    private void OnStepFrameClick(object sender, RoutedEventArgs e) { ViewportPanel.StepSimulationFrame(); ViewModel.StepGame(); ViewModel.AddLog("[SIMULATION] Stepped 1 frame."); }
    private void OnToggleCoordSpaceClick(object sender, RoutedEventArgs e) { ViewModel.IsLocalCoordSpace = !ViewModel.IsLocalCoordSpace; TxtCoordSpace.Text = ViewModel.IsLocalCoordSpace ? "Pivot (Local)" : "Center (Global)"; ViewportPanel.Redraw(); }
    private void OnLayerChanged(object sender, SelectionChangedEventArgs e) { if (ComboLayers?.SelectedItem is ComboBoxItem item && ViewModel != null) { ViewModel.ActiveLayerFilter = item.Content?.ToString() ?? "Layers: All"; ViewportPanel?.Redraw(); } }
    private void OnAssetZoomChanged(object sender, RoutedPropertyChangedEventArgs<double> e) => AssetsPanel?.SetCardZoom(e.NewValue);
    public void OnBuildClick(object sender, RoutedEventArgs e) => _ = ViewModel.BuildGameAsync();
    private void OnBuildSettingsClick(object sender, RoutedEventArgs e) { ViewModel.SaveCurrentScene(); Services.SceneSerializer.SaveScene(ViewModel.ActiveScene, Path.Combine(ViewModel.WorkspaceRoot, "data", "scenes", "main.scene")); var dlg = new BuildSettingsDialog(ViewModel.WorkspaceRoot) { Owner = this }; dlg.ShowDialog(); }
    private void OnNewProjectClick(object sender, RoutedEventArgs e) { var dlg = new NewProjectDialog(ViewModel.WorkspaceRoot) { Owner = this }; if (dlg.ShowDialog() == true && !string.IsNullOrEmpty(dlg.CreatedProjectPath)) { ViewModel.OpenProject(dlg.CreatedProjectPath); RefreshSceneSwitcher(); ViewportPanel.RefreshActiveTabOnSceneChange(); UpdateTitleAndSaveBadge(); } }
    private void OnOpenProjectClick(object sender, RoutedEventArgs e) { var dlg = new OpenFileDialog { Title = "Proje Manifestini Seçin", Filter = "Project Manifest (*.manifest)|*.manifest", InitialDirectory = ViewModel.WorkspaceRoot }; if (dlg.ShowDialog() == true && Path.GetDirectoryName(dlg.FileName) is { } dir) { ViewModel.OpenProject(dir); RefreshSceneSwitcher(); ViewportPanel.RefreshActiveTabOnSceneChange(); UpdateTitleAndSaveBadge(); } }
    private void OnCloseProjectClick(object sender, RoutedEventArgs e) { ViewModel.CloseProject(); RefreshSceneSwitcher(); ViewportPanel.RefreshActiveTabOnSceneChange(); UpdateTitleAndSaveBadge(); }
    public void OnNewSceneClick(object sender, RoutedEventArgs e) { ViewModel.Is3DMode = false; ViewModel.ActiveScene = Models.Scene.CreateDefault2D(); ViewModel.SelectedEntity = null; ViewModel.History.Clear(); ViewportPanel.RefreshActiveTabOnSceneChange(); UpdateTitleAndSaveBadge(); }
    private void OnNewPlatformerTemplateClick(object sender, RoutedEventArgs e) { ViewModel.LoadTemplatePlatformer(); ViewportPanel.RefreshActiveTabOnSceneChange(); UpdateTitleAndSaveBadge(); }
    private void OnNewMarioPlatformerClick(object sender, RoutedEventArgs e) { ViewModel.LoadTemplateMarioPlatformer(); ViewportPanel.RefreshActiveTabOnSceneChange(); UpdateTitleAndSaveBadge(); }
    private void OnNewDungeonTemplateClick(object sender, RoutedEventArgs e) { ViewModel.LoadTemplateDungeon(); ViewportPanel.RefreshActiveTabOnSceneChange(); UpdateTitleAndSaveBadge(); }
    private void OnNewFpsShooterTemplateClick(object sender, RoutedEventArgs e) { ViewModel.LoadTemplateFpsShooter(); ViewportPanel.RefreshActiveTabOnSceneChange(); UpdateTitleAndSaveBadge(); }
    private void OnOpenSceneClick(object sender, RoutedEventArgs e) { var dlg = new OpenFileDialog { Filter = "Scene Files (*.scene)|*.scene", InitialDirectory = Path.Combine(ViewModel.WorkspaceRoot, "data", "scenes") }; if (dlg.ShowDialog() == true) { ViewModel.LoadSceneFromDisk(dlg.FileName); ViewportPanel.RefreshActiveTabOnSceneChange(); UpdateTitleAndSaveBadge(); } }
    public void OnSaveSceneClick(object sender, RoutedEventArgs e) { ViewModel.SaveCurrentScene(); RefreshSceneSwitcher(); UpdateTitleAndSaveBadge(); }
    public void OnSaveSceneAsClick(object sender, RoutedEventArgs e) { string initDir = Path.Combine(ViewModel.WorkspaceRoot, "data", "scenes"); Directory.CreateDirectory(initDir); var dlg = new SaveFileDialog { Title = "Sahneyi Farklı Kaydet", Filter = "Scene Files (*.scene)|*.scene", InitialDirectory = initDir, FileName = $"{ViewModel.ActiveScene.Name}.scene" }; if (dlg.ShowDialog() == true) { ViewModel.SaveSceneAs(dlg.FileName); RefreshSceneSwitcher(); UpdateTitleAndSaveBadge(); } }
    public void OnSaveProjectClick(object sender, RoutedEventArgs e) { ViewModel.SaveProjectAndAll(); RefreshSceneSwitcher(); UpdateTitleAndSaveBadge(); }
    private void OnUndoClick(object sender, RoutedEventArgs e) { ViewModel.Undo(); ViewportPanel.Redraw(); UpdateTitleAndSaveBadge(); }
    private void OnRedoClick(object sender, RoutedEventArgs e) { ViewModel.Redo(); ViewportPanel.Redraw(); UpdateTitleAndSaveBadge(); }
    private void OnDuplicateClick(object sender, RoutedEventArgs e) { ViewModel.DuplicateSelectedEntity(); ViewportPanel.Redraw(); UpdateTitleAndSaveBadge(); }
    private void OnDeleteClick(object sender, RoutedEventArgs e) { ViewModel.DeleteSelectedEntity(); ViewportPanel.Redraw(); UpdateTitleAndSaveBadge(); }
    private void OnFocusClick(object sender, RoutedEventArgs e) { ViewModel.FocusCameraOnSelected(); ViewportPanel.Redraw(); }
    private void OnResetCamClick(object sender, RoutedEventArgs e) { ViewModel.ResetCamera(); ViewportPanel.Redraw(); }
    private void OnCreateEmptyClick(object sender, RoutedEventArgs e) { ViewModel.CreateNewEntity("EmptyObject"); ViewportPanel.Redraw(); }
    private void OnCreateSpriteClick(object sender, RoutedEventArgs e) { ViewModel.SpawnFromDrop("SpriteRenderer", 0, 0); ViewportPanel.Redraw(); }
    private void OnCreateLightClick(object sender, RoutedEventArgs e) { ViewModel.SpawnFromDrop("Light", 0, 80); ViewportPanel.Redraw(); }
    private void OnCreateCameraClick(object sender, RoutedEventArgs e) { ViewModel.SpawnFromDrop("Camera", 0, 0); ViewportPanel.Redraw(); }
    private void OnCreatePhysicsBodyClick(object sender, RoutedEventArgs e) { ViewModel.SpawnFromDrop("PhysicsBody", 0, 0); ViewportPanel.Redraw(); }

    private void AddComponentToSelected<T>(Func<T> factory) where T : Models.Component
    {
        if (ViewModel.SelectedEntity == null) { StudioDialog.ShowInfo(this, "Bileşen Ekleme", "Lütfen önce Hiyerarşiden veya Sahneden bir nesne seçin."); return; }
        if (!ViewModel.SelectedEntity.HasComponent<T>()) { ViewModel.SelectedEntity.Components.Add(factory()); ViewModel.ActiveScene.IsDirty = true; InspectorPanel.OnEntityChanged(); ViewportPanel.Redraw(); UpdateTitleAndSaveBadge(); ViewModel.AddLog($"[COMPONENT] Added {typeof(T).Name} to '{ViewModel.SelectedEntity.Name}'."); }
    }
    private void OnAddComponentSpriteClick(object sender, RoutedEventArgs e) => AddComponentToSelected(() => new Models.SpriteRendererComponent());
    private void OnAddComponentColliderClick(object sender, RoutedEventArgs e) => AddComponentToSelected(() => new Models.ColliderComponent());
    private void OnAddComponentRigidbodyClick(object sender, RoutedEventArgs e) => AddComponentToSelected(() => new Models.RigidbodyComponent());
    private void OnAddComponentLightClick(object sender, RoutedEventArgs e) => AddComponentToSelected(() => new Models.LightComponent());
    private void OnAddComponentCameraClick(object sender, RoutedEventArgs e) => AddComponentToSelected(() => new Models.CameraComponent());
    private void OnAddComponentAudioClick(object sender, RoutedEventArgs e) => AddComponentToSelected(() => new Models.AudioSourceComponent());
    private void OnAddComponentScriptClick(object sender, RoutedEventArgs e) => AddComponentToSelected(() => new Models.ScriptComponent());
    private void OnAddComponentParticleClick(object sender, RoutedEventArgs e) => AddComponentToSelected(() => new Models.ParticleComponent());
    private void OnAddComponentTilemapClick(object sender, RoutedEventArgs e) => AddComponentToSelected(() => new Models.TilemapComponent());
    private void OnLayoutDefaultClick(object sender, RoutedEventArgs e) { if (RowMain == null) return; RowMain.Height = new GridLength(3, GridUnitType.Star); RowBottom.Height = new GridLength(1.5, GridUnitType.Star); ColHierarchy.Width = new GridLength(256); ColInspector.Width = new GridLength(288); }
    private void OnLayoutWideClick(object sender, RoutedEventArgs e) { if (RowMain == null) return; RowMain.Height = new GridLength(4, GridUnitType.Star); RowBottom.Height = new GridLength(1, GridUnitType.Star); ColHierarchy.Width = new GridLength(200); ColInspector.Width = new GridLength(240); }
    private void OnLayoutTallClick(object sender, RoutedEventArgs e) { if (RowMain == null) return; RowMain.Height = new GridLength(2, GridUnitType.Star); RowBottom.Height = new GridLength(2, GridUnitType.Star); ColHierarchy.Width = new GridLength(320); ColInspector.Width = new GridLength(320); }
    private void OnLayoutChanged(object sender, SelectionChangedEventArgs e) { if (ComboLayout == null || RowMain == null) return; if (ComboLayout.SelectedIndex == 0) OnLayoutDefaultClick(sender, e); else if (ComboLayout.SelectedIndex == 1) OnLayoutWideClick(sender, e); else if (ComboLayout.SelectedIndex == 2) OnLayoutTallClick(sender, e); }
    private void OnAboutClick(object sender, RoutedEventArgs e) => StudioDialog.ShowInfo(this, "Hakkında", "Aether Engine Studio v2.0\nHigh-Performance C17 Engine with SDL3 Hardware RHI.\nAether Engine Team");

    private void SelectBottomTab(int tabIndex)
    {
        Button[] tabs = [BtnTabProject, BtnTabConsole, BtnTabTilemap, BtnTabGraph, BtnTabAnimator, BtnTabMixer, BtnTabTimeline, BtnTabProfiler, BtnTabHistory, BtnTabAiState];
        UIElement[] panels = [AssetsPanel, ConsolePanel, TilePalettePanel, NodeGraphPanel, AnimatorPanel, AudioMixerPanel, TimelinePanel, ProfilerPanel, UndoHistoryPanel, AiStatePanel];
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
    private void OnTabAiStateClick(object sender, RoutedEventArgs e) => SelectBottomTab(9);
    public void OnCommandPaletteClick(object sender, RoutedEventArgs e) => OpenCommandPalette();
    public void OpenCommandPalette() => new CommandPaletteDialog(ViewModel) { Owner = this }.ShowDialog();
    private void OnImportAssetClick(object sender, RoutedEventArgs e) => AssetsPanel.ImportAssetWithDialog();
    private void OnRefreshAssetsClick(object sender, RoutedEventArgs e) => ViewModel.RefreshAssets();
    private void OnExitClick(object sender, RoutedEventArgs e) => Close();
    protected override void OnClosing(System.ComponentModel.CancelEventArgs e)
    {
        if (ViewModel.ActiveScene.IsDirty)
        {
            var res = StudioDialog.ShowSavePrompt(this, ViewModel.ActiveScene.Name);
            if (res == StudioDialogResult.Ok) ViewModel.SaveCurrentScene();
            else if (res == StudioDialogResult.Cancel) { e.Cancel = true; return; }
        }
        base.OnClosing(e);
    }
}
