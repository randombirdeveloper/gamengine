using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Shapes;
using GameEngine.Editor.Models;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Views;

public partial class ViewportView : UserControl
{
    private Point _lastMousePos;
    private bool _isPanning = false;
    private bool _isDraggingEntity = false;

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
        DrawGrid();
        DrawEntities();
    }

    private void UpdateHud()
    {
        if (ViewModel == null) return;
        ModeText.Text = ViewModel.Is3DMode ? "3D Perspective Scene" : "2D Orthographic Scene";
        CoordsText.Text = $"Cam: ({ViewModel.CameraX:F1}, {ViewModel.CameraY:F1}) | Zoom: {ViewModel.CameraZoom:F2}x";
        SelectedText.Text = ViewModel.SelectedEntity != null ? $"Selected: {ViewModel.SelectedEntity.Name}" : "Selected: None";
    }

    private void DrawGrid()
    {
        GridCanvas.Children.Clear();
        if (ViewModel == null) return;

        double cx = ActualWidth / 2.0 - ViewModel.CameraX * ViewModel.CameraZoom;
        double cy = ActualHeight / 2.0 + ViewModel.CameraY * ViewModel.CameraZoom;
        double step = 50.0 * ViewModel.CameraZoom;
        if (step < 15.0) step *= 4.0;

        var minorPen = new SolidColorBrush(Color.FromArgb(40, 255, 255, 255));
        var axisPenX = new SolidColorBrush(Color.FromArgb(160, 230, 70, 70));
        var axisPenY = new SolidColorBrush(Color.FromArgb(160, 70, 230, 70));

        for (double x = cx % step; x < ActualWidth; x += step)
        {
            var line = new Line { X1 = x, Y1 = 0, X2 = x, Y2 = ActualHeight, Stroke = minorPen, StrokeThickness = 1 };
            GridCanvas.Children.Add(line);
        }

        for (double y = cy % step; y < ActualHeight; y += step)
        {
            var line = new Line { X1 = 0, Y1 = y, X2 = ActualWidth, Y2 = y, Stroke = minorPen, StrokeThickness = 1 };
            GridCanvas.Children.Add(line);
        }

        if (cx >= 0 && cx <= ActualWidth)
        {
            GridCanvas.Children.Add(new Line { X1 = cx, Y1 = 0, X2 = cx, Y2 = ActualHeight, Stroke = axisPenY, StrokeThickness = 1.5 });
        }
        if (cy >= 0 && cy <= ActualHeight)
        {
            GridCanvas.Children.Add(new Line { X1 = 0, Y1 = cy, X2 = ActualWidth, Y2 = cy, Stroke = axisPenX, StrokeThickness = 1.5 });
        }
    }

    private void DrawEntities()
    {
        EntitiesCanvas.Children.Clear();
        if (ViewModel == null) return;

        double cx = ActualWidth / 2.0 - ViewModel.CameraX * ViewModel.CameraZoom;
        double cy = ActualHeight / 2.0 + ViewModel.CameraY * ViewModel.CameraZoom;

        foreach (var ent in ViewModel.ActiveScene.RootEntities)
        {
            if (!ent.IsActive) continue;

            double ex = cx + ent.Transform.PositionX * ViewModel.CameraZoom;
            double ey = cy - ent.Transform.PositionY * ViewModel.CameraZoom;
            double ew = Math.Max(24.0, 32.0 * ent.Transform.ScaleX * ViewModel.CameraZoom);
            double eh = Math.Max(24.0, 32.0 * ent.Transform.ScaleY * ViewModel.CameraZoom);

            bool isSelected = (ent == ViewModel.SelectedEntity);

            var rect = new Rectangle
            {
                Width = ew,
                Height = eh,
                Fill = GetEntityBrush(ent),
                Stroke = isSelected ? Brushes.Gold : Brushes.WhiteSmoke,
                StrokeThickness = isSelected ? 2.5 : 1.0,
                RadiusX = 4,
                RadiusY = 4,
                Tag = ent
            };

            Canvas.SetLeft(rect, ex - ew / 2.0);
            Canvas.SetTop(rect, ey - eh / 2.0);
            EntitiesCanvas.Children.Add(rect);

            var label = new TextBlock
            {
                Text = ent.Name,
                Foreground = isSelected ? Brushes.Gold : Brushes.LightGray,
                FontSize = 11,
                FontWeight = isSelected ? FontWeights.Bold : FontWeights.Normal
            };
            Canvas.SetLeft(label, ex - ew / 2.0);
            Canvas.SetTop(label, ey + eh / 2.0 + 2);
            EntitiesCanvas.Children.Add(label);
        }
    }

    private static Brush GetEntityBrush(Entity ent)
    {
        if (ent.HasComponent<LightComponent>()) return new SolidColorBrush(Color.FromRgb(240, 200, 80));
        if (ent.HasComponent<CameraComponent>()) return new SolidColorBrush(Color.FromRgb(70, 160, 240));
        if (ent.HasComponent<RigidbodyComponent>()) return new SolidColorBrush(Color.FromRgb(220, 80, 80));
        if (ent.HasComponent<SpriteRendererComponent>()) return new SolidColorBrush(Color.FromRgb(80, 200, 140));
        return new SolidColorBrush(Color.FromRgb(120, 120, 120));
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
                if (ViewModel != null) ViewModel.SelectedEntity = ent;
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
            ViewModel.SelectedEntity.Transform.PositionX += (float)(delta.X / ViewModel.CameraZoom);
            ViewModel.SelectedEntity.Transform.PositionY -= (float)(delta.Y / ViewModel.CameraZoom);
            ViewModel.ActiveScene.IsDirty = true;
            Redraw();
        }
    }

    private void OnViewportMouseUp(object sender, MouseButtonEventArgs e)
    {
        _isPanning = false;
        _isDraggingEntity = false;
        ReleaseMouseCapture();
    }

    private void OnViewportMouseWheel(object sender, MouseWheelEventArgs e)
    {
        if (ViewModel == null) return;
        float factor = e.Delta > 0 ? 1.15f : 0.85f;
        ViewModel.CameraZoom *= factor;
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

        ViewModel.SpawnFromDrop(itemType, worldX, worldY);
        Redraw();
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
