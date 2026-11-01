using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using GameEngine.Editor.Interop;
using GameEngine.Editor.Models;
using GameEngine.Editor.Services;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Views;

public partial class ViewportView : UserControl
{
    private enum DragMode { None, Pan, Orbit3D, MoveFree, MoveX, MoveY, RotateAngle, ScaleUniform, ScaleX, ScaleY, LassoBox }

    private Point _lastMousePos, _mouseDownPos;
    private DragMode _dragMode = DragMode.None;
    private float _dragStartX, _dragStartY, _dragStartRot;
    private double _rotateStartAngle;
    private bool _isGameTab, _forceCanvasSim, _hasLastMousePos;
    private Scene? _playModeSnapshot;
    private readonly GameSimulationRunner _gameRunner = new();
    private MainViewModel? ViewModel => DataContext as MainViewModel;
    private bool HasNativeHost => ViewModel?.Host != null;
    private bool IsDungeonScene => string.Equals(ViewModel?.ActiveScene.GameModule, "dungeon", StringComparison.OrdinalIgnoreCase) ||
        (ViewModel?.ActiveScene.Name.Contains("Dungeon", StringComparison.OrdinalIgnoreCase) ?? false);
    private bool UseNativeGameView => HasNativeHost && !_forceCanvasSim && IsDungeonScene;

    public ViewportView()
    {
        InitializeComponent();
        NativeViewport.FrameTicked += OnNativeFrameTicked;
        Loaded += (_, _) => { ViewportTabController.ApplyTabStyle(BtnSceneTab, BtnGameTab, !_isGameTab); if (ViewModel?.Host != null) { NativeViewport.Visibility = Visibility.Visible; NativeViewport.AttachHost(ViewModel.Host, _isGameTab ? HostViewKind.Game : HostViewKind.Scene); } Redraw(); };
        Unloaded += (_, _) => FpsMouseLook.Unlock(this);
        LostFocus += (_, _) => { if (_isGameTab && _gameRunner.Is3DScene) FpsMouseLook.Unlock(this); };
        SizeChanged += (_, _) => Redraw();
        MouseEnter += (_, e) => { _lastMousePos = e.GetPosition(this); _hasLastMousePos = true; };
        MouseDown += OnViewportMouseDown; MouseMove += OnViewportMouseMove; MouseUp += OnViewportMouseUp;
        MouseWheel += OnViewportMouseWheel; KeyDown += OnViewportKeyDown; KeyUp += OnViewportKeyUp; Drop += OnViewportDrop; DragOver += OnViewportDragOver;
    }

    public void ToggleCanvasSimMode() { _forceCanvasSim = !_forceCanvasSim; if (_isGameTab) { SetTab(true); SetTab(false); } }
    public void RefreshActiveTabOnSceneChange() { _playModeSnapshot = null; if (_isGameTab) { SetTab(true); SetTab(false); } else Redraw(); }
    private void OnNativeFrameTicked(float dt) { if (_isGameTab && UseNativeGameView && ViewModel?.Host is { IsPlaying: true } h) { HostSyncService.PullSceneStateFromHost(h, ViewModel.ActiveScene); BlueprintScriptRunner.ExecuteSceneStep("OnUpdate", ViewModel.ActiveScene, dt, ViewModel.WorkspaceRoot, h); } }
    public void TogglePauseSimulation() { if (!_isGameTab) return; if (UseNativeGameView) { if (ViewModel!.Host!.IsPlaying) ViewModel.Host.PausePlay(); else ViewModel.Host.StartPlay(); } else _gameRunner.TogglePause(); }
    public void StepSimulationFrame() { if (!_isGameTab) SetTab(false); if (UseNativeGameView) { ViewModel!.Host!.StepPlay(); HostSyncService.PullSceneStateFromHost(ViewModel.Host, ViewModel.ActiveScene); BlueprintScriptRunner.ExecuteSceneStep("OnUpdate", ViewModel.ActiveScene, 0.0166f, ViewModel.WorkspaceRoot, ViewModel.Host); NativeViewport.RenderFrame(); } else _gameRunner.StepOneFrame(); }

