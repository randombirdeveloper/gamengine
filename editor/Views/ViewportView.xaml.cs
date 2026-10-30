using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using GameEngine.Editor.Models;
using GameEngine.Editor.Services;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Views;

public partial class ViewportView : UserControl
{
    private enum DragMode { None, Pan, MoveFree, MoveX, MoveY, RotateAngle, ScaleUniform, ScaleX, ScaleY, LassoBox }

    private Point _lastMousePos, _mouseDownPos;
    private DragMode _dragMode = DragMode.None;
    private float _dragStartX, _dragStartY, _dragStartRot;
    private double _rotateStartAngle;
    private bool _isGameTab;
    private Scene? _playModeSnapshot;
    private readonly GameSimulationRunner _gameRunner = new();
    private MainViewModel? ViewModel => DataContext as MainViewModel;

    public ViewportView()
    {
        InitializeComponent();
        Loaded += (_, _) => Redraw(); SizeChanged += (_, _) => Redraw();
        MouseDown += OnViewportMouseDown; MouseMove += OnViewportMouseMove; MouseUp += OnViewportMouseUp;
        MouseWheel += OnViewportMouseWheel; KeyDown += OnViewportKeyDown; KeyUp += OnViewportKeyUp;
        Drop += OnViewportDrop; DragOver += OnViewportDragOver;
    }

    public void Redraw()
    {
        if (ViewModel == null || ActualWidth <= 0 || ActualHeight <= 0 || _isGameTab) return;
        ViewportRenderer.DrawGrid(GridCanvas, ViewModel, ActualWidth, ActualHeight);
        ViewportRenderer.DrawEntities(EntitiesCanvas, ViewModel, ActualWidth, ActualHeight);
        TilemapRenderer.DrawTilemaps(EntitiesCanvas, ViewModel, ActualWidth, ActualHeight);
        ParticleRenderer.DrawParticles(EntitiesCanvas, ViewModel, ActualWidth, ActualHeight);
        NavMeshRenderer.DrawNavMesh(EntitiesCanvas, ViewModel, ActualWidth, ActualHeight);
        GizmoRenderer.RenderGizmo(GizmoCanvas, ViewModel, ActualWidth, ActualHeight);
    }

    private void OnViewportMouseDown(object sender, MouseButtonEventArgs e)
    {
        Focus();
        _lastMousePos = _mouseDownPos = e.GetPosition(this);
        if (_isGameTab) { _gameRunner.HandleAttack(e.ChangedButton == MouseButton.Right, _lastMousePos); return; }
        if (e.ChangedButton == MouseButton.Middle || (e.ChangedButton == MouseButton.Right && Keyboard.IsKeyDown(Key.LeftAlt)))
        {
            _dragMode = DragMode.Pan; CaptureMouse(); return;
        }
        if (e.ChangedButton == MouseButton.Left) HandleLeftMouseDown(_lastMousePos);
    }

    private Entity? FindEntityAt(Point mousePos, float wx, float wy)
    {
        if (ViewModel == null) return null;
        HitTestResult result = VisualTreeHelper.HitTest(EntitiesCanvas, mousePos);
        DependencyObject? d = result?.VisualHit;
        while (d != null && d != EntitiesCanvas)
        {
            if (d is FrameworkElement fe && fe.Tag is Entity e) return e;
            d = VisualTreeHelper.GetParent(d);
        }
        foreach (var ent in ViewModel.ActiveScene.RootEntities)
        {
            float hw = 24.0f, hh = 20.0f;
            if (ent.GetComponent<ColliderComponent>() is ColliderComponent col && col.SizeX > 0 && col.SizeY > 0)
            {
                hw = Math.Max(hw, col.SizeX * 0.5f * Math.Abs(ent.Transform.ScaleX));
                hh = Math.Max(hh, col.SizeY * 0.5f * Math.Abs(ent.Transform.ScaleY));
            }
            else
            {
                bool isPlat = ent.Name.Contains("Floor", StringComparison.OrdinalIgnoreCase) || ent.Name.Contains("Ground", StringComparison.OrdinalIgnoreCase) || ent.Name.Contains("Platform", StringComparison.OrdinalIgnoreCase);
                hw = Math.Max(hw, (isPlat ? 160.0f : 32.0f) * 0.5f * Math.Abs(ent.Transform.ScaleX));
                hh = Math.Max(hh, 32.0f * 0.5f * Math.Abs(ent.Transform.ScaleY));
            }
            if (wx >= ent.Transform.PositionX - hw && wx <= ent.Transform.PositionX + hw && wy >= ent.Transform.PositionY - hh && wy <= ent.Transform.PositionY + hh) return ent;
        }
        return null;
    }

