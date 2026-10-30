using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Shapes;
using GameEngine.Editor.Models;
using GameEngine.Editor.Views;

namespace GameEngine.Editor.Services;

public static class GameSimulationRenderer
{
    public static void Render(
        Canvas canvas,
        Scene scene,
        Entity hero,
        List<SimArrow> arrows,
        List<SimFloatText> texts,
        float pulseTime,
        int level,
        int heroHp,
        int heroMaxHp,
        int gold,
        int ammo,
        int potions,
        int weaponTier,
        bool is3DScene,
        bool isDungeonScene)
    {
        canvas.Children.Clear();
        double screenWidth = canvas.ActualWidth;
        double screenHeight = canvas.ActualHeight;
        if (screenWidth <= 0 || screenHeight <= 0) return;

        if (is3DScene)
        {
            Render3DMode(canvas, scene, hero, screenWidth, screenHeight);
            return;
        }

        Render2DMode(
            canvas, scene, hero, arrows, texts, pulseTime,
            level, heroHp, heroMaxHp, gold, ammo, potions, weaponTier,
            isDungeonScene, screenWidth, screenHeight);
    }

    private static void Render3DMode(Canvas canvas, Scene scene, Entity hero, double screenWidth, double screenHeight)
    {
        var cameraPosition = new System.Numerics.Vector3(
            hero.Transform.PositionX, hero.Transform.PositionY + 3.0f, hero.Transform.PositionZ - 8.0f);
        Mesh3DRenderer.Render3DScene(canvas, scene, cameraPosition, 0.0f, 15.0f, 60.0f, screenWidth, screenHeight, null);
        var hudBorder = new Border
        {
            Background = new SolidColorBrush(Color.FromArgb(210, 15, 23, 42)),
            CornerRadius = new CornerRadius(6),
            Padding = new Thickness(12, 6, 12, 6),
            Margin = new Thickness(10)
        };
        hudBorder.Child = new TextBlock
        {
            Text = $"[3D LIVE GAMEPLAY] 60 FPS | Cam: ({hero.Transform.PositionX:F1}, {hero.Transform.PositionY:F1}, {hero.Transform.PositionZ:F1})",
            Foreground = Brushes.LightSkyBlue,
            FontSize = 11,
            FontWeight = FontWeights.Bold
        };
        Canvas.SetLeft(hudBorder, 10);
        Canvas.SetTop(hudBorder, 10);
        canvas.Children.Add(hudBorder);
    }

    private static void Render2DMode(
        Canvas canvas,
        Scene scene,
        Entity hero,
        List<SimArrow> arrows,
        List<SimFloatText> texts,
        float pulseTime,
        int level,
        int heroHp,
        int heroMaxHp,
        int gold,
        int ammo,
        int potions,
        int weaponTier,
        bool isDungeonScene,
        double screenWidth,
        double screenHeight)
    {
        var blackBg = new Rectangle { Width = screenWidth, Height = screenHeight, Fill = new SolidColorBrush(Color.FromRgb(7, 5, 9)) };
        canvas.Children.Add(blackBg);

        double cameraCenterX = screenWidth / 2.0 - hero.Transform.PositionX;
        double cameraCenterY = screenHeight / 2.0 + hero.Transform.PositionY;

        if (isDungeonScene)
        {
            RenderFloorCheckerboard(canvas, cameraCenterX, cameraCenterY, screenWidth, screenHeight, level);
        }

        foreach (var entity in scene.RootEntities)
        {
            if (!entity.IsActive || entity == hero) continue;
            double entityScreenX = cameraCenterX + entity.Transform.PositionX;
            double entityScreenY = cameraCenterY - entity.Transform.PositionY;
            RenderSceneEntity(canvas, entity, entityScreenX, entityScreenY, pulseTime, isDungeonScene);
        }

        GameSimulationHudRenderer.RenderHeroAvatar(canvas, hero, cameraCenterX, cameraCenterY);

        if (isDungeonScene)
        {
            RenderTorchRadialLighting(canvas, screenWidth, screenHeight);
        }

        foreach (var arrow in arrows)
        {
            var arrowElement = new Ellipse { Width = 6, Height = 6, Fill = Brushes.Yellow };
            Canvas.SetLeft(arrowElement, cameraCenterX + arrow.X - 3);
            Canvas.SetTop(arrowElement, cameraCenterY - arrow.Y - 3);
            canvas.Children.Add(arrowElement);
        }

        foreach (var floatingText in texts)
        {
            var textBlock = new TextBlock { Text = floatingText.Text, Foreground = floatingText.Color, FontWeight = FontWeights.Bold, FontSize = 11 };
            Canvas.SetLeft(textBlock, cameraCenterX + floatingText.X - 20);
            Canvas.SetTop(textBlock, cameraCenterY - floatingText.Y);
            canvas.Children.Add(textBlock);
        }

        GameSimulationHudRenderer.RenderHud(
            canvas, hero, level, heroHp, heroMaxHp, gold, ammo, potions, weaponTier,
            isDungeonScene, screenWidth, screenHeight);
    }