    public void Redraw()
    {
        if (ViewModel == null || ActualWidth <= 0 || ActualHeight <= 0 || _isGameTab) return;
        if (ViewModel.Host != null) { NativeViewport.Visibility = ViewModel.Is3DMode ? Visibility.Collapsed : Visibility.Visible; if (!ViewModel.Is3DMode) { NativeViewport.AttachHost(ViewModel.Host, HostViewKind.Scene); NativeViewport.SetCamera(ViewModel.CameraX, ViewModel.CameraY, ViewModel.CameraZoom); } }
        GridCanvas.Children.Clear(); BtnToggle2D3D.Content = ViewModel.Is3DMode ? "3D" : "2D";
        if (ViewModel.Is3DMode) { var camPos = Mesh3DRenderer.GetSceneCamera3DPosition(ViewModel.CameraX, ViewModel.CameraY, ViewModel.CameraZoom, ViewModel.CameraYaw, ViewModel.CameraPitch); Mesh3DRenderer.Render3DScene(EntitiesCanvas, ViewModel.ActiveScene, camPos, ViewModel.CameraYaw, ViewModel.CameraPitch, 60.0f, ActualWidth, ActualHeight, ViewModel.SelectedEntity, ViewModel.IsWireframe); }
        else { if (ViewModel.Host == null) ViewportRenderer.DrawGrid(GridCanvas, ViewModel, ActualWidth, ActualHeight); ViewportRenderer.DrawEntities(EntitiesCanvas, ViewModel, ActualWidth, ActualHeight); TilemapRenderer.DrawTilemaps(EntitiesCanvas, ViewModel, ActualWidth, ActualHeight); ParticleRenderer.DrawParticles(EntitiesCanvas, ViewModel, ActualWidth, ActualHeight); NavMeshRenderer.DrawNavMesh(EntitiesCanvas, ViewModel, ActualWidth, ActualHeight); }
        GizmoRenderer.RenderGizmo(GizmoCanvas, ViewModel, ActualWidth, ActualHeight);
        if (ViewModel.SelectedEntity?.HasComponent<CameraComponent>() == true) CameraPreviewRenderer.RenderCameraPipOverlay(GizmoCanvas, ViewModel.ActiveScene, ViewModel.SelectedEntity, ActualWidth, ActualHeight);
    }

    private void OnViewportMouseDown(object sender, MouseButtonEventArgs e)
    {
        Focus(); Keyboard.Focus(this); _lastMousePos = _mouseDownPos = e.GetPosition(this); _hasLastMousePos = true;
        if (_isGameTab)
        {
            if (!UseNativeGameView && _gameRunner.Is3DScene) FpsMouseLook.Lock(this); else CaptureMouse();
            if (UseNativeGameView && (e.ChangedButton == MouseButton.Left || e.ChangedButton == MouseButton.Right)) ViewModel!.Host!.SendScancode(e.ChangedButton == MouseButton.Left ? 41u : 5u, true);
            else if (!UseNativeGameView && (e.ChangedButton == MouseButton.Left || e.ChangedButton == MouseButton.Right)) _gameRunner.HandleAttack(e.ChangedButton == MouseButton.Right, _lastMousePos);
            return;
        }
        if (e.ChangedButton == MouseButton.Middle) { _dragMode = DragMode.Pan; CaptureMouse(); return; }
        if ((e.ChangedButton == MouseButton.Right || (e.ChangedButton == MouseButton.Left && Keyboard.IsKeyDown(Key.LeftAlt))) && ViewModel?.Is3DMode == true) { _dragMode = DragMode.Orbit3D; CaptureMouse(); return; }
        if (e.ChangedButton == MouseButton.Left) HandleLeftMouseDown(_lastMousePos);
    }

