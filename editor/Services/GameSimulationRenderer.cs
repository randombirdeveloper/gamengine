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
        double sw = canvas.ActualWidth;
        double sh = canvas.ActualHeight;
        if (sw <= 0 || sh <= 0) return;

        if (is3DScene)
        {
            Render3DMode(canvas, scene, hero, sw, sh);
            return;
        }

        Render2DMode(canvas, scene, hero, arrows, texts, pulseTime, level, heroHp, heroMaxHp, gold, ammo, potions, weaponTier, isDungeonScene, sw, sh);
    }

    private static void Render3DMode(Canvas canvas, Scene scene, Entity hero, double sw, double sh)
    {
        var camPos = new System.Numerics.Vector3(hero.Transform.PositionX, hero.Transform.PositionY + 3.0f, hero.Transform.PositionZ - 8.0f);
        Mesh3DRenderer.Render3DScene(canvas, scene, camPos, 0.0f, 15.0f, 60.0f, sw, sh, null);
        var hud = new Border { Background = new SolidColorBrush(Color.FromArgb(210, 15, 23, 42)), CornerRadius = new CornerRadius(6), Padding = new Thickness(12, 6, 12, 6), Margin = new Thickness(10) };
        hud.Child = new TextBlock { Text = $"[3D LIVE GAMEPLAY] 60 FPS | Cam: ({hero.Transform.PositionX:F1}, {hero.Transform.PositionY:F1}, {hero.Transform.PositionZ:F1})", Foreground = Brushes.LightSkyBlue, FontSize = 11, FontWeight = FontWeights.Bold };
        Canvas.SetLeft(hud, 10);
        Canvas.SetTop(hud, 10);
        canvas.Children.Add(hud);
    }

    private static void Render2DMode(Canvas canvas, Scene scene, Entity hero, List<SimArrow> arrows, List<SimFloatText> texts, float pulse, int lvl, int hp, int maxHp, int gold, int ammo, int potions, int tier, bool isDungeon, double sw, double sh)
    {
        Color bg = isDungeon ? Color.FromRgb(7, 5, 9) : (scene.GameModule == "platformer" ? Color.FromRgb(92, 148, 252) : Color.FromRgb(26, 26, 26));
        canvas.Children.Add(new Rectangle { Width = sw, Height = sh, Fill = new SolidColorBrush(bg) });

        var camFollowEnt = scene.RootEntities.FirstOrDefault(e => e.IsActive && e != hero && e.HasComponent<CameraFollowComponent>());
        var heroFollow = hero.GetComponent<CameraFollowComponent>();
        double focusX = camFollowEnt != null ? camFollowEnt.Transform.PositionX : (hero.Transform.PositionX + (heroFollow?.OffsetX ?? 0.0f));
        double focusY = camFollowEnt != null ? camFollowEnt.Transform.PositionY : (hero.Transform.PositionY + (heroFollow?.OffsetY ?? 0.0f));
        double cx = sw / 2.0 - focusX;
        double cy = sh / 2.0 + focusY;

        if (isDungeon) DungeonBlockRenderer.RenderFloorCheckerboard(canvas, cx, cy, sw, sh, lvl);

        foreach (var entity in scene.RootEntities)
        {
            if (!entity.IsActive || entity == hero) continue;
            double sx = cx + entity.Transform.PositionX;
            double sy = cy - entity.Transform.PositionY;
            RenderEntity(canvas, entity, sx, sy, pulse, isDungeon);
        }

        if (isDungeon) GameSimulationHudRenderer.RenderHeroAvatar(canvas, hero, cx, cy);
        else PlatformerVisualRenderer.RenderHero(canvas, hero, cx + hero.Transform.PositionX, cy - hero.Transform.PositionY);

        if (isDungeon) DungeonBlockRenderer.RenderTorchRadialLighting(canvas, sw, sh);

        foreach (var a in arrows)
        {
            var el = new Ellipse { Width = 6, Height = 6, Fill = Brushes.Yellow };
            Canvas.SetLeft(el, cx + a.X - 3); Canvas.SetTop(el, cy - a.Y - 3); canvas.Children.Add(el);
        }

        foreach (var t in texts)
        {
            var tb = new TextBlock { Text = t.Text, Foreground = t.Color, FontWeight = FontWeights.Bold, FontSize = 11 };
            Canvas.SetLeft(tb, cx + t.X - 20); Canvas.SetTop(tb, cy - t.Y); canvas.Children.Add(tb);
        }

        GameSimulationHudRenderer.RenderHud(canvas, hero, lvl, hp, maxHp, gold, ammo, potions, tier, isDungeon, sw, sh);
    }

    private static void RenderEntity(Canvas canvas, Entity entity, double sx, double sy, float pulse, bool isDungeon)
    {
        if (isDungeon)
        {
            RenderDungeonEntity(canvas, entity, sx, sy, pulse);
            return;
        }
        RenderPlatformerOrGenericEntity(canvas, entity, sx, sy);
    }

    private static void RenderDungeonEntity(Canvas canvas, Entity entity, double sx, double sy, float pulse)
    {
        var sprite = entity.GetComponent<SpriteRendererComponent>();
        if (entity.Name.Contains("Portal", StringComparison.OrdinalIgnoreCase) || entity.Tag == "Portal" || (sprite?.TexturePath?.Contains("portal", StringComparison.OrdinalIgnoreCase) ?? false))
        {
            byte glow = (byte)(180 + MathF.Sin(pulse) * 60);
            var portal = new Ellipse { Width = 44, Height = 44, Fill = new SolidColorBrush(Color.FromArgb(glow, 56, 189, 248)), Stroke = new SolidColorBrush(Color.FromRgb(245, 158, 11)), StrokeThickness = 3 };
            Canvas.SetLeft(portal, sx - 22); Canvas.SetTop(portal, sy - 22); canvas.Children.Add(portal); return;
        }
        var wallComp = entity.GetComponent<DestructibleWallComponent>();
        if (wallComp != null && wallComp.Health > 0)
        {
            byte gv = (byte)(160 + MathF.Sin(pulse) * 80);
            var wb = new Border { Width = 32, Height = 32, Background = new SolidColorBrush(Color.FromArgb(gv, 217, 119, 6)), BorderBrush = Brushes.Gold, BorderThickness = new Thickness(2), CornerRadius = new CornerRadius(2) };
            Canvas.SetLeft(wb, sx - 16); Canvas.SetTop(wb, sy - 16); canvas.Children.Add(wb); return;
        }
        var chestComp = entity.GetComponent<ChestComponent>();
        if (chestComp != null)
        {
            var chest = new Border { Width = 26, Height = 20, Background = chestComp.IsOpened ? Brushes.SlateGray : new SolidColorBrush(Color.FromRgb(180, 83, 9)), BorderBrush = new SolidColorBrush(Color.FromRgb(245, 158, 11)), BorderThickness = new Thickness(2), CornerRadius = new CornerRadius(2) };
            Canvas.SetLeft(chest, sx - 13); Canvas.SetTop(chest, sy - 10); canvas.Children.Add(chest); return;
        }
        var enemyComp = entity.GetComponent<EnemyComponent>();
        if (enemyComp != null && enemyComp.Health > 0)
        {
            DungeonBlockRenderer.RenderDungeonEnemySprite(canvas, enemyComp, sx, sy); return;
        }
        if (entity.HasComponent<GoldPickupComponent>())
        {
            PlatformerVisualRenderer.RenderCoin(canvas, sx, sy); return;
        }
        if (entity.Name.Contains("Shrine", StringComparison.OrdinalIgnoreCase))
        {
            byte glow = (byte)(150 + MathF.Sin(pulse * 1.4f) * 70);
            var shrine = new Ellipse { Width = 32, Height = 32, Fill = new SolidColorBrush(Color.FromArgb(glow, 14, 165, 233)), Stroke = Brushes.Cyan, StrokeThickness = 2.5 };
            Canvas.SetLeft(shrine, sx - 16); Canvas.SetTop(shrine, sy - 16); canvas.Children.Add(shrine); return;
        }
        if (entity.Name.Contains("Anvil", StringComparison.OrdinalIgnoreCase) || entity.Name.Contains("Blacksmith", StringComparison.OrdinalIgnoreCase))
        {
            var anvil = new Border { Width = 30, Height = 22, Background = new SolidColorBrush(Color.FromRgb(71, 85, 105)), BorderBrush = new SolidColorBrush(Color.FromRgb(249, 115, 22)), BorderThickness = new Thickness(2), CornerRadius = new CornerRadius(3) };
            Canvas.SetLeft(anvil, sx - 15); Canvas.SetTop(anvil, sy - 11); canvas.Children.Add(anvil); return;
        }
        if (entity.Name.Contains("Spike", StringComparison.OrdinalIgnoreCase) || entity.Name.Contains("Trap", StringComparison.OrdinalIgnoreCase))
        {
            PlatformerVisualRenderer.RenderSpikeHazard(canvas, sx, sy, 28.0f); return;
        }
        if (entity.Name.Contains("Lava", StringComparison.OrdinalIgnoreCase))
        {
            var lCol = entity.GetComponent<ColliderComponent>();
            float lw = lCol?.SizeX ?? 48.0f, lh = lCol?.SizeY ?? 32.0f;
            var lava = new Border { Width = lw, Height = lh, Background = new SolidColorBrush(Color.FromArgb(210, 234, 88, 12)), BorderBrush = Brushes.Yellow, BorderThickness = new Thickness(1.5), CornerRadius = new CornerRadius(4) };
            Canvas.SetLeft(lava, sx - lw / 2.0); Canvas.SetTop(lava, sy - lh / 2.0); canvas.Children.Add(lava); return;
        }
        var col = entity.GetComponent<ColliderComponent>();
        if (col != null || entity.Name.Contains("Wall", StringComparison.OrdinalIgnoreCase) || entity.Name.Contains("Floor", StringComparison.OrdinalIgnoreCase))
        {
            float pw = (col != null && col.SizeX > 32.0f) ? col.SizeX : (col?.SizeX ?? 120.0f) * MathF.Max(0.1f, entity.Transform.ScaleX);
            float ph = (col != null && col.SizeY > 32.0f) ? col.SizeY : (col?.SizeY ?? 32.0f) * MathF.Max(0.1f, entity.Transform.ScaleY);
            DungeonBlockRenderer.RenderBrickWallBlock(canvas, sx, sy, pw, ph);
        }
    }

    private static void RenderPlatformerOrGenericEntity(Canvas canvas, Entity entity, double sx, double sy)
    {
        var col = entity.GetComponent<ColliderComponent>();
        var sprite = entity.GetComponent<SpriteRendererComponent>();
        float pw = (col != null && col.SizeX > 32.0f) ? col.SizeX : (col?.SizeX ?? 32.0f) * MathF.Max(0.1f, entity.Transform.ScaleX);
        float ph = (col != null && col.SizeY > 32.0f) ? col.SizeY : (col?.SizeY ?? 32.0f) * MathF.Max(0.1f, entity.Transform.ScaleY);
        string tex = sprite?.TexturePath ?? string.Empty;

        if (entity.Name.Contains("WarpPipe", StringComparison.OrdinalIgnoreCase) || tex.Contains("pipe", StringComparison.OrdinalIgnoreCase)) { PlatformerVisualRenderer.RenderPipe(canvas, sx, sy, pw, ph); return; }
        if (entity.Name.Contains("QuestionBlock", StringComparison.OrdinalIgnoreCase) || tex.Contains("block_question", StringComparison.OrdinalIgnoreCase)) { PlatformerVisualRenderer.RenderQuestionBlock(canvas, sx, sy, MathF.Min(pw, ph)); return; }
        if (entity.Name.Contains("BrickBlock", StringComparison.OrdinalIgnoreCase) || tex.Contains("block_brick", StringComparison.OrdinalIgnoreCase)) { PlatformerVisualRenderer.RenderBrickBlock(canvas, sx, sy, MathF.Min(pw, ph)); return; }
        if (entity.Name.Contains("Spring", StringComparison.OrdinalIgnoreCase) || tex.Contains("spring", StringComparison.OrdinalIgnoreCase)) { PlatformerVisualRenderer.RenderSpringPad(canvas, sx, sy); return; }
        if (entity.Name.Contains("Spike", StringComparison.OrdinalIgnoreCase) || tex.Contains("spike", StringComparison.OrdinalIgnoreCase)) { PlatformerVisualRenderer.RenderSpikeHazard(canvas, sx, sy, pw); return; }
        if (entity.Name.Contains("Checkpoint", StringComparison.OrdinalIgnoreCase) || tex.Contains("checkpoint", StringComparison.OrdinalIgnoreCase)) { PlatformerVisualRenderer.RenderCheckpoint(canvas, sx, sy, entity.Tag == "CheckpointActive"); return; }
        if (entity.Name.Contains("Flagpole", StringComparison.OrdinalIgnoreCase) || tex.Contains("flagpole", StringComparison.OrdinalIgnoreCase)) { PlatformerVisualRenderer.RenderFlagpole(canvas, sx, sy, ph); return; }
        if (entity.Name.Contains("Castle", StringComparison.OrdinalIgnoreCase) || tex.Contains("castle", StringComparison.OrdinalIgnoreCase)) { PlatformerVisualRenderer.RenderCastle(canvas, sx, sy, pw, ph); return; }
        if (entity.HasComponent<GoldPickupComponent>() || entity.Name.Contains("Coin", StringComparison.OrdinalIgnoreCase) || tex.Contains("coin", StringComparison.OrdinalIgnoreCase)) { PlatformerVisualRenderer.RenderCoin(canvas, sx, sy); return; }
        if (entity.Name.Contains("Ground", StringComparison.OrdinalIgnoreCase) || entity.Name.Contains("Floor", StringComparison.OrdinalIgnoreCase) || tex.Contains("tiles_ground", StringComparison.OrdinalIgnoreCase)) { PlatformerVisualRenderer.RenderGround(canvas, sx, sy, pw, ph); return; }
        if (entity.HasComponent<EnemyComponent>() || entity.Name.Contains("Goomba", StringComparison.OrdinalIgnoreCase) || tex.Contains("goomba", StringComparison.OrdinalIgnoreCase)) { PlatformerVisualRenderer.RenderGoomba(canvas, sx, sy); return; }

        Color rectColor = Color.FromRgb(100, 116, 139);
        if (sprite != null && !string.IsNullOrEmpty(sprite.ColorHex))
        {
            try { rectColor = (Color)ColorConverter.ConvertFromString(sprite.ColorHex); } catch { }
        }
        var rect = new Rectangle { Width = pw, Height = ph, Fill = new SolidColorBrush(rectColor) };
        Canvas.SetLeft(rect, sx - pw / 2.0); Canvas.SetTop(rect, sy - ph / 2.0); canvas.Children.Add(rect);
    }
}