    private void HandleLeftMouseDown(Point mousePos)
    {
        if (ViewModel == null) return;
        double cx = ActualWidth / 2.0 - ViewModel.CameraX * ViewModel.CameraZoom, cy = ActualHeight / 2.0 + ViewModel.CameraY * ViewModel.CameraZoom;
        float wx = (float)((mousePos.X - cx) / ViewModel.CameraZoom), wy = (float)((cy - mousePos.Y) / ViewModel.CameraZoom);
        if (ViewModel.SelectedEntity != null && CheckGizmoHit(mousePos, cx, cy)) return;

        Entity? hit = FindEntityAt(mousePos, wx, wy);
        if (hit != null)
        {
            if (Keyboard.Modifiers.HasFlag(ModifierKeys.Control)) ViewModel.Selection.ToggleSelect(hit); else ViewModel.SelectedEntity = hit;
            StartEntityDrag(DragMode.MoveFree);
        }
        else
        {
            if (!Keyboard.Modifiers.HasFlag(ModifierKeys.Control)) ViewModel.Selection.Clear();
            _dragMode = DragMode.LassoBox; CaptureMouse();
        }
        Redraw();
    }

    private bool CheckGizmoHit(Point mousePos, double cx, double cy)
    {
        var ent = ViewModel!.SelectedEntity!;
        double ex = cx + ent.Transform.PositionX * ViewModel.CameraZoom, ey = cy - ent.Transform.PositionY * ViewModel.CameraZoom;
        string tool = ViewModel.ActiveTool;
        if (tool == "Rotate")
        {
            if (Math.Abs(Math.Sqrt(Math.Pow(mousePos.X - ex, 2) + Math.Pow(mousePos.Y - ey, 2)) - 46.0) >= 14.0) return false;
            _rotateStartAngle = Math.Atan2(mousePos.Y - ey, mousePos.X - ex) * (180.0 / Math.PI);
            StartEntityDrag(DragMode.RotateAngle); return true;
        }
        if (tool == "Scale")
        {
            if (Math.Abs(mousePos.X - (ex + 48)) < 12 && Math.Abs(mousePos.Y - ey) < 12) { StartEntityDrag(DragMode.ScaleX); return true; }
            if (Math.Abs(mousePos.X - ex) < 12 && Math.Abs(mousePos.Y - (ey - 48)) < 12) { StartEntityDrag(DragMode.ScaleY); return true; }
            if (Math.Abs(mousePos.X - ex) < 10 && Math.Abs(mousePos.Y - ey) < 10) { StartEntityDrag(DragMode.ScaleUniform); return true; }
            return false;
        }
        if (Math.Abs(mousePos.X - (ex + 48)) < 12 && Math.Abs(mousePos.Y - ey) < 12) { StartEntityDrag(DragMode.MoveX); return true; }
        if (Math.Abs(mousePos.X - ex) < 12 && Math.Abs(mousePos.Y - (ey - 48)) < 12) { StartEntityDrag(DragMode.MoveY); return true; }
        if (mousePos.X >= ex + 6 && mousePos.X <= ex + 20 && mousePos.Y >= ey - 20 && mousePos.Y <= ey - 6) { StartEntityDrag(DragMode.MoveFree); return true; }
        return false;
    }

    private void StartEntityDrag(DragMode mode)
    {
        if (ViewModel?.SelectedEntity == null) return;
        _dragMode = mode;
        _dragStartX = ViewModel.SelectedEntity.Transform.PositionX;
        _dragStartY = ViewModel.SelectedEntity.Transform.PositionY;
        _dragStartRot = ViewModel.SelectedEntity.Transform.RotationZ;
        CaptureMouse();
    }

