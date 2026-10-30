using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Shapes;
using GameEngine.Editor.Models;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Views;

public static class ViewportRenderer
{
    public static void DrawGrid(Canvas canvas, MainViewModel vm, double width, double height)
    {
        canvas.Children.Clear();
        double cx = width / 2.0 - vm.CameraX * vm.CameraZoom;
        double cy = height / 2.0 + vm.CameraY * vm.CameraZoom;
        double step = 50.0 * vm.CameraZoom;
        if (step < 15.0) step *= 4.0;

        var minorPen = new SolidColorBrush(Color.FromArgb(40, 255, 255, 255));
        for (double x = cx % step; x < width; x += step)
        {
            canvas.Children.Add(new Line { X1 = x, Y1 = 0, X2 = x, Y2 = height, Stroke = minorPen, StrokeThickness = 1 });
        }
        for (double y = cy % step; y < height; y += step)
        {
            canvas.Children.Add(new Line { X1 = 0, Y1 = y, X2 = width, Y2 = y, Stroke = minorPen, StrokeThickness = 1 });
        }

        if (cx >= 0 && cx <= width)
        {
            canvas.Children.Add(new Line { X1 = cx, Y1 = 0, X2 = cx, Y2 = height, Stroke = Brushes.ForestGreen, StrokeThickness = 1.5 });
        }
        if (cy >= 0 && cy <= height)
        {
            canvas.Children.Add(new Line { X1 = 0, Y1 = cy, X2 = width, Y2 = cy, Stroke = Brushes.Crimson, StrokeThickness = 1.5 });
        }
    }

    public static void DrawEntities(Canvas canvas, MainViewModel vm, double width, double height)
    {
        canvas.Children.Clear();
        double cx = width / 2.0 - vm.CameraX * vm.CameraZoom;
        double cy = height / 2.0 + vm.CameraY * vm.CameraZoom;

        foreach (var ent in vm.ActiveScene.RootEntities)
        {
            if (!ent.IsActive || !ent.IsVisible) continue;

            double ex = cx + ent.Transform.PositionX * vm.CameraZoom;
            double ey = cy - ent.Transform.PositionY * vm.CameraZoom;
            double ew = Math.Max(24.0, 32.0 * ent.Transform.ScaleX * vm.CameraZoom);
            double eh = Math.Max(24.0, 32.0 * ent.Transform.ScaleY * vm.CameraZoom);

            bool isSelected = (ent == vm.SelectedEntity);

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
            canvas.Children.Add(rect);

            var label = new TextBlock
            {
                Text = $"{ent.IconBadge} {ent.Name}",
                Foreground = isSelected ? Brushes.Gold : Brushes.LightGray,
                FontSize = 11,
                FontWeight = isSelected ? FontWeights.Bold : FontWeights.Normal
            };
            Canvas.SetLeft(label, ex - ew / 2.0);
            Canvas.SetTop(label, ey + eh / 2.0 + 2);
            canvas.Children.Add(label);
        }
    }

    public static void DrawGizmos(Canvas canvas, MainViewModel vm, double width, double height)
    {
        canvas.Children.Clear();
        if (vm.SelectedEntity == null) return;

        var ent = vm.SelectedEntity;
        double cx = width / 2.0 - vm.CameraX * vm.CameraZoom;
        double cy = height / 2.0 + vm.CameraY * vm.CameraZoom;
        double ex = cx + ent.Transform.PositionX * vm.CameraZoom;
        double ey = cy - ent.Transform.PositionY * vm.CameraZoom;

        var light = ent.GetComponent<LightComponent>();
        if (light != null)
        {
            double r = light.Range * vm.CameraZoom;
            var circle = new Ellipse { Width = r * 2, Height = r * 2, Stroke = Brushes.Yellow, StrokeDashArray = new DoubleCollection { 4, 2 }, StrokeThickness = 1.0, Opacity = 0.5 };
            Canvas.SetLeft(circle, ex - r);
            Canvas.SetTop(circle, ey - r);
            canvas.Children.Add(circle);
        }

        var col = ent.GetComponent<ColliderComponent>();
        if (col != null)
        {
            double cw = col.SizeX * vm.CameraZoom;
            double ch = col.SizeY * vm.CameraZoom;
            var box = new Rectangle { Width = cw, Height = ch, Stroke = Brushes.LimeGreen, StrokeThickness = 1.5, Opacity = 0.8 };
            Canvas.SetLeft(box, ex - cw / 2.0);
            Canvas.SetTop(box, ey - ch / 2.0);
            canvas.Children.Add(box);
        }

        double len = 45.0;
        canvas.Children.Add(new Line { X1 = ex, Y1 = ey, X2 = ex + len, Y2 = ey, Stroke = Brushes.Crimson, StrokeThickness = 3 });
        canvas.Children.Add(new Line { X1 = ex, Y1 = ey, X2 = ex, Y2 = ey - len, Stroke = Brushes.LimeGreen, StrokeThickness = 3 });
        var centerBox = new Rectangle { Width = 10, Height = 10, Fill = Brushes.Gold };
        Canvas.SetLeft(centerBox, ex - 5);
        Canvas.SetTop(centerBox, ey - 5);
        canvas.Children.Add(centerBox);
    }

    private static Brush GetEntityBrush(Entity ent)
    {
        if (ent.HasComponent<LightComponent>()) return new SolidColorBrush(Color.FromRgb(240, 200, 80));
        if (ent.HasComponent<CameraComponent>()) return new SolidColorBrush(Color.FromRgb(70, 160, 240));
        if (ent.HasComponent<RigidbodyComponent>()) return new SolidColorBrush(Color.FromRgb(220, 80, 80));
        if (ent.HasComponent<SpriteRendererComponent>()) return new SolidColorBrush(Color.FromRgb(80, 200, 140));
        return new SolidColorBrush(Color.FromRgb(120, 120, 120));
    }
}