    private void HandleLeftMouseDown(Point mousePos)
    {
        if (ViewModel == null) return;
        if (ViewModel.ActiveTool == "Hand") { _dragMode = ViewModel.Is3DMode && !Keyboard.Modifiers.HasFlag(ModifierKeys.Shift) ? DragMode.Orbit3D : DragMode.Pan; CaptureMouse(); return; }
        double cx = ActualWidth / 2.0 - ViewModel.CameraX * ViewModel.CameraZoom, cy = ActualHeight / 2.0 + ViewModel.CameraY * ViewModel.CameraZoom;
        float wx = (float)((mousePos.X - cx) / ViewModel.CameraZoom), wy = (float)((cy - mousePos.Y) / ViewModel.CameraZoom);
        if (TryPaintTileAt(wx, wy) || (ViewModel.SelectedEntity != null && CheckGizmoHit(mousePos))) return;
        Entity? hit = ViewportPicker.FindEntityAt(EntitiesCanvas, ViewModel, mousePos, wx, wy);
        if (hit != null) { if (Keyboard.Modifiers.HasFlag(ModifierKeys.Control)) ViewModel.Selection.ToggleSelect(hit); else ViewModel.SelectedEntity = hit; StartEntityDrag(ViewModel.ActiveTool == "Rotate" ? DragMode.RotateAngle : (ViewModel.ActiveTool == "Scale" ? DragMode.ScaleUniform : DragMode.MoveFree)); }
        else if (ViewModel.Is3DMode) { _dragMode = Keyboard.Modifiers.HasFlag(ModifierKeys.Shift) ? DragMode.Pan : DragMode.Orbit3D; CaptureMouse(); return; }
        else { if (!Keyboard.Modifiers.HasFlag(ModifierKeys.Control)) ViewModel.Selection.Clear(); _dragMode = DragMode.LassoBox; CaptureMouse(); }
        Redraw();
    }

    private bool CheckGizmoHit(Point mousePos)
    {
        var ent = ViewModel!.SelectedEntity!;
        if (!GizmoRenderer.GetEntityScreenCenter(ViewModel, ent, ActualWidth, ActualHeight, out double ex, out double ey)) return false;
        string tool = ViewModel.ActiveTool;
        if (tool == "Rotate") { if (Math.Abs(Math.Sqrt(Math.Pow(mousePos.X - ex, 2) + Math.Pow(mousePos.Y - ey, 2)) - 46.0) >= 18.0) return false; StartEntityDrag(DragMode.RotateAngle); return true; }
        if (tool == "Scale")
        {
            if (Math.Abs(mousePos.X - (ex + 48)) < 12 && Math.Abs(mousePos.Y - ey) < 12) { StartEntityDrag(DragMode.ScaleX); return true; }
            if (Math.Abs(mousePos.X - ex) < 12 && Math.Abs(mousePos.Y - (ey - 48)) < 12) { StartEntityDrag(DragMode.ScaleY); return true; }
            if (Math.Abs(mousePos.X - ex) < 12 && Math.Abs(mousePos.Y - ey) < 12) { StartEntityDrag(DragMode.ScaleUniform); return true; }
            return false;
        }
        if (Math.Abs(mousePos.X - (ex + 48)) < 12 && Math.Abs(mousePos.Y - ey) < 12) { StartEntityDrag(DragMode.MoveX); return true; }
        if (Math.Abs(mousePos.X - ex) < 12 && Math.Abs(mousePos.Y - (ey - 48)) < 12) { StartEntityDrag(DragMode.MoveY); return true; }
        if (mousePos.X >= ex + 6 && mousePos.X <= ex + 20 && mousePos.Y >= ey - 20 && mousePos.Y <= ey - 6) { StartEntityDrag(DragMode.MoveFree); return true; }
        return false;
    }

    private void StartEntityDrag(DragMode mode)
    {
        if (ViewModel?.SelectedEntity is not { IsLocked: false } ent) return;
        _dragMode = mode; _dragStartX = ent.Transform.PositionX; _dragStartY = ent.Transform.PositionY;
        _dragStartRot = ViewModel.Is3DMode ? ent.Transform.RotationY : ent.Transform.RotationZ;
        GizmoRenderer.GetEntityScreenCenter(ViewModel, ent, ActualWidth, ActualHeight, out double ex, out double ey);
        _rotateStartAngle = Math.Atan2(_lastMousePos.Y - ey, _lastMousePos.X - ex) * (180.0 / Math.PI);
        CaptureMouse();
    }

