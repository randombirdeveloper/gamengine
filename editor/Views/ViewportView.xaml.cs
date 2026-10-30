using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using GameEngine.Editor.Models;
using GameEngine.Editor.Services;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Views;

public partial class ViewportView : UserControl
{
    private enum AxisDragMode { None, Free, XOnly, YOnly }

    private Point _lastMousePos;
    private Point _mouseDownPos;
    private bool _isPanning;
    private bool _isDraggingEntity;
    private AxisDragMode _axisDrag = AxisDragMode.None;
    private float _dragStartX, _dragStartY;

    private MainViewModel? ViewModel => DataContext as MainViewModel;

    public ViewportView()
    {
        InitializeComponent();
        Loaded += (_, _) => Redraw();
        SizeChanged += (_, _) => Redraw();
        MouseDown += OnViewportMouseDown;
        MouseMove += OnViewportMouseMove;
        MouseUp += OnViewportMouseUp;
        MouseWheel += OnViewportMouseWheel;
        KeyDown += OnViewportKeyDown;
        Drop += OnViewportDrop;
        DragOver += OnViewportDragOver;
    }

    public void Redraw()
    {
        if (ViewModel == null || ActualWidth <= 0 || ActualHeight <= 0) return;
        UpdateHud();
        ViewportRenderer.DrawGrid(GridCanvas, ViewModel, ActualWidth, ActualHeight);
        ViewportRenderer.DrawEntities(EntitiesCanvas, ViewModel, ActualWidth, ActualHeight);
        TilemapRenderer.DrawTilemaps(EntitiesCanvas, ViewModel, ActualWidth, ActualHeight);
        ParticleRenderer.DrawParticles(EntitiesCanvas, ViewModel, ActualWidth, ActualHeight);
        NavMeshRenderer.DrawNavMesh(EntitiesCanvas, ViewModel, ActualWidth, ActualHeight);
        ViewportRenderer.DrawGizmos(GizmoCanvas, ViewModel, ActualWidth, ActualHeight);
    }

    private void UpdateHud()
    {
        if (ViewModel == null) return;
        ModeText.Text = ViewModel.Is3DMode ? "3D Perspective" : "2D Orthographic";
        CoordsText.Text = $"Cam: ({ViewModel.CameraX:F1}, {ViewModel.CameraY:F1}) | Zoom: {ViewModel.CameraZoom:F2}x";
        SelectedText.Text = ViewModel.SelectedEntity != null ? $"Selected: {ViewModel.SelectedEntity.Name}" : "Selected: None";
    }

    private void OnViewportMouseDown(object sender, MouseButtonEventArgs e)
    {
        Focus();
        _lastMousePos = e.GetPosition(this);
        _mouseDownPos = _lastMousePos;

        if (e.ChangedButton == MouseButton.Middle || (e.ChangedButton == MouseButton.Right && Keyboard.IsKeyDown(Key.LeftAlt)))
        {
            _isPanning = true;
            CaptureMouse();
            return;
        }

        if (e.ChangedButton == MouseButton.Left)
        {
            HandleLeftMouseDown(_lastMousePos);
        }
    }

    private void HandleLeftMouseDown(Point mousePos)
    {
        if (ViewModel == null) return;
        double cx = ActualWidth / 2.0 - ViewModel.CameraX * ViewModel.CameraZoom;
        double cy = ActualHeight / 2.0 + ViewModel.CameraY * ViewModel.CameraZoom;
        float worldX = (float)((mousePos.X - cx) / ViewModel.CameraZoom);
        float worldY = (float)((cy - mousePos.Y) / ViewModel.CameraZoom);

        if (ViewModel.SelectedEntity?.GetComponent<TilemapComponent>() is { } tilemap && Keyboard.IsKeyDown(Key.LeftShift))
        {
            int tx = (int)MathF.Floor((worldX - ViewModel.SelectedEntity.Transform.PositionX) / 32.0f);
            int ty = (int)MathF.Floor((worldY - ViewModel.SelectedEntity.Transform.PositionY) / 32.0f);
            tilemap.SetTile(tx, ty, 1);
            Redraw();
            return;
        }

        if (ViewModel.SelectedEntity != null)
        {
            double ex = cx + ViewModel.SelectedEntity.Transform.PositionX * ViewModel.CameraZoom;
            double ey = cy - ViewModel.SelectedEntity.Transform.PositionY * ViewModel.CameraZoom;

            if (Math.Abs(mousePos.X - (ex + 48)) < 12 && Math.Abs(mousePos.Y - ey) < 12) { StartDrag(AxisDragMode.XOnly); return; }
            if (Math.Abs(mousePos.X - ex) < 12 && Math.Abs(mousePos.Y - (ey - 48)) < 12) { StartDrag(AxisDragMode.YOnly); return; }
            if (mousePos.X >= ex + 6 && mousePos.X <= ex + 20 && mousePos.Y >= ey - 20 && mousePos.Y <= ey - 6) { StartDrag(AxisDragMode.Free); return; }
        }

        Entity? hit = null;
        foreach (var ent in ViewModel.ActiveScene.RootEntities)
        {
            float hw = Math.Max(16.0f, ent.Transform.ScaleX * 16.0f);
            float hh = Math.Max(12.0f, ent.Transform.ScaleY * 16.0f);
            if (worldX >= ent.Transform.PositionX - hw && worldX <= ent.Transform.PositionX + hw &&
                worldY >= ent.Transform.PositionY - hh && worldY <= ent.Transform.PositionY + hh)
            {
                hit = ent;
                break;
            }
        }

        ViewModel.SelectedEntity = hit;
        if (hit != null) StartDrag(AxisDragMode.Free);
        Redraw();
    }

