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
        double canvasWidth = canvas.ActualWidth;
        double canvasHeight = canvas.ActualHeight;
        if (canvasWidth <= 0 || canvasHeight <= 0) return;

        if (is3DScene)
        {
            Render3DMode(canvas, scene, hero, canvasWidth, canvasHeight);
            return;
        }

        Render2DMode(
            canvas, scene, hero, arrows, texts, pulseTime,
            level, heroHp, heroMaxHp, gold, ammo, potions, weaponTier,
            isDungeonScene, canvasWidth, canvasHeight);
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
        var (c1, c2, _) = GetBiomeColors(level);
        var bg = new Rectangle { Width = screenWidth, Height = screenHeight, Fill = new SolidColorBrush(c1) };
        canvas.Children.Add(bg);

        double cameraCenterX = screenWidth / 2.0 - hero.Transform.PositionX;
        double cameraCenterY = screenHeight / 2.0 + hero.Transform.PositionY;

        if (isDungeonScene)
        {
            RenderFloorCheckerboard(canvas, cameraCenterX, cameraCenterY, screenWidth, screenHeight, c1, c2);
        }

        foreach (var entity in scene.RootEntities)
        {
            if (!entity.IsActive || entity == hero) continue;
            double entityScreenX = cameraCenterX + entity.Transform.PositionX;
            double entityScreenY = cameraCenterY - entity.Transform.PositionY;
            RenderSceneEntity(canvas, entity, entityScreenX, entityScreenY, pulseTime, isDungeonScene);
        }

        GameSimulationHudRenderer.RenderHeroAvatar(canvas, hero, cameraCenterX, cameraCenterY);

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

    private static void RenderFloorCheckerboard(Canvas canvas, double cx, double cy, double sw, double sh, Color c1, Color c2)
    {
        int startX = (int)((-cx) / 32) - 1;
        int endX = (int)((sw - cx) / 32) + 1;
        int startY = (int)((-cy) / 32) - 1;
        int endY = (int)((sh - cy) / 32) + 1;
        var brush2 = new SolidColorBrush(c2);

        for (int y = startY; y <= endY; y++)
        {
            for (int x = startX; x <= endX; x++)
            {
                if ((x + y) % 2 != 0) continue;
                var tile = new Rectangle { Width = 32, Height = 32, Fill = brush2 };
                Canvas.SetLeft(tile, cx + x * 32);
                Canvas.SetTop(tile, cy + y * 32);
                canvas.Children.Add(tile);
            }
        }
    }

    private static void RenderSceneEntity(Canvas canvas, Entity entity, double sx, double sy, float pulse, bool isDungeon)
    {
        if (entity.Name.Contains("Torch") || entity.HasComponent<LightComponent>())
        {
            var torchGlow = new Ellipse
            {
                Width = 96,
                Height = 96,
                Fill = new RadialGradientBrush(Color.FromArgb(45, 251, 191, 36), Colors.Transparent)
            };
            Canvas.SetLeft(torchGlow, sx - 48);
            Canvas.SetTop(torchGlow, sy - 48);
            canvas.Children.Add(torchGlow);
            return;
        }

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
            var border = new Border
            {
                Width = pw,
                Height = ph,
                Background = isDungeon ? new SolidColorBrush(Color.FromRgb(139, 37, 24)) : new SolidColorBrush(Color.FromRgb(30, 41, 59)),
                BorderBrush = isDungeon ? new SolidColorBrush(Color.FromRgb(45, 12, 8)) : new SolidColorBrush(Color.FromRgb(34, 197, 94)),
                BorderThickness = new Thickness(isDungeon ? 2 : 0, isDungeon ? 2 : 3, isDungeon ? 2 : 0, isDungeon ? 2 : 0)
            };
            Canvas.SetLeft(border, sx - pw / 2.0);
            Canvas.SetTop(border, sy - ph / 2.0);
            canvas.Children.Add(border);
        }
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

    private static (Color, Color, Color) GetBiomeColors(int level) => ((level - 1) / 4) switch
    {
        0 => (Color.FromRgb(24, 27, 34), Color.FromRgb(34, 38, 48), Color.FromRgb(139, 37, 24)),
        1 => (Color.FromRgb(48, 16, 8), Color.FromRgb(64, 24, 12), Color.FromRgb(160, 40, 20)),
        2 => (Color.FromRgb(16, 32, 48), Color.FromRgb(24, 44, 64), Color.FromRgb(48, 96, 140)),
        3 => (Color.FromRgb(16, 36, 16), Color.FromRgb(24, 48, 24), Color.FromRgb(32, 100, 32)),
        _ => (Color.FromRgb(22, 12, 32), Color.FromRgb(32, 18, 44), Color.FromRgb(80, 24, 110))
    };
}
