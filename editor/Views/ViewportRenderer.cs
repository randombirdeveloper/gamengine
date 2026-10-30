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
        while (step < 20.0) step *= 2.0;
        while (step > 100.0) step /= 2.0;

        var minorPen = new SolidColorBrush(Color.FromArgb(25, 255, 255, 255));
        var majorPen = new SolidColorBrush(Color.FromArgb(50, 255, 255, 255));

        int idx = 0;
        for (double x = cx % step; x < width; x += step, idx++)
        {
            canvas.Children.Add(new Line { X1 = x, Y1 = 0, X2 = x, Y2 = height, Stroke = (idx % 4 == 0) ? majorPen : minorPen, StrokeThickness = 1 });
        }
        idx = 0;
        for (double y = cy % step; y < height; y += step, idx++)
        {
            canvas.Children.Add(new Line { X1 = 0, Y1 = y, X2 = width, Y2 = y, Stroke = (idx % 4 == 0) ? majorPen : minorPen, StrokeThickness = 1 });
        }

        if (cx >= 0 && cx <= width)
        {
            canvas.Children.Add(new Line { X1 = cx, Y1 = 0, X2 = cx, Y2 = height, Stroke = new SolidColorBrush(Color.FromRgb(16, 185, 129)), StrokeThickness = 1.5 });
        }
        if (cy >= 0 && cy <= height)
        {
            canvas.Children.Add(new Line { X1 = 0, Y1 = cy, X2 = width, Y2 = cy, Stroke = new SolidColorBrush(Color.FromRgb(239, 68, 68)), StrokeThickness = 1.5 });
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
            bool isSelected = (ent == vm.SelectedEntity);

            if (ent.HasComponent<CameraComponent>())
            {
                DrawCameraEntity(canvas, ent, ex, ey, vm.CameraZoom, isSelected);
            }
            else if (ent.HasComponent<LightComponent>())
            {
                DrawLightEntity(canvas, ent, ex, ey, vm.CameraZoom, isSelected);
            }
            else
            {
                DrawSpriteOrPlatformEntity(canvas, ent, ex, ey, vm.CameraZoom, isSelected);
            }
        }
    }

    private static void DrawCameraEntity(Canvas canvas, Entity ent, double ex, double ey, double zoom, bool isSelected)
    {
        double fw = Math.Clamp(60 * zoom, 40, 100);
        double fh = Math.Clamp(40 * zoom, 25, 70);
        var frustum = new Polygon
        {
            Points = new PointCollection { new(ex, ey), new(ex + fw, ey - fh / 2), new(ex + fw, ey + fh / 2) },
            Fill = new SolidColorBrush(Color.FromArgb(20, 56, 189, 248)),
            Stroke = new SolidColorBrush(Color.FromArgb(100, 56, 189, 248)),
            StrokeThickness = 1,
            StrokeDashArray = new DoubleCollection { 3, 2 }
        };
        canvas.Children.Add(frustum);

        var body = new Border
        {
            Width = 32, Height = 24,
            Background = new SolidColorBrush(Color.FromRgb(30, 41, 59)),
            BorderBrush = isSelected ? Brushes.Gold : new SolidColorBrush(Color.FromRgb(56, 189, 248)),
            BorderThickness = new Thickness(isSelected ? 2 : 1.5),
            CornerRadius = new CornerRadius(3),
            Child = new TextBlock { Text = "📷", FontSize = 12, HorizontalAlignment = HorizontalAlignment.Center, VerticalAlignment = VerticalAlignment.Center },
            Tag = ent
        };
        Canvas.SetLeft(body, ex - 16);
        Canvas.SetTop(body, ey - 12);
        canvas.Children.Add(body);

        DrawLabel(canvas, ent.Name, ex, ey + 16, isSelected);
    }

    private static void DrawLightEntity(Canvas canvas, Entity ent, double ex, double ey, double zoom, bool isSelected)
    {
        var light = ent.GetComponent<LightComponent>();
        if (light?.LightType == "Point")
        {
            double r = Math.Clamp(light.Range * zoom, 30, 160);
            var circle = new Ellipse
            {
                Width = r * 2, Height = r * 2,
                Stroke = new SolidColorBrush(Color.FromArgb(50, 251, 191, 36)),
                Fill = new SolidColorBrush(Color.FromArgb(12, 251, 191, 36)),
                StrokeDashArray = new DoubleCollection { 4, 3 },
                IsHitTestVisible = false
            };
            Canvas.SetLeft(circle, ex - r);
            Canvas.SetTop(circle, ey - r);
            canvas.Children.Add(circle);
        }

        for (int i = 0; i < 8; i++)
        {
            double ang = i * Math.PI / 4.0;
            double x1 = ex + Math.Cos(ang) * 14;
            double y1 = ey + Math.Sin(ang) * 14;
            double x2 = ex + Math.Cos(ang) * 20;
            double y2 = ey + Math.Sin(ang) * 20;
            canvas.Children.Add(new Line { X1 = x1, Y1 = y1, X2 = x2, Y2 = y2, Stroke = new SolidColorBrush(Color.FromRgb(251, 191, 36)), StrokeThickness = 1.5 });
        }

        var disc = new Border
        {
            Width = 26, Height = 26,
            Background = new SolidColorBrush(Color.FromRgb(245, 158, 11)),
            BorderBrush = isSelected ? Brushes.Gold : new SolidColorBrush(Color.FromRgb(254, 240, 138)),
            BorderThickness = new Thickness(isSelected ? 2 : 1.5),
            CornerRadius = new CornerRadius(13),
            Child = new TextBlock { Text = "💡", FontSize = 12, HorizontalAlignment = HorizontalAlignment.Center, VerticalAlignment = VerticalAlignment.Center },
            Tag = ent
        };
        Canvas.SetLeft(disc, ex - 13);
        Canvas.SetTop(disc, ey - 13);
        canvas.Children.Add(disc);

        DrawLabel(canvas, ent.Name, ex, ey + 16, isSelected);
    }

    private static void DrawSpriteOrPlatformEntity(Canvas canvas, Entity ent, double ex, double ey, double zoom, bool isSelected)
    {
        bool isPlatform = ent.Name.Contains("Floor", StringComparison.OrdinalIgnoreCase) ||
                          ent.Name.Contains("Ground", StringComparison.OrdinalIgnoreCase) ||
                          ent.Name.Contains("Platform", StringComparison.OrdinalIgnoreCase);

        double ew = Math.Clamp(32.0 * ent.Transform.ScaleX * zoom, 28.0, 500.0);
        double eh = Math.Clamp(32.0 * ent.Transform.ScaleY * zoom, 16.0, 200.0);

        var container = new Border
        {
            Width = ew, Height = eh,
            CornerRadius = new CornerRadius(3),
            Tag = ent
        };

        if (isPlatform)
        {
            container.Background = new SolidColorBrush(Color.FromRgb(20, 83, 45));
            container.BorderBrush = new SolidColorBrush(Color.FromRgb(34, 197, 94));
            container.BorderThickness = new Thickness(1, 3, 1, 1);
        }
        else
        {
            container.Background = new SolidColorBrush(Color.FromRgb(30, 41, 59));
            container.BorderBrush = isSelected ? Brushes.Gold : new SolidColorBrush(Color.FromRgb(96, 165, 250));
            container.BorderThickness = new Thickness(isSelected ? 2 : 1);
            container.Child = new TextBlock { Text = ent.IconBadge, FontSize = 13, HorizontalAlignment = HorizontalAlignment.Center, VerticalAlignment = VerticalAlignment.Center };
        }

        Canvas.SetLeft(container, ex - ew / 2.0);
        Canvas.SetTop(container, ey - eh / 2.0);
        canvas.Children.Add(container);

        if (isSelected)
        {
            DrawSelectionBox(canvas, ex, ey, ew, eh);
        }

        DrawLabel(canvas, ent.Name, ex, ey + eh / 2.0 + 4, isSelected);
    }

    private static void DrawSelectionBox(Canvas canvas, double ex, double ey, double ew, double eh)
    {
        var box = new Rectangle
        {
            Width = ew + 6, Height = eh + 6,
            Stroke = new SolidColorBrush(Color.FromRgb(0, 168, 255)),
            StrokeThickness = 1.5,
            StrokeDashArray = new DoubleCollection { 3, 2 },
            IsHitTestVisible = false
        };
        Canvas.SetLeft(box, ex - (ew + 6) / 2.0);
        Canvas.SetTop(box, ey - (eh + 6) / 2.0);
        canvas.Children.Add(box);

        double[][] corners = [[-1, -1], [1, -1], [1, 1], [-1, 1]];
        foreach (var c in corners)
        {
            var h = new Rectangle { Width = 6, Height = 6, Fill = Brushes.White, Stroke = new SolidColorBrush(Color.FromRgb(0, 168, 255)), StrokeThickness = 1, IsHitTestVisible = false };
            Canvas.SetLeft(h, ex + c[0] * (ew / 2.0 + 3) - 3);
            Canvas.SetTop(h, ey + c[1] * (eh / 2.0 + 3) - 3);
            canvas.Children.Add(h);
        }
    }

    private static void DrawLabel(Canvas canvas, string name, double x, double y, bool isSelected)
    {
        var border = new Border
        {
            Background = new SolidColorBrush(Color.FromArgb(210, 20, 20, 20)),
            CornerRadius = new CornerRadius(3),
            Padding = new Thickness(5, 2, 5, 2),
            IsHitTestVisible = false
        };
        border.Child = new TextBlock
        {
            Text = name,
            Foreground = isSelected ? Brushes.Gold : new SolidColorBrush(Color.FromRgb(240, 240, 240)),
            FontSize = 10,
            FontWeight = isSelected ? FontWeights.Bold : FontWeights.Normal
        };
        border.Measure(new Size(double.PositiveInfinity, double.PositiveInfinity));
        Canvas.SetLeft(border, x - border.DesiredSize.Width / 2.0);
        Canvas.SetTop(border, y);
        canvas.Children.Add(border);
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

        double len = 48.0;
        var redBrush = new SolidColorBrush(Color.FromRgb(239, 68, 68));
        var greenBrush = new SolidColorBrush(Color.FromRgb(16, 185, 129));

        canvas.Children.Add(new Line { X1 = ex, Y1 = ey, X2 = ex + len, Y2 = ey, Stroke = redBrush, StrokeThickness = 2.5 });
        var arrowX = new Polygon
        {
            Points = new PointCollection { new(ex + len, ey - 5), new(ex + len + 10, ey), new(ex + len, ey + 5) },
            Fill = redBrush
        };
        canvas.Children.Add(arrowX);

        canvas.Children.Add(new Line { X1 = ex, Y1 = ey, X2 = ex, Y2 = ey - len, Stroke = greenBrush, StrokeThickness = 2.5 });
        var arrowY = new Polygon
        {
            Points = new PointCollection { new(ex - 5, ey - len), new(ex, ey - len - 10), new(ex + 5, ey - len) },
            Fill = greenBrush
        };
        canvas.Children.Add(arrowY);

        var quad = new Rectangle
        {
            Width = 14, Height = 14,
            Fill = new SolidColorBrush(Color.FromArgb(80, 56, 189, 248)),
            Stroke = new SolidColorBrush(Color.FromRgb(56, 189, 248)),
            StrokeThickness = 1
        };
        Canvas.SetLeft(quad, ex + 6);
        Canvas.SetTop(quad, ey - 20);
        canvas.Children.Add(quad);

        var center = new Ellipse { Width = 8, Height = 8, Fill = Brushes.White, Stroke = new SolidColorBrush(Color.FromRgb(33, 150, 243)), StrokeThickness = 2 };
        Canvas.SetLeft(center, ex - 4);
        Canvas.SetTop(center, ey - 4);
        canvas.Children.Add(center);
    }
}