    private void StartDrag(AxisDragMode mode)
    {
        if (ViewModel?.SelectedEntity == null) return;
        _axisDrag = mode;
        _isDraggingEntity = true;
        _dragStartX = ViewModel.SelectedEntity.Transform.PositionX;
        _dragStartY = ViewModel.SelectedEntity.Transform.PositionY;
        CaptureMouse();
    }

    private void OnViewportMouseMove(object sender, MouseEventArgs e)
    {
        Point cur = e.GetPosition(this);
        Point delta = new(cur.X - _lastMousePos.X, cur.Y - _lastMousePos.Y);
        _lastMousePos = cur;

        if (_isPanning && ViewModel != null)
        {
            ViewModel.CameraX -= (float)(delta.X / ViewModel.CameraZoom);
            ViewModel.CameraY += (float)(delta.Y / ViewModel.CameraZoom);
            Redraw();
        }
        else if (_isDraggingEntity && ViewModel?.SelectedEntity != null)
        {
            float dx = (float)(delta.X / ViewModel.CameraZoom);
            float dy = (float)(delta.Y / ViewModel.CameraZoom);
            float nx = ViewModel.SelectedEntity.Transform.PositionX;
            float ny = ViewModel.SelectedEntity.Transform.PositionY;

            if (_axisDrag is AxisDragMode.Free or AxisDragMode.XOnly) nx += dx;
            if (_axisDrag is AxisDragMode.Free or AxisDragMode.YOnly) ny -= dy;

            if (ViewModel.GridSnap > 0.0f)
            {
                nx = MathF.Round(nx / ViewModel.GridSnap) * ViewModel.GridSnap;
                ny = MathF.Round(ny / ViewModel.GridSnap) * ViewModel.GridSnap;
            }

            ViewModel.SelectedEntity.Transform.PositionX = nx;
            ViewModel.SelectedEntity.Transform.PositionY = ny;
            ViewModel.ActiveScene.IsDirty = true;
            Redraw();
        }
    }

    private void OnViewportMouseUp(object sender, MouseButtonEventArgs e)
    {
        if (e.ChangedButton == MouseButton.Right)
        {
            Point upPos = e.GetPosition(this);
            if (Math.Abs(upPos.X - _mouseDownPos.X) < 4 && Math.Abs(upPos.Y - _mouseDownPos.Y) < 4) OpenContextMenu(upPos);
        }

        if (_isDraggingEntity && ViewModel?.SelectedEntity != null)
        {
            var ent = ViewModel.SelectedEntity;
            if (_dragStartX != ent.Transform.PositionX || _dragStartY != ent.Transform.PositionY)
            {
                ViewModel.History.Execute(new MoveEntityCommand(ent, _dragStartX, _dragStartY, ent.Transform.PositionX, ent.Transform.PositionY));
            }
        }

        _isPanning = false;
        _isDraggingEntity = false;
        _axisDrag = AxisDragMode.None;
        ReleaseMouseCapture();
    }

