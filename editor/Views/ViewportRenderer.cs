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
    private static readonly Brush WallPulsingBrush = new SolidColorBrush(Color.FromArgb(180, 234, 179, 8));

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
            canvas.Children.Add(new Line { X1 = x, Y1 = 0, X2 = x, Y2 = height, Stroke = (idx % 4 == 0) ? MajorGridBrush : MinorGridBrush, StrokeThickness = 1 });
        idx = 0;
        for (double y = cy % step; y < height; y += step, idx++)
            canvas.Children.Add(new Line { X1 = 0, Y1 = y, X2 = width, Y2 = y, Stroke = (idx % 4 == 0) ? MajorGridBrush : MinorGridBrush, StrokeThickness = 1 });

        if (cx >= 0 && cx <= width) canvas.Children.Add(new Line { X1 = cx, Y1 = 0, X2 = cx, Y2 = height, Stroke = AxisYBrush, StrokeThickness = 1.5 });
        if (cy >= 0 && cy <= height) canvas.Children.Add(new Line { X1 = 0, Y1 = cy, X2 = width, Y2 = cy, Stroke = AxisXBrush, StrokeThickness = 1.5 });
    }

    public static void DrawEntities(Canvas canvas, MainViewModel vm, double width, double height)
    {
        canvas.Children.Clear();
        double cx = width / 2.0 - vm.CameraX * vm.CameraZoom;
        double cy = height / 2.0 + vm.CameraY * vm.CameraZoom;
        bool hasHost = vm.Host != null;

        foreach (var ent in vm.ActiveScene.RootEntities)
        {
            if (!ent.IsActive || !ent.IsVisible) continue;
            double ex = cx + ent.Transform.PositionX * vm.CameraZoom;
            double ey = cy - ent.Transform.PositionY * vm.CameraZoom;
            if (ent.GetComponent<LightComponent>() is LightComponent light && light.LightType == "Point")
            {
                ViewportPostProcess.RenderDynamicShadows(canvas, vm, cx, cy, ent, ex, ey, light.Range * vm.CameraZoom);
            }
        }

        foreach (var ent in vm.ActiveScene.RootEntities)
        {
            if (!ent.IsActive || !ent.IsVisible) continue;
            double ex = cx + ent.Transform.PositionX * vm.CameraZoom;
            double ey = cy - ent.Transform.PositionY * vm.CameraZoom;
            bool isSelected = (ent == vm.SelectedEntity);

            if (ent.HasComponent<CameraComponent>()) DrawCameraEntity(canvas, ent, ex, ey, vm.CameraZoom, isSelected);
            else if (ent.HasComponent<LightComponent>()) DrawLightEntity(canvas, ent, ex, ey, vm.CameraZoom, isSelected);
            else if (ent.HasComponent<Mesh3DComponent>()) DrawMesh3DBadge(canvas, ent, ex, ey, vm.CameraZoom, isSelected);
            else if (ent.HasComponent<DestructibleWallComponent>()) DrawDestructibleWall(canvas, ent, ex, ey, vm.CameraZoom, isSelected);
            else if (ent.HasComponent<ChestComponent>()) DrawChestEntity(canvas, ent, ex, ey, vm.CameraZoom, isSelected);
            else if (ent.HasComponent<EnemyComponent>()) DrawEnemyEntity(canvas, ent, ex, ey, vm.CameraZoom, isSelected);
            else if (ent.HasComponent<GoldPickupComponent>()) DrawGoldEntity(canvas, ent, ex, ey, vm.CameraZoom, isSelected);
            else DrawSpriteOrPlatformEntity(canvas, ent, ex, ey, vm.CameraZoom, isSelected, hasHost);
        }

        ViewportPostProcess.RenderVignette(canvas, width, height);
    }

    private static void DrawMesh3DBadge(Canvas canvas, Entity ent, double ex, double ey, double zoom, bool isSelected)
    {
        double sz = Math.Clamp(36.0 * zoom, 28.0, 100.0);
        var b = new Border
        {
            Width = sz, Height = sz, CornerRadius = new CornerRadius(4),
            Background = new SolidColorBrush(Color.FromRgb(30, 58, 138)),
            BorderBrush = isSelected ? SelectionCyan : new SolidColorBrush(Color.FromRgb(56, 189, 248)),
            BorderThickness = new Thickness(isSelected ? 2 : 1), Tag = ent,
            Child = new TextBlock { Text = "3D", FontSize = 9, FontWeight = FontWeights.Bold, Foreground = Brushes.White, HorizontalAlignment = HorizontalAlignment.Center, VerticalAlignment = VerticalAlignment.Center }
        };
        Canvas.SetLeft(b, ex - sz / 2.0); Canvas.SetTop(b, ey - sz / 2.0);
        canvas.Children.Add(b);
        if (isSelected) { DrawSelectionBox(canvas, ex, ey, sz, sz); DrawLabel(canvas, ent.Name, ex, ey + sz / 2.0 + 6); }
    }

    private static void DrawDestructibleWall(Canvas canvas, Entity ent, double ex, double ey, double zoom, bool isSelected)
    {
        double sz = Math.Clamp(32.0 * zoom, 24.0, 96.0);
        var b = new Border
        {
            Width = sz, Height = sz, CornerRadius = new CornerRadius(3),
            Background = new SolidColorBrush(Color.FromArgb(110, 58, 48, 40)),
            BorderBrush = isSelected ? SelectionCyan : WallPulsingBrush,
            BorderThickness = new Thickness(2), Tag = ent,
            Child = new TextBlock { Text = "WALL", FontSize = 8, FontWeight = FontWeights.Bold, Foreground = new SolidColorBrush(Color.FromRgb(250, 204, 21)), HorizontalAlignment = HorizontalAlignment.Center, VerticalAlignment = VerticalAlignment.Center }
        };
        Canvas.SetLeft(b, ex - sz / 2.0); Canvas.SetTop(b, ey - sz / 2.0);
        canvas.Children.Add(b);
        if (isSelected) { DrawSelectionBox(canvas, ex, ey, sz, sz); DrawLabel(canvas, ent.Name, ex, ey + sz / 2.0 + 6); }
    }

    private static void DrawChestEntity(Canvas canvas, Entity ent, double ex, double ey, double zoom, bool isSelected)
    {
        var comp = ent.GetComponent<ChestComponent>();
        double sz = Math.Clamp(26.0 * zoom, 20.0, 70.0);
        Color c = comp?.ChestType switch { "Golden" => Color.FromRgb(234, 179, 8), "Iron" => Color.FromRgb(148, 163, 184), "Mystic" => Color.FromRgb(168, 85, 247), _ => Color.FromRgb(146, 64, 14) };
        var b = new Border
        {
            Width = sz, Height = sz * 0.8, CornerRadius = new CornerRadius(3),
            Background = new SolidColorBrush(Color.FromArgb(140, c.R, c.G, c.B)),
            BorderBrush = isSelected ? SelectionCyan : new SolidColorBrush(c),
            BorderThickness = new Thickness(1.5), Tag = ent,
            Child = new TextBlock { Text = comp?.RequiresKey == true ? "CHEST*" : "CHEST", FontSize = 7, FontWeight = FontWeights.Bold, Foreground = Brushes.White, HorizontalAlignment = HorizontalAlignment.Center, VerticalAlignment = VerticalAlignment.Center }
        };
        Canvas.SetLeft(b, ex - sz / 2.0); Canvas.SetTop(b, ey - sz * 0.4);
        canvas.Children.Add(b);
        if (isSelected) { DrawSelectionBox(canvas, ex, ey, sz, sz * 0.8); DrawLabel(canvas, ent.Name, ex, ey + sz * 0.4 + 6); }
    }

    private static void DrawEnemyEntity(Canvas canvas, Entity ent, double ex, double ey, double zoom, bool isSelected)
    {
        var comp = ent.GetComponent<EnemyComponent>();
        double sz = Math.Clamp((comp?.EnemyType == "Boss" ? 44.0 : 28.0) * zoom, 22.0, 110.0);
        Color c = comp?.EnemyType switch { "Boss" => Color.FromRgb(220, 38, 38), "Orc" => Color.FromRgb(185, 28, 28), "Archer" => Color.FromRgb(234, 88, 12), "Goblin" => Color.FromRgb(22, 163, 74), _ => Color.FromRgb(156, 163, 175) };
        var b = new Border
        {
            Width = sz, Height = sz, CornerRadius = new CornerRadius(sz / 2.0),
            Background = new SolidColorBrush(Color.FromArgb(140, c.R, c.G, c.B)),
            BorderBrush = isSelected ? SelectionCyan : new SolidColorBrush(c),
            BorderThickness = new Thickness(comp?.EnemyType == "Boss" ? 2.5 : 1.5), Tag = ent,
            Child = new TextBlock { Text = comp?.EnemyType?.Substring(0, Math.Min(3, comp.EnemyType.Length)).ToUpperInvariant() ?? "MOB", FontSize = 7, FontWeight = FontWeights.Bold, Foreground = Brushes.White, HorizontalAlignment = HorizontalAlignment.Center, VerticalAlignment = VerticalAlignment.Center }
        };
        Canvas.SetLeft(b, ex - sz / 2.0); Canvas.SetTop(b, ey - sz / 2.0);
        canvas.Children.Add(b);

        var hpBar = new Border { Width = sz, Height = 3, Background = new SolidColorBrush(Color.FromRgb(40, 40, 40)), CornerRadius = new CornerRadius(1), Child = new Border { HorizontalAlignment = HorizontalAlignment.Left, Width = sz * (comp?.Health ?? 10) / (double)(comp?.MaxHealth ?? 10), Background = new SolidColorBrush(Color.FromRgb(239, 68, 68)) } };
        Canvas.SetLeft(hpBar, ex - sz / 2.0); Canvas.SetTop(hpBar, ey - sz / 2.0 - 6);
        canvas.Children.Add(hpBar);
        if (isSelected) { DrawSelectionBox(canvas, ex, ey, sz, sz); DrawLabel(canvas, ent.Name, ex, ey + sz / 2.0 + 6); }
    }

    private static void DrawGoldEntity(Canvas canvas, Entity ent, double ex, double ey, double zoom, bool isSelected)
    {
        double sz = Math.Clamp(18.0 * zoom, 12.0, 40.0);
        var b = new Border
        {
            Width = sz, Height = sz, CornerRadius = new CornerRadius(sz / 2.0),
            Background = new SolidColorBrush(Color.FromArgb(180, 234, 179, 8)),
            BorderBrush = isSelected ? SelectionCyan : new SolidColorBrush(Color.FromRgb(254, 240, 138)),
            BorderThickness = new Thickness(1), Tag = ent,
            Child = new TextBlock { Text = "$", FontSize = 8, FontWeight = FontWeights.Bold, Foreground = new SolidColorBrush(Color.FromRgb(40, 40, 0)), HorizontalAlignment = HorizontalAlignment.Center, VerticalAlignment = VerticalAlignment.Center }
        };
        Canvas.SetLeft(b, ex - sz / 2.0); Canvas.SetTop(b, ey - sz / 2.0);
        canvas.Children.Add(b);
        if (isSelected) { DrawSelectionBox(canvas, ex, ey, sz, sz); DrawLabel(canvas, ent.Name, ex, ey + sz / 2.0 + 6); }
    }

    private static void DrawCameraEntity(Canvas canvas, Entity ent, double ex, double ey, double zoom, bool isSelected)
    {
        double fw = Math.Clamp(70 * zoom, 40, 110), fh = Math.Clamp(44 * zoom, 26, 75);
        canvas.Children.Add(new Polygon
        {
            Points = [new(ex, ey), new(ex + fw, ey - fh / 2), new(ex + fw, ey + fh / 2)],
            Fill = new SolidColorBrush(Color.FromArgb(12, 56, 189, 248)),
            Stroke = new SolidColorBrush(Color.FromArgb(90, 56, 189, 248)),
            StrokeThickness = 1, StrokeDashArray = [4, 3]
        });
        var badge = new Border
        {
            Width = 28, Height = 22, Background = new SolidColorBrush(Color.FromRgb(26, 32, 44)),
            BorderBrush = isSelected ? SelectionCyan : new SolidColorBrush(Color.FromRgb(56, 189, 248)),
            BorderThickness = new Thickness(isSelected ? 2 : 1), CornerRadius = new CornerRadius(3),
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
            var circle = new Ellipse { Width = r * 2, Height = r * 2, Stroke = new SolidColorBrush(Color.FromArgb(40, 245, 158, 11)), Fill = new SolidColorBrush(Color.FromArgb(10, 245, 158, 11)), StrokeDashArray = [4, 3], IsHitTestVisible = false };
            Canvas.SetLeft(circle, ex - r); Canvas.SetTop(circle, ey - r);
            canvas.Children.Add(circle);
        }
        var badge = new Border
        {
            Width = 24, Height = 24, Background = new SolidColorBrush(Color.FromRgb(40, 30, 15)),
            BorderBrush = isSelected ? SelectionCyan : new SolidColorBrush(Color.FromRgb(245, 158, 11)),
            BorderThickness = new Thickness(isSelected ? 2 : 1), CornerRadius = new CornerRadius(12),
            Child = new TextBlock { Text = "LGT", FontSize = 7, FontWeight = FontWeights.Bold, Foreground = new SolidColorBrush(Color.FromRgb(251, 191, 36)), HorizontalAlignment = HorizontalAlignment.Center, VerticalAlignment = VerticalAlignment.Center },
            Tag = ent
        };
        Canvas.SetLeft(badge, ex - 12); Canvas.SetTop(badge, ey - 12);
        canvas.Children.Add(badge);
        if (isSelected) DrawLabel(canvas, ent.Name, ex, ey + 18);
    }

    private static void DrawSpriteOrPlatformEntity(Canvas canvas, Entity ent, double ex, double ey, double zoom, bool isSelected, bool hasHost)
    {
        var col = ent.GetComponent<ColliderComponent>();
        var sprite = ent.GetComponent<SpriteRendererComponent>();
        bool isPlatform = ent.Name.Contains("Floor", StringComparison.OrdinalIgnoreCase)
            || ent.Name.Contains("Ground", StringComparison.OrdinalIgnoreCase)
            || ent.Name.Contains("Platform", StringComparison.OrdinalIgnoreCase)
            || ent.Name.Contains("Wall", StringComparison.OrdinalIgnoreCase)
            || (sprite?.TexturePath?.Contains("tiles", StringComparison.OrdinalIgnoreCase) ?? false)
            || (sprite?.TexturePath?.Contains("wall", StringComparison.OrdinalIgnoreCase) ?? false);
        double baseW = (col != null && col.SizeX > 32.0f) ? col.SizeX : (col?.SizeX ?? 32.0f) * Math.Max(0.2, ent.Transform.ScaleX);
        double baseH = (col != null && col.SizeY > 32.0f) ? col.SizeY : (col?.SizeY ?? 32.0f) * Math.Max(0.2, ent.Transform.ScaleY);
        double ew = Math.Clamp(baseW * zoom, 20.0, 800.0);
        double eh = Math.Clamp(baseH * zoom, 16.0, 400.0);
        var container = new Border { Width = ew, Height = eh, CornerRadius = new CornerRadius(3), Tag = ent };
        byte alpha = (byte)(hasHost ? 56 : 190);

        if (isPlatform)
        {
            container.Background = new SolidColorBrush(Color.FromArgb(alpha, 24, 32, 44));
            container.BorderBrush = isSelected ? SelectionCyan : new SolidColorBrush(Color.FromRgb(45, 58, 76));
            container.BorderThickness = new Thickness(isSelected ? 2 : 1);
            container.Child = new Border { Height = 3, Background = new SolidColorBrush(Color.FromRgb(34, 197, 94)), VerticalAlignment = VerticalAlignment.Top, CornerRadius = new CornerRadius(2, 2, 0, 0) };
        }
        else
        {
            bool isPlayer = ent.Tag == "Player" || ent.Name.Contains("Player", StringComparison.OrdinalIgnoreCase) || ent.Name.Contains("Hero", StringComparison.OrdinalIgnoreCase) || ent.Name.Contains("Mario", StringComparison.OrdinalIgnoreCase);
            (string badgeText, Color defaultBg) = ResolveSpecialBadgeAndColor(ent.Name, isPlayer, ent.IconBadge);
            Color bg = Color.FromArgb(alpha, defaultBg.R, defaultBg.G, defaultBg.B);
            if (sprite != null && !string.IsNullOrEmpty(sprite.ColorHex) && !string.Equals(sprite.ColorHex, "#FFFFFF", StringComparison.OrdinalIgnoreCase))
            {
                try { var c = (Color)ColorConverter.ConvertFromString(sprite.ColorHex); bg = Color.FromArgb(alpha, c.R, c.G, c.B); } catch { }
            }
            container.Background = new SolidColorBrush(bg);
            container.BorderBrush = isSelected ? SelectionCyan : (isPlayer ? new SolidColorBrush(Color.FromRgb(96, 165, 250)) : new SolidColorBrush(Color.FromRgb(100, 116, 139)));
            container.BorderThickness = new Thickness(isSelected ? 2 : 1);
            container.Child = new TextBlock { Text = badgeText, FontSize = 8.5, FontWeight = FontWeights.Bold, Foreground = Brushes.White, HorizontalAlignment = HorizontalAlignment.Center, VerticalAlignment = VerticalAlignment.Center };
        }

        Canvas.SetLeft(container, ex - ew / 2.0); Canvas.SetTop(container, ey - eh / 2.0);
        canvas.Children.Add(container);
        if (isSelected) { DrawSelectionBox(canvas, ex, ey, ew, eh); DrawLabel(canvas, ent.Name, ex, ey + eh / 2.0 + 6); }
    }

    private static (string, Color) ResolveSpecialBadgeAndColor(string name, bool isPlayer, string fallbackBadge)
    {
        if (isPlayer) return ("HERO", Color.FromRgb(37, 99, 235));
        if (name.Contains("QuestionBlock", StringComparison.OrdinalIgnoreCase)) return ("?", Color.FromRgb(245, 158, 11));
        if (name.Contains("BrickBlock", StringComparison.OrdinalIgnoreCase)) return ("BRK", Color.FromRgb(180, 83, 9));
        if (name.Contains("Pipe", StringComparison.OrdinalIgnoreCase)) return ("PIPE", Color.FromRgb(22, 163, 74));
        if (name.Contains("Spring", StringComparison.OrdinalIgnoreCase)) return ("SPR", Color.FromRgb(236, 72, 153));
        if (name.Contains("Spike", StringComparison.OrdinalIgnoreCase) || name.Contains("Trap", StringComparison.OrdinalIgnoreCase)) return ("TRAP", Color.FromRgb(220, 38, 38));
        if (name.Contains("Lava", StringComparison.OrdinalIgnoreCase)) return ("LAVA", Color.FromRgb(234, 88, 12));
        if (name.Contains("Checkpoint", StringComparison.OrdinalIgnoreCase)) return ("CHK", Color.FromRgb(34, 197, 94));
        if (name.Contains("Flagpole", StringComparison.OrdinalIgnoreCase)) return ("GOAL", Color.FromRgb(234, 179, 8));
        if (name.Contains("Castle", StringComparison.OrdinalIgnoreCase)) return ("CSTL", Color.FromRgb(100, 116, 139));
        if (name.Contains("Shrine", StringComparison.OrdinalIgnoreCase)) return ("SHRN", Color.FromRgb(14, 165, 233));
        if (name.Contains("Anvil", StringComparison.OrdinalIgnoreCase)) return ("ANVL", Color.FromRgb(249, 115, 22));
        if (name.Contains("Portal", StringComparison.OrdinalIgnoreCase)) return ("EXIT", Color.FromRgb(168, 85, 247));
        return (fallbackBadge, Color.FromRgb(30, 41, 59));
    }

    private static void DrawSelectionBox(Canvas canvas, double ex, double ey, double ew, double eh)
    {
        var box = new Rectangle { Width = ew + 6, Height = eh + 6, Stroke = SelectionCyan, StrokeThickness = 1.2, StrokeDashArray = [3, 2], IsHitTestVisible = false };
        Canvas.SetLeft(box, ex - (ew + 6) / 2.0); Canvas.SetTop(box, ey - (eh + 6) / 2.0);
        canvas.Children.Add(box);
    }

    private static void DrawLabel(Canvas canvas, string name, double x, double y)
    {
        var border = new Border
        {
            Background = new SolidColorBrush(Color.FromArgb(230, 20, 20, 24)), BorderBrush = new SolidColorBrush(Color.FromRgb(63, 63, 70)),
            BorderThickness = new Thickness(1), CornerRadius = new CornerRadius(3), Padding = new Thickness(7, 2, 7, 2), IsHitTestVisible = false,
            Child = new TextBlock { Text = name, Foreground = Brushes.White, FontSize = 10, FontWeight = FontWeights.SemiBold }
        };
        border.Measure(new Size(double.PositiveInfinity, double.PositiveInfinity));
        Canvas.SetLeft(border, x - border.DesiredSize.Width / 2.0); Canvas.SetTop(border, y);
        canvas.Children.Add(border);
    }
}