    private bool TryPaintTileAt(float wx, float wy)
    {
        if (ViewModel == null || Application.Current?.MainWindow is not MainWindow mw || mw.TilePalettePanel.Visibility != Visibility.Visible) return false;
        var tmEnt = ViewModel.SelectedEntity?.HasComponent<TilemapComponent>() == true ? ViewModel.SelectedEntity : ViewModel.ActiveScene.RootEntities.FirstOrDefault(e => e.HasComponent<TilemapComponent>());
        if (tmEnt == null) { tmEnt = ViewModel.ActiveScene.CreateEntity("TilemapGrid"); tmEnt.Components.Add(new TilemapComponent()); }
        var tm = tmEnt.GetComponent<TilemapComponent>()!;
        int tx = (int)Math.Floor((wx - tmEnt.Transform.PositionX) / 32.0), ty = (int)Math.Floor((wy - tmEnt.Transform.PositionY) / 32.0);
        int tileId = mw.TilePalettePanel.IsEraseMode ? 0 : mw.TilePalettePanel.ActiveTileId;
        tm.SetTile(tx, ty, tileId); _ = AutoTilingService.GetTileVariantName(AutoTilingService.CalculateBitmask(tm, tx, ty, tileId));
        ViewModel.ActiveScene.IsDirty = true; Redraw(); return true;
    }

    private void OnViewportMouseMove(object sender, MouseEventArgs e)
    {
        if (_isGameTab && !UseNativeGameView && _gameRunner.Is3DScene && FpsMouseLook.IsLocked)
        {
            if (FpsMouseLook.GetMovement(this, out double mdx, out double mdy)) _gameRunner.HandleMouseMove(mdx, mdy, e.RightButton == MouseButtonState.Pressed);
            return;
        }
        Point cur = e.GetPosition(this);
        if (!_hasLastMousePos) { _lastMousePos = cur; _hasLastMousePos = true; }
        Point delta = new(Math.Clamp(cur.X - _lastMousePos.X, -80.0, 80.0), Math.Clamp(cur.Y - _lastMousePos.Y, -80.0, 80.0)); _lastMousePos = cur;
        if (_isGameTab) { if (!UseNativeGameView) _gameRunner.HandleMouseMove(cur, delta, ActualWidth, ActualHeight, e.RightButton == MouseButtonState.Pressed); return; }
        if (e.LeftButton == MouseButtonState.Pressed && _dragMode == DragMode.None && ViewModel != null)
        {
            double cx = ActualWidth / 2.0 - ViewModel.CameraX * ViewModel.CameraZoom, cy = ActualHeight / 2.0 + ViewModel.CameraY * ViewModel.CameraZoom;
            if (TryPaintTileAt((float)((cur.X - cx) / ViewModel.CameraZoom), (float)((cy - cur.Y) / ViewModel.CameraZoom))) return;
        }
        if (_dragMode == DragMode.Pan && ViewModel != null)
        {
            float panScale = ViewModel.Is3DMode ? (0.025f / Math.Clamp(ViewModel.CameraZoom, 0.25f, 4.0f)) : (float)(1.0 / ViewModel.CameraZoom);
            ViewModel.CameraX -= (float)delta.X * panScale; ViewModel.CameraY += (float)delta.Y * panScale; Redraw();
        }
        else if (_dragMode == DragMode.Orbit3D && ViewModel != null) { ViewModel.CameraYaw = (ViewModel.CameraYaw + (float)delta.X * 0.35f) % 360.0f; ViewModel.CameraPitch = Math.Clamp(ViewModel.CameraPitch + (float)delta.Y * 0.35f, -75.0f, 75.0f); Redraw(); }
        else if (_dragMode == DragMode.LassoBox) { GizmoRenderer.RenderGizmo(GizmoCanvas, ViewModel!, ActualWidth, ActualHeight); GizmoRenderer.DrawLasso(GizmoCanvas, _mouseDownPos, cur); }
        else if (ViewModel?.SelectedEntity != null && _dragMode != DragMode.None) ApplyTransformDrag(cur, delta);
    }