    private void OnViewportMouseMove(object sender, MouseEventArgs e)
    {
        Point cur = e.GetPosition(this);
        Point delta = new(cur.X - _lastMousePos.X, cur.Y - _lastMousePos.Y);
        _lastMousePos = cur;
        if (_isGameTab) return;
        if (_dragMode == DragMode.Pan && ViewModel != null)
        {
            ViewModel.CameraX -= (float)(delta.X / ViewModel.CameraZoom); ViewModel.CameraY += (float)(delta.Y / ViewModel.CameraZoom); Redraw();
        }
        else if (_dragMode == DragMode.LassoBox)
        {
            GizmoRenderer.RenderGizmo(GizmoCanvas, ViewModel!, ActualWidth, ActualHeight);
            GizmoRenderer.DrawLasso(GizmoCanvas, _mouseDownPos, cur);
        }
        else if (ViewModel?.SelectedEntity != null && _dragMode != DragMode.None) ApplyTransformDrag(cur, delta);
    }

    private void ApplyTransformDrag(Point cur, Point delta)
    {
        var ent = ViewModel!.SelectedEntity!;
        if (_dragMode is DragMode.MoveFree or DragMode.MoveX or DragMode.MoveY)
        {
            float dx = (float)(delta.X / ViewModel.CameraZoom), dy = (float)(delta.Y / ViewModel.CameraZoom);
            if (_dragMode is DragMode.MoveFree or DragMode.MoveX) ent.Transform.PositionX += dx;
            if (_dragMode is DragMode.MoveFree or DragMode.MoveY) ent.Transform.PositionY -= dy;
        }
        else if (_dragMode == DragMode.RotateAngle)
        {
            double cx = ActualWidth / 2.0 - ViewModel.CameraX * ViewModel.CameraZoom, cy = ActualHeight / 2.0 + ViewModel.CameraY * ViewModel.CameraZoom;
            double curAngle = Math.Atan2(cur.Y - (cy - ent.Transform.PositionY * ViewModel.CameraZoom), cur.X - (cx + ent.Transform.PositionX * ViewModel.CameraZoom)) * (180.0 / Math.PI);
            float newRot = (float)(_dragStartRot - (curAngle - _rotateStartAngle));
            if (Keyboard.Modifiers.HasFlag(ModifierKeys.Shift)) newRot = MathF.Round(newRot / 15.0f) * 15.0f;
            ent.Transform.RotationZ = newRot;
        }
        else if (_dragMode is DragMode.ScaleUniform or DragMode.ScaleX or DragMode.ScaleY)
        {
            if (_dragMode is DragMode.ScaleUniform or DragMode.ScaleX) ent.Transform.ScaleX = MathF.Max(0.1f, ent.Transform.ScaleX + (float)(delta.X / 40.0));
            if (_dragMode is DragMode.ScaleUniform or DragMode.ScaleY) ent.Transform.ScaleY = MathF.Max(0.1f, ent.Transform.ScaleY - (float)(delta.Y / 40.0));
        }
        ViewModel.ActiveScene.IsDirty = true;
        ViewModel.LiveSync.SendTransform(ent);
        Redraw();
    }

    private void OnViewportMouseUp(object sender, MouseButtonEventArgs e)
    {
        if (_isGameTab) return;
        if (e.ChangedButton == MouseButton.Right && Math.Abs(e.GetPosition(this).X - _mouseDownPos.X) < 4) OpenContextMenu(e.GetPosition(this));
        if (_dragMode == DragMode.LassoBox && ViewModel != null)
        {
            double cx = ActualWidth / 2.0 - ViewModel.CameraX * ViewModel.CameraZoom, cy = ActualHeight / 2.0 + ViewModel.CameraY * ViewModel.CameraZoom;
            Point p1 = _mouseDownPos, p2 = e.GetPosition(this);
            float x1 = (float)((Math.Min(p1.X, p2.X) - cx) / ViewModel.CameraZoom), x2 = (float)((Math.Max(p1.X, p2.X) - cx) / ViewModel.CameraZoom);
            float y1 = (float)((cy - Math.Max(p1.Y, p2.Y)) / ViewModel.CameraZoom), y2 = (float)((cy - Math.Min(p1.Y, p2.Y)) / ViewModel.CameraZoom);
            ViewModel.Selection.SelectInWorldRect(ViewModel.ActiveScene, x1, y1, x2, y2, Keyboard.Modifiers.HasFlag(ModifierKeys.Control));
        }
        _dragMode = DragMode.None; ReleaseMouseCapture(); Redraw();
    }

