using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Shapes;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public static class DungeonBlockRenderer
{
    public static void RenderFloorCheckerboard(Canvas canvas, double cx, double cy, double sw, double sh, int level)
    {
        int minX = (int)((-cx) / 32) - 1;
        int maxX = (int)((sw - cx) / 32) + 1;
        int minY = (int)((-cy) / 32) - 1;
        int maxY = (int)((sh - cy) / 32) + 1;

        var brush1 = new SolidColorBrush(Color.FromRgb(25, 27, 34));
        var brush2 = new SolidColorBrush(Color.FromRgb(36, 39, 49));

        for (int y = minY; y <= maxY; y++)
        {
            for (int x = minX; x <= maxX; x++)
            {
                var tile = new Rectangle
                {
                    Width = 32,
                    Height = 32,
                    Fill = ((x + y) % 2 == 0) ? brush1 : brush2
                };
                Canvas.SetLeft(tile, cx + x * 32);
                Canvas.SetTop(tile, cy + y * 32);
                canvas.Children.Add(tile);
            }
        }
    }

    public static void RenderTorchRadialLighting(Canvas canvas, double sw, double sh)
    {
        var gradient = new RadialGradientBrush
        {
            Center = new Point(0.5, 0.5),
            GradientOrigin = new Point(0.5, 0.5),
            RadiusX = 0.5,
            RadiusY = 0.5
        };
        gradient.GradientStops.Add(new GradientStop(Color.FromArgb(0, 0, 0, 0), 0.0));
        gradient.GradientStops.Add(new GradientStop(Color.FromArgb(40, 0, 0, 0), 0.4));
        gradient.GradientStops.Add(new GradientStop(Color.FromArgb(160, 0, 0, 0), 0.75));
        gradient.GradientStops.Add(new GradientStop(Color.FromArgb(235, 5, 3, 7), 1.0));

        var vignette = new Rectangle
        {
            Width = sw,
            Height = sh,
            Fill = gradient,
            IsHitTestVisible = false
        };
        Canvas.SetLeft(vignette, 0);
        Canvas.SetTop(vignette, 0);
        canvas.Children.Add(vignette);
    }

    public static void RenderBrickWallBlock(Canvas canvas, double sx, double sy, float width, float height)
    {
        var wallContainer = new Canvas { Width = width, Height = height, ClipToBounds = true };
        int tilesX = (int)MathF.Ceiling(width / 32.0f);
        int tilesY = (int)MathF.Ceiling(height / 32.0f);

        var brickBrush = new SolidColorBrush(Color.FromRgb(140, 46, 34));
        var mortarBrush = new SolidColorBrush(Color.FromRgb(43, 13, 10));
        var highlightBrush = new SolidColorBrush(Color.FromRgb(171, 60, 46));

        for (int ty = 0; ty < tilesY; ty++)
        {
            for (int tx = 0; tx < tilesX; tx++)
            {
                double bx = tx * 32;
                double by = ty * 32;
                var baseRect = new Rectangle { Width = 32, Height = 32, Fill = brickBrush };
                Canvas.SetLeft(baseRect, bx);
                Canvas.SetTop(baseRect, by);
                wallContainer.Children.Add(baseRect);

                var horizMortar = new Rectangle { Width = 32, Height = 2, Fill = mortarBrush };
                Canvas.SetLeft(horizMortar, bx);
                Canvas.SetTop(horizMortar, by + 15);
                wallContainer.Children.Add(horizMortar);

                var topVertMortar = new Rectangle { Width = 2, Height = 15, Fill = mortarBrush };
                Canvas.SetLeft(topVertMortar, bx + 15);
                Canvas.SetTop(topVertMortar, by);
                wallContainer.Children.Add(topVertMortar);

                var botLeftMortar = new Rectangle { Width = 1, Height = 15, Fill = mortarBrush };
                Canvas.SetLeft(botLeftMortar, bx);
                Canvas.SetTop(botLeftMortar, by + 17);
                wallContainer.Children.Add(botLeftMortar);

                var botRightMortar = new Rectangle { Width = 1, Height = 15, Fill = mortarBrush };
                Canvas.SetLeft(botRightMortar, bx + 31);
                Canvas.SetTop(botRightMortar, by + 17);
                wallContainer.Children.Add(botRightMortar);

                var highlight = new Rectangle { Width = 32, Height = 1, Fill = highlightBrush };
                Canvas.SetLeft(highlight, bx);
                Canvas.SetTop(highlight, by);
                wallContainer.Children.Add(highlight);
            }
        }

        Canvas.SetLeft(wallContainer, sx - width / 2.0);
        Canvas.SetTop(wallContainer, sy - height / 2.0);
        canvas.Children.Add(wallContainer);
    }

    public static void RenderDungeonEnemySprite(Canvas canvas, EnemyComponent enemy, double sx, double sy)
    {
        bool isBoss = enemy.EnemyType.Equals("Boss", StringComparison.OrdinalIgnoreCase);
        double size = isBoss ? 38 : 28;
        Color color = enemy.EnemyType.ToLowerInvariant() switch
        {
            "goblin" => Color.FromRgb(34, 197, 94),
            "skeleton" => Color.FromRgb(241, 245, 249),
            "orc" => Color.FromRgb(194, 65, 12),
            "archer" => Color.FromRgb(168, 85, 247),
            _ => Color.FromRgb(220, 38, 38)
        };
        var body = new Ellipse
        {
            Width = size,
            Height = size,
            Fill = new SolidColorBrush(color),
            Stroke = isBoss ? new SolidColorBrush(Color.FromRgb(245, 158, 11)) : Brushes.Black,
            StrokeThickness = isBoss ? 3 : 1.5
        };
        Canvas.SetLeft(body, sx - size / 2.0);
        Canvas.SetTop(body, sy - size / 2.0);
        canvas.Children.Add(body);
    }
}