    private void ApplyTransformDrag(Point cur, Point delta)
    {
        var ent = ViewModel!.SelectedEntity!;
        if (ent.IsLocked) return;
        float scaleFactor = ViewModel.Is3DMode ? 0.04f : (float)(1.0 / ViewModel.CameraZoom);
        if (_dragMode is DragMode.MoveFree or DragMode.MoveX or DragMode.MoveY)
        {
            if (_dragMode is DragMode.MoveFree or DragMode.MoveX) ent.Transform.PositionX += (float)delta.X * scaleFactor;
            if (_dragMode is DragMode.MoveFree or DragMode.MoveY) ent.Transform.PositionY -= (float)delta.Y * scaleFactor;
            if (ViewModel.GridSnap > 0.0f && !ViewModel.Is3DMode)
            { ent.Transform.PositionX = MathF.Round(ent.Transform.PositionX / ViewModel.GridSnap) * ViewModel.GridSnap; ent.Transform.PositionY = MathF.Round(ent.Transform.PositionY / ViewModel.GridSnap) * ViewModel.GridSnap; }
        }
        else if (_dragMode == DragMode.RotateAngle)
        {
            GizmoRenderer.GetEntityScreenCenter(ViewModel, ent, ActualWidth, ActualHeight, out double ex, out double ey);
            float newRot = (float)(_dragStartRot - (Math.Atan2(cur.Y - ey, cur.X - ex) * (180.0 / Math.PI) - _rotateStartAngle));
            float snapped = Keyboard.Modifiers.HasFlag(ModifierKeys.Shift) ? MathF.Round(newRot / 15.0f) * 15.0f : newRot;
            ent.Transform.RotationZ = snapped; if (ViewModel.Is3DMode) ent.Transform.RotationY = snapped;
        }
        else if (_dragMode is DragMode.ScaleUniform or DragMode.ScaleX or DragMode.ScaleY)
        {
            if (_dragMode is DragMode.ScaleUniform or DragMode.ScaleX) ent.Transform.ScaleX = MathF.Max(0.1f, ent.Transform.ScaleX + (float)(delta.X / 40.0));
            if (_dragMode is DragMode.ScaleUniform or DragMode.ScaleY) ent.Transform.ScaleY = MathF.Max(0.1f, ent.Transform.ScaleY - (float)(delta.Y / 40.0));
            if (_dragMode == DragMode.ScaleUniform && ViewModel.Is3DMode) ent.Transform.ScaleZ = ent.Transform.ScaleX;
        }
        ViewModel.ActiveScene.IsDirty = true; HostSyncService.SyncTransformFast(ViewModel.Host, ent); ViewModel.LiveSync.SendTransform(ent); Redraw();
    }