    private void OpenContextMenu(Point pos)
    {
        if (ViewModel == null) return;
        double cx = ActualWidth / 2.0 - ViewModel.CameraX * ViewModel.CameraZoom, cy = ActualHeight / 2.0 + ViewModel.CameraY * ViewModel.CameraZoom;
        float wx = (float)((pos.X - cx) / ViewModel.CameraZoom), wy = (float)((cy - pos.Y) / ViewModel.CameraZoom);
        var menu = new ContextMenu();
        void Add(string h, Action a) { var item = new MenuItem { Header = h }; item.Click += (_, _) => a(); menu.Items.Add(item); }
        Add("Create 2D Sprite", () => ViewModel.SpawnFromDrop("Sprite_New", wx, wy));
        Add("Create Platform", () => ViewModel.SpawnFromDrop("Floor_Platform", wx, wy));
        Add("Create Player", () => ViewModel.SpawnFromDrop("Player", wx, wy));
        Add("Create Point Light", () => ViewModel.SpawnFromDrop("Point Light", wx, wy));
        Add("Create Camera", () => ViewModel.SpawnFromDrop("Camera", wx, wy));
        menu.Items.Add(new Separator());
        Add("Duplicate (Ctrl+D)", () => ViewModel.DuplicateSelectedEntity());
        Add("Delete (Del)", () => ViewModel.DeleteSelectedEntity());
        Add("Focus (F)", () => ViewModel.FocusCameraOnSelected());
        menu.IsOpen = true;
    }

    private void OnViewportKeyDown(object sender, KeyEventArgs e)
    {
        if (_isGameTab)
        {
            _gameRunner.HandleKeyDown(e.Key);
            if (e.Key == Key.E) _gameRunner.HandleInteract();
            if (e.Key == Key.Space) _gameRunner.HandleAttack(false, new Point(0, 0));
            return;
        }
        if (ViewModel == null) return;
        if (e.Key is Key.Q or Key.W or Key.E or Key.R) ViewModel.ActiveTool = e.Key switch { Key.Q => "Hand", Key.W => "Move", Key.E => "Rotate", _ => "Scale" };
        else if (e.Key == Key.F) { ViewModel.FocusCameraOnSelected(); Redraw(); }
        else if (e.Key == Key.H) { ViewModel.ResetCamera(); Redraw(); }
        else if (e.Key == Key.Delete) { ViewModel.DeleteSelectedEntity(); Redraw(); }
        else if (e.Key == Key.D && Keyboard.Modifiers.HasFlag(ModifierKeys.Control)) { ViewModel.DuplicateSelectedEntity(); Redraw(); }
        else if (e.Key == Key.Z && Keyboard.Modifiers.HasFlag(ModifierKeys.Control)) { ViewModel.Undo(); Redraw(); }
        else if (e.Key == Key.Y && Keyboard.Modifiers.HasFlag(ModifierKeys.Control)) { ViewModel.Redo(); Redraw(); }
    }

    private void OnViewportKeyUp(object sender, KeyEventArgs e) { if (_isGameTab) _gameRunner.HandleKeyUp(e.Key); }
    private void OnViewportMouseWheel(object sender, MouseWheelEventArgs e) { if (ViewModel != null && !_isGameTab) { ViewModel.CameraZoom *= (e.Delta > 0 ? 1.15f : 0.85f); Redraw(); } }
    private void OnViewportDragOver(object sender, DragEventArgs e) { e.Effects = (e.Data.GetDataPresent(DataFormats.StringFormat) || e.Data.GetDataPresent(DataFormats.FileDrop)) ? DragDropEffects.Copy : DragDropEffects.None; e.Handled = true; }

