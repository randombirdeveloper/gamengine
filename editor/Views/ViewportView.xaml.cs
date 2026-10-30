using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Shapes;
using GameEngine.Editor.Models;
using GameEngine.Editor.Services;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Views;

public partial class ViewportView : UserControl
{
    private Point _lastMousePos;
    private bool _isPanning = false;
    private bool _isDraggingEntity = false;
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
        Drop += OnViewportDrop;
        DragOver += OnViewportDragOver;
    }

    public void Redraw()
    {
        if (ViewModel == null || ActualWidth <= 0 || ActualHeight <= 0) return;
        UpdateHud();
        ViewportRenderer.DrawGrid(GridCanvas, ViewModel, ActualWidth, ActualHeight);
        ViewportRenderer.DrawEntities(EntitiesCanvas, ViewModel, ActualWidth, ActualHeight);
        ViewportRenderer.DrawGizmos(GizmoCanvas, ViewModel, ActualWidth, ActualHeight);
    }

    private void UpdateHud()
    {
        if (ViewModel == null) return;
        ModeText.Text = ViewModel.Is3DMode ? "3D Perspective Scene" : "2D Orthographic Scene";
        CoordsText.Text = $"Cam: ({ViewModel.CameraX:F1}, {ViewModel.CameraY:F1}) | Zoom: {ViewModel.CameraZoom:F2}x";
        SelectedText.Text = ViewModel.SelectedEntity != null ? $"Selected: {ViewModel.SelectedEntity.Name}" : "Selected: None";
    }

    private void OnViewportMouseDown(object sender, MouseButtonEventArgs e)
    {
        Focus();
        _lastMousePos = e.GetPosition(this);

        if (e.ChangedButton == MouseButton.Right || e.ChangedButton == MouseButton.Middle)
        {
            _isPanning = true;
            CaptureMouse();
        }
        else if (e.ChangedButton == MouseButton.Left)
        {
            var hit = VisualTreeHelper.HitTest(EntitiesCanvas, _lastMousePos);
            if (hit?.VisualHit is Rectangle rect && rect.Tag is Entity ent)
            {
                if (ViewModel != null)
                {
                    ViewModel.SelectedEntity = ent;
                    _dragStartX = ent.Transform.PositionX;
                    _dragStartY = ent.Transform.PositionY;
                }
                _isDraggingEntity = true;
                CaptureMouse();
            }
            else
            {
                if (ViewModel != null) ViewModel.SelectedEntity = null;
            }
            Redraw();
        }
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

            float nx = ViewModel.SelectedEntity.Transform.PositionX + dx;
            float ny = ViewModel.SelectedEntity.Transform.PositionY - dy;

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
        ReleaseMouseCapture();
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
            1 => 8.0f,
            2 => 16.0f,
            3 => 32.0f,
            4 => 64.0f,
            _ => 0.0f
        };
    }

    private void OnResetCamClick(object sender, RoutedEventArgs e)
    {
        ViewModel?.ResetCamera();
        Redraw();
    }

    private void OnFocusClick(object sender, RoutedEventArgs e)
    {
        ViewModel?.FocusCameraOnSelected();
        Redraw();
    }

    private void OnToggle2D3DClick(object sender, RoutedEventArgs e)
    {
        if (ViewModel != null)
        {
            ViewModel.Is3DMode = !ViewModel.Is3DMode;
            Redraw();
        }
    }
}