    private static void RenderFloorCheckerboard(Canvas canvas, double cx, double cy, double sw, double sh, int level)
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

    private static void RenderTorchRadialLighting(Canvas canvas, double sw, double sh)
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

    private static void RenderSceneEntity(Canvas canvas, Entity entity, double sx, double sy, float pulse, bool isDungeon)
    {
        if (entity.Name.Contains("Portal"))
        {
            byte glow = (byte)(180 + MathF.Sin(pulse) * 60);
            var portal = new Ellipse
            {
                Width = 44,
                Height = 44,
                Fill = new SolidColorBrush(Color.FromArgb(glow, 56, 189, 248)),
                Stroke = new SolidColorBrush(Color.FromRgb(245, 158, 11)),
                StrokeThickness = 3
            };
            Canvas.SetLeft(portal, sx - 22);
            Canvas.SetTop(portal, sy - 22);
            canvas.Children.Add(portal);
            return;
        }

        var wallComp = entity.GetComponent<DestructibleWallComponent>();
        if (wallComp != null && wallComp.Health > 0)
        {
            byte glowValue = (byte)(160 + MathF.Sin(pulse) * 80);
            var wallBorder = new Border { Width = 32, Height = 32, Background = new SolidColorBrush(Color.FromArgb(glowValue, 217, 119, 6)), BorderBrush = Brushes.Gold, BorderThickness = new Thickness(2), CornerRadius = new CornerRadius(2) };
            Canvas.SetLeft(wallBorder, sx - 16);
            Canvas.SetTop(wallBorder, sy - 16);
            canvas.Children.Add(wallBorder);
            return;
        }

        var chestComp = entity.GetComponent<ChestComponent>();
        if (chestComp != null)
        {
            var chest = new Border { Width = 26, Height = 20, Background = chestComp.IsOpened ? Brushes.SlateGray : new SolidColorBrush(Color.FromRgb(180, 83, 9)), BorderBrush = new SolidColorBrush(Color.FromRgb(245, 158, 11)), BorderThickness = new Thickness(2), CornerRadius = new CornerRadius(2) };
            Canvas.SetLeft(chest, sx - 13);
            Canvas.SetTop(chest, sy - 10);
            canvas.Children.Add(chest);
            return;
        }

        var enemyComp = entity.GetComponent<EnemyComponent>();
        if (enemyComp != null && enemyComp.Health > 0)
        {
            RenderEnemySprite(canvas, enemyComp, sx, sy);
            return;
        }

        var col = entity.GetComponent<ColliderComponent>();
        if (col != null || entity.Name.Contains("Wall") || entity.Name.Contains("Floor"))
        {
            float pw = (col?.SizeX ?? 120.0f) * MathF.Max(0.1f, entity.Transform.ScaleX);
            float ph = (col?.SizeY ?? 32.0f) * MathF.Max(0.1f, entity.Transform.ScaleY);
            RenderBrickWallBlock(canvas, sx, sy, pw, ph);
        }
    }

    private static void RenderBrickWallBlock(Canvas canvas, double sx, double sy, float width, float height)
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

    private static void RenderEnemySprite(Canvas canvas, EnemyComponent enemy, double sx, double sy)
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
