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
            canvas,
            scene,
            hero,
            arrows,
            texts,
            pulseTime,
            level,
            heroHp,
            heroMaxHp,
            gold,
            ammo,
            isDungeonScene,
            canvasWidth,
            canvasHeight);
    }

    private static void Render3DMode(Canvas canvas, Scene scene, Entity hero, double screenWidth, double screenHeight)
    {
        var cameraPosition = new System.Numerics.Vector3(
            hero.Transform.PositionX,
            hero.Transform.PositionY + 3.0f,
            hero.Transform.PositionZ - 8.0f);
        Mesh3DRenderer.Render3DScene(canvas, scene, cameraPosition, 0.0f, 15.0f, 60.0f, screenWidth, screenHeight, null);
        var hudBorder = new Border
        {
            Background = new SolidColorBrush(Color.FromArgb(210, 15, 23, 42)),
            CornerRadius = new CornerRadius(6),
            Padding = new Thickness(12, 6, 12, 6),
            Margin = new Thickness(10)
        };
        var hudText = new TextBlock
        {
            Text = $"[3D LIVE GAMEPLAY] 60 FPS | Cam: ({hero.Transform.PositionX:F1}, {hero.Transform.PositionY:F1}, {hero.Transform.PositionZ:F1}) | WASD: Move | Space/Shift: Elevate",
            Foreground = Brushes.LightSkyBlue,
            FontSize = 11,
            FontWeight = FontWeights.Bold
        };
        hudBorder.Child = hudText;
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
        bool isDungeonScene,
        double screenWidth,
        double screenHeight)
    {
        var backgroundRect = new Rectangle
        {
            Width = screenWidth,
            Height = screenHeight,
            Fill = new SolidColorBrush(Color.FromRgb(15, 23, 42))
        };
        canvas.Children.Add(backgroundRect);

        double cameraCenterX = screenWidth / 2.0 - hero.Transform.PositionX;
        double cameraCenterY = screenHeight / 2.0 + hero.Transform.PositionY;

        foreach (var entity in scene.RootEntities)
        {
            if (!entity.IsActive || entity == hero) continue;
            double entityScreenX = cameraCenterX + entity.Transform.PositionX;
            double entityScreenY = cameraCenterY - entity.Transform.PositionY;
            RenderSceneEntity(canvas, entity, entityScreenX, entityScreenY, pulseTime);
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
            var textBlock = new TextBlock
            {
                Text = floatingText.Text,
                Foreground = floatingText.Color,
                FontWeight = FontWeights.Bold,
                FontSize = 11
            };
            Canvas.SetLeft(textBlock, cameraCenterX + floatingText.X - 20);
            Canvas.SetTop(textBlock, cameraCenterY - floatingText.Y);
            canvas.Children.Add(textBlock);
        }

        GameSimulationHudRenderer.RenderHud(canvas, hero, level, heroHp, heroMaxHp, gold, ammo, isDungeonScene);
    }

    private static void RenderSceneEntity(Canvas canvas, Entity entity, double screenX, double screenY, float pulseTime)
    {
        var wallComponent = entity.GetComponent<DestructibleWallComponent>();
        if (wallComponent != null && wallComponent.Health > 0)
        {
            byte glowValue = (byte)(160 + MathF.Sin(pulseTime) * 80);
            var wallBorder = new Border
            {
                Width = 32,
                Height = 32,
                Background = new SolidColorBrush(Color.FromArgb(glowValue, 234, 179, 8)),
                BorderBrush = Brushes.Gold,
                BorderThickness = new Thickness(2),
                CornerRadius = new CornerRadius(2)
            };
            Canvas.SetLeft(wallBorder, screenX - 16);
            Canvas.SetTop(wallBorder, screenY - 16);
            canvas.Children.Add(wallBorder);
            return;
        }

        var chestComponent = entity.GetComponent<ChestComponent>();
        if (chestComponent != null)
        {
            var chestBorder = new Border
            {
                Width = 26,
                Height = 20,
                Background = chestComponent.IsOpened ? Brushes.Gray : Brushes.Goldenrod,
                BorderBrush = Brushes.White,
                BorderThickness = new Thickness(1)
            };
            Canvas.SetLeft(chestBorder, screenX - 13);
            Canvas.SetTop(chestBorder, screenY - 10);
            canvas.Children.Add(chestBorder);
            return;
        }

        var enemyComponent = entity.GetComponent<EnemyComponent>();
        if (enemyComponent != null && enemyComponent.Health > 0)
        {
            var enemyEllipse = new Ellipse
            {
                Width = 28,
                Height = 28,
                Fill = Brushes.Crimson,
                Stroke = Brushes.Black,
                StrokeThickness = 1.5
            };
            Canvas.SetLeft(enemyEllipse, screenX - 14);
            Canvas.SetTop(enemyEllipse, screenY - 14);
            canvas.Children.Add(enemyEllipse);
            return;
        }

        var colliderComponent = entity.GetComponent<ColliderComponent>();
        bool isPlatform = colliderComponent != null || entity.Name.Contains("Floor") || entity.Name.Contains("Ground") || entity.Name.Contains("Platform");
        if (isPlatform)
        {
            float platformWidth = (colliderComponent?.SizeX ?? 120.0f) * MathF.Max(0.1f, entity.Transform.ScaleX);
            float platformHeight = (colliderComponent?.SizeY ?? 32.0f) * MathF.Max(0.1f, entity.Transform.ScaleY);
            var platformBorder = new Border
            {
                Width = platformWidth,
                Height = platformHeight,
                Background = new SolidColorBrush(Color.FromRgb(30, 41, 59)),
                BorderBrush = new SolidColorBrush(Color.FromRgb(34, 197, 94)),
                BorderThickness = new Thickness(0, 3, 0, 0),
                CornerRadius = new CornerRadius(2)
            };
            Canvas.SetLeft(platformBorder, screenX - platformWidth / 2.0);
            Canvas.SetTop(platformBorder, screenY - platformHeight / 2.0);
            canvas.Children.Add(platformBorder);
            return;
        }

        var spriteComponent = entity.GetComponent<SpriteRendererComponent>();
        if (spriteComponent != null)
        {
            float spriteWidth = 32.0f * MathF.Max(0.1f, entity.Transform.ScaleX);
            float spriteHeight = 32.0f * MathF.Max(0.1f, entity.Transform.ScaleY);
            var spriteBorder = new Border
            {
                Width = spriteWidth,
                Height = spriteHeight,
                Background = new SolidColorBrush(Color.FromRgb(59, 130, 246)),
                BorderBrush = Brushes.White,
                BorderThickness = new Thickness(1),
                CornerRadius = new CornerRadius(3)
            };
            Canvas.SetLeft(spriteBorder, screenX - spriteWidth / 2.0);
            Canvas.SetTop(spriteBorder, screenY - spriteHeight / 2.0);
            canvas.Children.Add(spriteBorder);
        }
    }
}
