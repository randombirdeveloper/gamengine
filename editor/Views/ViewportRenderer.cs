using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Shapes;
using GameEngine.Editor.Models;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Views;

public static class ViewportRenderer
{
    private static readonly Brush MinorGridBrush = new SolidColorBrush(Color.FromArgb(14, 255, 255, 255));
    private static readonly Brush MajorGridBrush = new SolidColorBrush(Color.FromArgb(28, 255, 255, 255));
    private static readonly Brush AxisXBrush = new SolidColorBrush(Color.FromArgb(90, 239, 68, 68));
    private static readonly Brush AxisYBrush = new SolidColorBrush(Color.FromArgb(90, 16, 185, 129));
    private static readonly Brush SelectionCyan = new SolidColorBrush(Color.FromRgb(56, 189, 248));
    private static readonly Brush PlatformBodyBrush = new SolidColorBrush(Color.FromRgb(24, 32, 44));
    private static readonly Brush PlatformBorderBrush = new SolidColorBrush(Color.FromRgb(45, 58, 76));
    private static readonly Brush PlatformCapBrush = new SolidColorBrush(Color.FromRgb(34, 197, 94));
    private static readonly Brush PlayerBodyBrush = new SolidColorBrush(Color.FromRgb(37, 99, 235));
    private static readonly Brush PlayerBorderBrush = new SolidColorBrush(Color.FromRgb(96, 165, 250));