    private void OnViewportDrop(object sender, DragEventArgs e)
    {
        if (ViewModel == null || _isGameTab) return;
        Point pt = e.GetPosition(this);
        double cx = ActualWidth / 2.0 - ViewModel.CameraX * ViewModel.CameraZoom, cy = ActualHeight / 2.0 + ViewModel.CameraY * ViewModel.CameraZoom;
        float wx = (float)((pt.X - cx) / ViewModel.CameraZoom), wy = (float)((cy - pt.Y) / ViewModel.CameraZoom);
        if (e.Data.GetDataPresent(DataFormats.FileDrop) && e.Data.GetData(DataFormats.FileDrop) is string[] files && files.Length > 0)
        {
            ViewModel.ImportFilesToAssets(files); ViewModel.SpawnFromDrop(Path.GetFileName(files[0]), wx, wy);
        }
        else if (e.Data.GetDataPresent(DataFormats.StringFormat)) ViewModel.SpawnFromDrop((string)e.Data.GetData(DataFormats.StringFormat), wx, wy);
        Redraw();
    }

    private void OnSnapChanged(object sender, SelectionChangedEventArgs e)
    {
        if (ViewModel != null && ComboSnap.SelectedIndex >= 0)
            ViewModel.GridSnap = ComboSnap.SelectedIndex switch { 1 => 8.0f, 2 => 16.0f, 3 => 32.0f, 4 => 64.0f, _ => 0.0f };
    }

    private void OnResetCamClick(object sender, RoutedEventArgs e) { ViewModel?.ResetCamera(); Redraw(); }
    private void OnFocusClick(object sender, RoutedEventArgs e) { ViewModel?.FocusCameraOnSelected(); Redraw(); }
    private void OnToggle2D3DClick(object sender, RoutedEventArgs e) { if (ViewModel != null) { ViewModel.Is3DMode = !ViewModel.Is3DMode; BtnToggle2D3D.Content = ViewModel.Is3DMode ? "3D" : "2D"; Redraw(); } }

    public void SetTab(bool isScene)
    {
        _isGameTab = !isScene;
        BtnSceneTab.Background = isScene ? new SolidColorBrush(Color.FromRgb(40, 40, 40)) : Brushes.Transparent;
        BtnSceneTab.Foreground = isScene ? Brushes.White : new SolidColorBrush(Color.FromRgb(136, 136, 136));
        BtnGameTab.Background = !isScene ? new SolidColorBrush(Color.FromRgb(40, 40, 40)) : Brushes.Transparent;
        BtnGameTab.Foreground = !isScene ? Brushes.White : new SolidColorBrush(Color.FromRgb(136, 136, 136));
        SimBanner.Visibility = GameCanvas.Visibility = isScene ? Visibility.Collapsed : Visibility.Visible;
        GridCanvas.Visibility = EntitiesCanvas.Visibility = GizmoCanvas.Visibility = isScene ? Visibility.Visible : Visibility.Collapsed;
        if (isScene)
        {
            _gameRunner.Stop();
            if (_playModeSnapshot != null && ViewModel != null) { ViewModel.ActiveScene = _playModeSnapshot; _playModeSnapshot = null; }
            Redraw();
        }
        else if (ViewModel != null) { _playModeSnapshot = ViewModel.ActiveScene.Clone(); _gameRunner.Start(GameCanvas, ViewModel.ActiveScene); }
        ViewModel?.AddLog(isScene ? "[VIEWPORT] Switched to Scene Edit View (Scene restored)." : "[VIEWPORT] Switched to Live Game View (Snapshot saved).");
    }

    private void OnSceneTabClick(object sender, RoutedEventArgs e) => SetTab(true);
    private void OnGameTabClick(object sender, RoutedEventArgs e) => SetTab(false);
    private void OnShadedClick(object sender, RoutedEventArgs e)
    {
        bool isWire = TxtShadedMode.Text == "Wireframe";
        TxtShadedMode.Text = isWire ? "Shaded" : "Wireframe";
        ViewModel?.AddLog($"[VIEWPORT] Render mode set to {TxtShadedMode.Text}."); Redraw();
    }
}