    private void OnViewportMouseUp(object sender, MouseButtonEventArgs e)
    {
        if (_isGameTab) { if (e.LeftButton == MouseButtonState.Released && e.RightButton == MouseButtonState.Released && e.MiddleButton == MouseButtonState.Released) ReleaseMouseCapture(); if (UseNativeGameView && (e.ChangedButton == MouseButton.Left || e.ChangedButton == MouseButton.Right)) ViewModel!.Host!.SendScancode(e.ChangedButton == MouseButton.Left ? 41u : 5u, false); return; }
        if (e.ChangedButton == MouseButton.Right && Math.Abs(e.GetPosition(this).X - _mouseDownPos.X) < 4 && Math.Abs(e.GetPosition(this).Y - _mouseDownPos.Y) < 4) OpenContextMenu(e.GetPosition(this));
        if (_dragMode is DragMode.MoveFree or DragMode.MoveX or DragMode.MoveY && ViewModel?.SelectedEntity is { } ent &&
            (Math.Abs(ent.Transform.PositionX - _dragStartX) > 0.01f || Math.Abs(ent.Transform.PositionY - _dragStartY) > 0.01f))
            ViewModel.History.Execute(new MoveEntityCommand(ent, _dragStartX, _dragStartY, ent.Transform.PositionX, ent.Transform.PositionY));
        else if (_dragMode == DragMode.LassoBox && ViewModel != null)
        {
            double cx = ActualWidth / 2.0 - ViewModel.CameraX * ViewModel.CameraZoom, cy = ActualHeight / 2.0 + ViewModel.CameraY * ViewModel.CameraZoom;
            Point p1 = _mouseDownPos, p2 = e.GetPosition(this);
            ViewModel.Selection.SelectInWorldRect(ViewModel.ActiveScene, (float)((Math.Min(p1.X, p2.X) - cx) / ViewModel.CameraZoom), (float)((cy - Math.Max(p1.Y, p2.Y)) / ViewModel.CameraZoom), (float)((Math.Max(p1.X, p2.X) - cx) / ViewModel.CameraZoom), (float)((cy - Math.Min(p1.Y, p2.Y)) / ViewModel.CameraZoom), Keyboard.Modifiers.HasFlag(ModifierKeys.Control));
        }
        _dragMode = DragMode.None; ReleaseMouseCapture(); Redraw();
    }

    private void OpenContextMenu(Point mousePos) { if (ViewModel != null) ViewportContextMenu.Show(this, ViewModel, mousePos, ActualWidth, ActualHeight); }

    public static uint KeyToScancode(Key key) => key switch
    {
        Key.A => 1, Key.D => 4, Key.E => 5, Key.F => 6, Key.I => 9, Key.Q => 17, Key.R => 18, Key.S => 19, Key.U => 21, Key.W => 23, Key.D1 or Key.NumPad1 => 27, Key.D2 or Key.NumPad2 => 28, Key.D3 or Key.NumPad3 => 29, Key.D4 or Key.NumPad4 => 30, Key.D5 or Key.NumPad5 => 31, Key.Enter => 37, Key.Escape => 38, Key.Tab => 40, Key.Space => 41, Key.Right => 75, Key.Left => 76, Key.Down => 77, Key.Up => 78, Key.LeftShift => 80, Key.RightShift => 84, _ => 0

    };

    public bool HandleGameKeyDown(KeyEventArgs e)
    {
        if (!_isGameTab) return false;
        Key key = e.Key == Key.System ? e.SystemKey : e.Key;

        if (key == Key.Escape && FpsMouseLook.IsLocked) { FpsMouseLook.Unlock(this); e.Handled = true; return true; }
        if (UseNativeGameView) { uint code = KeyToScancode(key); if (code == 0) return false; ViewModel!.Host!.SendScancode(code, true); e.Handled = true; return true; }
        _gameRunner.HandleKeyDown(key); if (key == Key.Space && IsDungeonScene) _gameRunner.HandleAttack(false, new Point(0, 0)); e.Handled = true; return true;
    }

    public bool HandleGameKeyUp(KeyEventArgs e)
    {
        if (!_isGameTab) return false;
        Key key = e.Key == Key.System ? e.SystemKey : e.Key;

        if (UseNativeGameView) { uint c = KeyToScancode(key); if (c == 0) return false; ViewModel!.Host!.SendScancode(c, false); e.Handled = true; return true; }
        _gameRunner.HandleKeyUp(key); e.Handled = true; return true;
    }