    public static void DrawGrid(Canvas canvas, MainViewModel vm, double width, double height)
    {
        canvas.Children.Clear();
        double cx = width / 2.0 - vm.CameraX * vm.CameraZoom;
        double cy = height / 2.0 + vm.CameraY * vm.CameraZoom;
        double step = 50.0 * vm.CameraZoom;
        while (step < 20.0) step *= 2.0;
        while (step > 100.0) step /= 2.0;

        int idx = 0;
        for (double x = cx % step; x < width; x += step, idx++)
        {
            canvas.Children.Add(new Line { X1 = x, Y1 = 0, X2 = x, Y2 = height, Stroke = (idx % 4 == 0) ? MajorGridBrush : MinorGridBrush, StrokeThickness = 1 });
        }
        idx = 0;
        for (double y = cy % step; y < height; y += step, idx++)
        {
            canvas.Children.Add(new Line { X1 = 0, Y1 = y, X2 = width, Y2 = y, Stroke = (idx % 4 == 0) ? MajorGridBrush : MinorGridBrush, StrokeThickness = 1 });
        }

        if (cx >= 0 && cx <= width) canvas.Children.Add(new Line { X1 = cx, Y1 = 0, X2 = cx, Y2 = height, Stroke = AxisYBrush, StrokeThickness = 1.5 });
        if (cy >= 0 && cy <= height) canvas.Children.Add(new Line { X1 = 0, Y1 = cy, X2 = width, Y2 = cy, Stroke = AxisXBrush, StrokeThickness = 1.5 });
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

            if (ent.HasComponent<CameraComponent>()) DrawCameraEntity(canvas, ent, ex, ey, vm.CameraZoom, isSelected);
            else if (ent.HasComponent<LightComponent>()) DrawLightEntity(canvas, ent, ex, ey, vm.CameraZoom, isSelected);
            else DrawSpriteOrPlatformEntity(canvas, ent, ex, ey, vm.CameraZoom, isSelected);
        }
    }

    private static void DrawCameraEntity(Canvas canvas, Entity ent, double ex, double ey, double zoom, bool isSelected)
    {
        double fw = Math.Clamp(70 * zoom, 40, 110), fh = Math.Clamp(44 * zoom, 26, 75);
        canvas.Children.Add(new Polygon
        {
            Points = [new(ex, ey), new(ex + fw, ey - fh / 2), new(ex + fw, ey + fh / 2)],
            Fill = new SolidColorBrush(Color.FromArgb(12, 56, 189, 248)),
            Stroke = new SolidColorBrush(Color.FromArgb(90, 56, 189, 248)),
            StrokeThickness = 1,
            StrokeDashArray = [4, 3]
        });

        var badge = new Border
        {
            Width = 28, Height = 22,
            Background = new SolidColorBrush(Color.FromRgb(26, 32, 44)),
            BorderBrush = isSelected ? SelectionCyan : new SolidColorBrush(Color.FromRgb(56, 189, 248)),
            BorderThickness = new Thickness(isSelected ? 2 : 1),
            CornerRadius = new CornerRadius(3),
            Child = new TextBlock { Text = "CAM", FontSize = 8, FontWeight = FontWeights.Bold, Foreground = new SolidColorBrush(Color.FromRgb(56, 189, 248)), HorizontalAlignment = HorizontalAlignment.Center, VerticalAlignment = VerticalAlignment.Center },
            Tag = ent
        };
        Canvas.SetLeft(badge, ex - 14); Canvas.SetTop(badge, ey - 11);
        canvas.Children.Add(badge);
        if (isSelected) DrawLabel(canvas, ent.Name, ex, ey + 18);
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
                Stroke = new SolidColorBrush(Color.FromArgb(40, 245, 158, 11)),
                Fill = new SolidColorBrush(Color.FromArgb(10, 245, 158, 11)),
                StrokeDashArray = [4, 3],
                IsHitTestVisible = false
            };
            Canvas.SetLeft(circle, ex - r); Canvas.SetTop(circle, ey - r);
            canvas.Children.Add(circle);
        }

        var badge = new Border
        {
            Width = 24, Height = 24,
            Background = new SolidColorBrush(Color.FromRgb(40, 30, 15)),
            BorderBrush = isSelected ? SelectionCyan : new SolidColorBrush(Color.FromRgb(245, 158, 11)),
            BorderThickness = new Thickness(isSelected ? 2 : 1),
            CornerRadius = new CornerRadius(12),
            Child = new TextBlock { Text = "LGT", FontSize = 7, FontWeight = FontWeights.Bold, Foreground = new SolidColorBrush(Color.FromRgb(251, 191, 36)), HorizontalAlignment = HorizontalAlignment.Center, VerticalAlignment = VerticalAlignment.Center },
            Tag = ent
        };
        Canvas.SetLeft(badge, ex - 12); Canvas.SetTop(badge, ey - 12);
        canvas.Children.Add(badge);
        if (isSelected) DrawLabel(canvas, ent.Name, ex, ey + 18);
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
            container.Background = PlatformBodyBrush;
            container.BorderBrush = PlatformBorderBrush;
            container.BorderThickness = new Thickness(1);
            var cap = new Border
            {
                Height = 3,
                Background = PlatformCapBrush,
                VerticalAlignment = VerticalAlignment.Top,
                CornerRadius = new CornerRadius(2, 2, 0, 0)
            };
            container.Child = cap;
        }
        else
        {
            bool isPlayer = ent.Name.Contains("Player", StringComparison.OrdinalIgnoreCase);
            container.Background = isPlayer ? PlayerBodyBrush : new SolidColorBrush(Color.FromRgb(30, 41, 59));
            container.BorderBrush = isSelected ? SelectionCyan : (isPlayer ? PlayerBorderBrush : new SolidColorBrush(Color.FromRgb(71, 85, 105)));
            container.BorderThickness = new Thickness(isSelected ? 2 : 1);
            container.Child = new TextBlock
            {
                Text = isPlayer ? "PLAYER" : ent.IconBadge,
                FontSize = 9,
                FontWeight = FontWeights.SemiBold,
                Foreground = Brushes.White,
                HorizontalAlignment = HorizontalAlignment.Center,
                VerticalAlignment = VerticalAlignment.Center
            };
        }

        Canvas.SetLeft(container, ex - ew / 2.0);
        Canvas.SetTop(container, ey - eh / 2.0);
        canvas.Children.Add(container);

        if (isSelected)
        {
            DrawSelectionBox(canvas, ex, ey, ew, eh);
            DrawLabel(canvas, ent.Name, ex, ey + eh / 2.0 + 6);
        }
    }

    private static void DrawSelectionBox(Canvas canvas, double ex, double ey, double ew, double eh)
    {
        var box = new Rectangle
        {
            Width = ew + 6, Height = eh + 6,
            Stroke = SelectionCyan,
            StrokeThickness = 1.2,
            StrokeDashArray = [3, 2],
            IsHitTestVisible = false
        };
        Canvas.SetLeft(box, ex - (ew + 6) / 2.0);
        Canvas.SetTop(box, ey - (eh + 6) / 2.0);
        canvas.Children.Add(box);

        double[][] corners = [[-1, -1], [1, -1], [1, 1], [-1, 1]];
        foreach (var c in corners)
        {
            var h = new Rectangle { Width = 6, Height = 6, Fill = Brushes.White, Stroke = SelectionCyan, StrokeThickness = 1, IsHitTestVisible = false };
            Canvas.SetLeft(h, ex + c[0] * (ew / 2.0 + 3) - 3);
            Canvas.SetTop(h, ey + c[1] * (eh / 2.0 + 3) - 3);
            canvas.Children.Add(h);
        }
    }

    private static void DrawLabel(Canvas canvas, string name, double x, double y)
    {
        var border = new Border
        {
            Background = new SolidColorBrush(Color.FromArgb(230, 20, 20, 24)),
            BorderBrush = new SolidColorBrush(Color.FromRgb(63, 63, 70)),
            BorderThickness = new Thickness(1),
            CornerRadius = new CornerRadius(3),
            Padding = new Thickness(7, 2, 7, 2),
            IsHitTestVisible = false
        };
        border.Child = new TextBlock
        {
            Text = name,
            Foreground = Brushes.White,
            FontSize = 10,
            FontWeight = FontWeights.SemiBold
        };
        border.Measure(new Size(double.PositiveInfinity, double.PositiveInfinity));
        Canvas.SetLeft(border, x - border.DesiredSize.Width / 2.0);
        Canvas.SetTop(border, y);
        canvas.Children.Add(border);
    }
}