    private void OpenContextMenu(Point screenPos)
    {
        if (ViewModel == null) return;
        double cx = ActualWidth / 2.0 - ViewModel.CameraX * ViewModel.CameraZoom;
        double cy = ActualHeight / 2.0 + ViewModel.CameraY * ViewModel.CameraZoom;
        float wx = (float)((screenPos.X - cx) / ViewModel.CameraZoom);
        float wy = (float)((cy - screenPos.Y) / ViewModel.CameraZoom);

        var menu = new ContextMenu();
        AddMenuItem(menu, "➕ Create 2D Sprite", () => ViewModel.SpawnFromDrop("Sprite_New", wx, wy));
        AddMenuItem(menu, "🟩 Create Platform (Floor)", () => ViewModel.SpawnFromDrop("Floor_Platform", wx, wy));
        AddMenuItem(menu, "👤 Create Player Character", () => ViewModel.SpawnFromDrop("Player", wx, wy));
        AddMenuItem(menu, "💡 Create Point Light", () => ViewModel.SpawnFromDrop("Point Light", wx, wy));
        AddMenuItem(menu, "📷 Create Camera", () => ViewModel.SpawnFromDrop("Camera", wx, wy));
        AddMenuItem(menu, "📦 Create Physics Box", () => ViewModel.SpawnFromDrop("Physics_Box", wx, wy));
        menu.Items.Add(new Separator());
        if (ViewModel.SelectedEntity != null)
        {
            AddMenuItem(menu, "💾 Save as Prefab", () => PrefabService.SaveEntityAsPrefab(ViewModel.SelectedEntity, System.IO.Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "data", "assets", "prefabs")));
            AddMenuItem(menu, "🧱 Add Tilemap Component", () => { ViewModel.SelectedEntity.Components.Add(new TilemapComponent()); Redraw(); });
            menu.Items.Add(new Separator());
        }
        AddMenuItem(menu, "📋 Duplicate (Ctrl+D)", () => ViewModel.DuplicateSelectedEntity());
        AddMenuItem(menu, "🗑 Delete (Del)", () => ViewModel.DeleteSelectedEntity());
        AddMenuItem(menu, "🎯 Focus (F)", () => ViewModel.FocusCameraOnSelected());
        AddMenuItem(menu, "↺ Reset Camera (H)", () => ViewModel.ResetCamera());
        menu.IsOpen = true;
    }

    private static void AddMenuItem(ContextMenu menu, string header, Action action)
    {
        var item = new MenuItem { Header = header };
        item.Click += (_, _) => action();
        menu.Items.Add(item);
    }

    private void OnViewportKeyDown(object sender, KeyEventArgs e)
    {
        if (ViewModel == null) return;
        if (e.Key == Key.W) ViewModel.ActiveTool = "Move";
        else if (e.Key == Key.E) ViewModel.ActiveTool = "Rotate";
        else if (e.Key == Key.R) ViewModel.ActiveTool = "Scale";
        else if (e.Key == Key.F) { ViewModel.FocusCameraOnSelected(); Redraw(); }
        else if (e.Key == Key.H) { ViewModel.ResetCamera(); Redraw(); }
        else if (e.Key == Key.Delete) { ViewModel.DeleteSelectedEntity(); Redraw(); }
        else if (e.Key == Key.D && Keyboard.Modifiers.HasFlag(ModifierKeys.Control)) { ViewModel.DuplicateSelectedEntity(); Redraw(); }
        else if (e.Key == Key.Z && Keyboard.Modifiers.HasFlag(ModifierKeys.Control)) { ViewModel.Undo(); Redraw(); }
        else if (e.Key == Key.Y && Keyboard.Modifiers.HasFlag(ModifierKeys.Control)) { ViewModel.Redo(); Redraw(); }
    }

    private void OnViewportMouseWheel(object sender, MouseWheelEventArgs e)
    {
        if (ViewModel == null) return;
        ViewModel.CameraZoom *= (e.Delta > 0 ? 1.15f : 0.85f);
        Redraw();
    }

    private void OnViewportDragOver(object sender, DragEventArgs e)
    {
        e.Effects = e.Data.GetDataPresent(DataFormats.StringFormat) ? DragDropEffects.Copy : DragDropEffects.None;
        e.Handled = true;
    }

    private void OnViewportDrop(object sender, DragEventArgs e)
    {
        if (ViewModel == null || !e.Data.GetDataPresent(DataFormats.StringFormat)) return;
        string itemType = (string)e.Data.GetData(DataFormats.StringFormat);
        Point pt = e.GetPosition(this);
        double cx = ActualWidth / 2.0 - ViewModel.CameraX * ViewModel.CameraZoom;
        double cy = ActualHeight / 2.0 + ViewModel.CameraY * ViewModel.CameraZoom;
        float worldX = (float)((pt.X - cx) / ViewModel.CameraZoom);
        float worldY = (float)((cy - pt.Y) / ViewModel.CameraZoom);

        if (ViewModel.GridSnap > 0.0f)
        {
            worldX = MathF.Round(worldX / ViewModel.GridSnap) * ViewModel.GridSnap;
            worldY = MathF.Round(worldY / ViewModel.GridSnap) * ViewModel.GridSnap;
        }

        ViewModel.SpawnFromDrop(itemType, worldX, worldY);
        Redraw();
    }

    private void OnSnapChanged(object sender, SelectionChangedEventArgs e)
    {
        if (ViewModel == null || ComboSnap.SelectedIndex < 0) return;
        ViewModel.GridSnap = ComboSnap.SelectedIndex switch
        {
            1 => 8.0f, 2 => 16.0f, 3 => 32.0f, 4 => 64.0f, _ => 0.0f
        };
    }

    private void OnResetCamClick(object sender, RoutedEventArgs e) { ViewModel?.ResetCamera(); Redraw(); }
    private void OnFocusClick(object sender, RoutedEventArgs e) { ViewModel?.FocusCameraOnSelected(); Redraw(); }
    private void OnToggle2D3DClick(object sender, RoutedEventArgs e) { if (ViewModel != null) { ViewModel.Is3DMode = !ViewModel.Is3DMode; Redraw(); } }
}