    public bool HandleSceneShortcut(KeyEventArgs e)
    {
        if (_isGameTab || ViewModel == null || Keyboard.Modifiers != ModifierKeys.None) return false;
        if (e.Key is Key.Q or Key.W or Key.E or Key.R) { ViewModel.ActiveTool = e.Key switch { Key.Q => "Hand", Key.W => "Move", Key.E => "Rotate", _ => "Scale" }; Redraw(); e.Handled = true; return true; }
        if (e.Key is Key.Left or Key.Right or Key.Up or Key.Down)
        {
            float step = ViewModel.Is3DMode ? 0.8f : (24.0f / ViewModel.CameraZoom);
            if (e.Key == Key.Left) ViewModel.CameraX -= step; else if (e.Key == Key.Right) ViewModel.CameraX += step; else if (e.Key == Key.Up) ViewModel.CameraY += step; else ViewModel.CameraY -= step;
            Redraw(); e.Handled = true; return true;
        }
        if (e.Key == Key.F) { ViewModel.FocusCameraOnSelected(); Redraw(); e.Handled = true; return true; }
        if (e.Key == Key.H) { ViewModel.ResetCamera(); Redraw(); e.Handled = true; return true; }
        if (e.Key == Key.Delete) { ViewModel.DeleteSelectedEntity(); Redraw(); e.Handled = true; return true; }
        return false;
    }

    private void OnViewportKeyDown(object sender, KeyEventArgs e) { if (!HandleGameKeyDown(e)) HandleSceneShortcut(e); }
    private void OnViewportKeyUp(object sender, KeyEventArgs e) => HandleGameKeyUp(e);
    private void OnViewportMouseWheel(object sender, MouseWheelEventArgs e) { if (ViewModel != null && !_isGameTab) { ViewModel.CameraZoom *= (e.Delta > 0 ? 1.15f : 0.85f); Redraw(); } }
    private void OnViewportDragOver(object sender, DragEventArgs e) { e.Effects = (e.Data.GetDataPresent(DataFormats.StringFormat) || e.Data.GetDataPresent(DataFormats.FileDrop)) ? DragDropEffects.Copy : DragDropEffects.None; e.Handled = true; }

    private void OnViewportDrop(object sender, DragEventArgs e)
    {
        if (ViewModel == null || _isGameTab) return;
        Point pt = e.GetPosition(this);
        float wx = (float)((pt.X - (ActualWidth / 2.0 - ViewModel.CameraX * ViewModel.CameraZoom)) / ViewModel.CameraZoom), wy = (float)(((ActualHeight / 2.0 + ViewModel.CameraY * ViewModel.CameraZoom) - pt.Y) / ViewModel.CameraZoom);
        if (e.Data.GetDataPresent(DataFormats.FileDrop) && e.Data.GetData(DataFormats.FileDrop) is string[] files && files.Length > 0) { ViewModel.ImportFilesToAssets(files); ViewModel.SpawnFromDrop(Path.GetFileName(files[0]), wx, wy); }
        else if (e.Data.GetDataPresent(DataFormats.StringFormat)) ViewModel.SpawnFromDrop((string)e.Data.GetData(DataFormats.StringFormat), wx, wy);
        Redraw();
    }

    private void OnSnapChanged(object sender, SelectionChangedEventArgs e) { if (ViewModel != null && ComboSnap.SelectedIndex >= 0) ViewModel.GridSnap = ComboSnap.SelectedIndex switch { 1 => 8.0f, 2 => 16.0f, 3 => 32.0f, 4 => 64.0f, _ => 0.0f }; }
    private void OnResetCamClick(object sender, RoutedEventArgs e) { ViewModel?.ResetCamera(); Redraw(); }
    private void OnFocusClick(object sender, RoutedEventArgs e) { ViewModel?.FocusCameraOnSelected(); Redraw(); }
    private void OnToggle2D3DClick(object sender, RoutedEventArgs e) { if (ViewModel != null) { ViewModel.Is3DMode = !ViewModel.Is3DMode; BtnToggle2D3D.Content = ViewModel.Is3DMode ? "3D" : "2D"; Redraw(); } }
    private void OnFullscreenClick(object sender, RoutedEventArgs e) => (Application.Current?.MainWindow as MainWindow)?.ToggleFullscreenViewport();

    public void SetTab(bool isScene)
    {
        if (_isGameTab == !isScene && (isScene || _gameRunner.IsRunning || (UseNativeGameView && ViewModel!.Host!.IsPlaying))) return;
        _isGameTab = !isScene; ViewportTabController.ApplyTabStyle(BtnSceneTab, BtnGameTab, isScene);
        bool hasHost = HasNativeHost, useNativeGame = !isScene && UseNativeGameView;
        SimBanner.Visibility = (!isScene && !(ViewModel?.Is3DMode == true || ViewModel?.ActiveScene.GameModule == "fps3d")) ? Visibility.Visible : Visibility.Collapsed;
        NativeViewport.Visibility = (isScene ? hasHost : useNativeGame) ? Visibility.Visible : Visibility.Collapsed;
        FpsSurface.Visibility = (!isScene && !useNativeGame && (ViewModel?.Is3DMode == true || ViewModel?.ActiveScene.GameModule == "fps3d")) ? Visibility.Visible : Visibility.Collapsed;
        GameCanvas.Visibility = (!isScene && !useNativeGame && FpsSurface.Visibility != Visibility.Visible) ? Visibility.Visible : Visibility.Collapsed;
        GridCanvas.Visibility = EntitiesCanvas.Visibility = GizmoCanvas.Visibility = isScene ? Visibility.Visible : Visibility.Collapsed;
        if (isScene)
        {
            FpsMouseLook.Unlock(this); ReleaseMouseCapture();
            if (hasHost) { ViewModel!.Host!.StopPlay(); NativeViewport.AttachHost(ViewModel.Host, HostViewKind.Scene); }
            _gameRunner.Stop();
            if (_playModeSnapshot != null && ViewModel != null)
            { string? prevSel = ViewModel.SelectedEntity?.Name; ViewModel.ActiveScene = _playModeSnapshot; _playModeSnapshot = null; ViewModel.SelectedEntity = (prevSel != null ? ViewModel.ActiveScene.FindEntity(prevSel) : null) ?? ViewModel.ActiveScene.RootEntities.FirstOrDefault(); }
            if (ViewModel != null) ViewModel.IsPlayingInEditor = false;
            Redraw();
        }
        else if (ViewModel != null)
        {
            _playModeSnapshot = ViewModel.ActiveScene.Clone();
            string autoPath = Path.Combine(ViewModel.WorkspaceRoot, "data", "scenes", "editor_autosave.scene");
            Directory.CreateDirectory(Path.GetDirectoryName(autoPath)!); SceneSerializer.SaveScene(ViewModel.ActiveScene, autoPath);
            if (ViewModel.Host != null) ViewModel.Host.IsDungeonMode = IsDungeonScene;
            if (useNativeGame) { HostSyncService.SyncFullScene(ViewModel.Host!, ViewModel.ActiveScene); BlueprintScriptRunner.ExecuteSceneStep("OnStart", ViewModel.ActiveScene, 0.0166f, ViewModel.WorkspaceRoot, ViewModel.Host); NativeViewport.AttachHost(ViewModel.Host!, HostViewKind.Game); ViewModel.Host!.StartPlay(); }
            else { _gameRunner.Start(GameCanvas, ViewModel.ActiveScene, ViewModel.Host, FpsSurface); if (FpsSurface.Visibility == Visibility.Visible) FpsMouseLook.Lock(this); }
            ViewModel.IsPlayingInEditor = true; Focus(); Keyboard.Focus(this);
        }
        ViewModel?.AddLog(isScene ? "[VIEWPORT] Switched to Scene Edit View (Scene restored)." : "[VIEWPORT] Switched to Live Game View.");
    }

    private void OnSceneTabClick(object sender, RoutedEventArgs e) => SetTab(true);
    private void OnGameTabClick(object sender, RoutedEventArgs e) => SetTab(false);
    private void OnShadedClick(object sender, RoutedEventArgs e) { TxtShadedMode.Text = TxtShadedMode.Text == "Wireframe" ? "Shaded" : "Wireframe"; if (ViewModel != null) ViewModel.IsWireframe = TxtShadedMode.Text == "Wireframe"; ViewModel?.AddLog($"[VIEWPORT] Render mode set to {TxtShadedMode.Text}."); Redraw(); }
}
