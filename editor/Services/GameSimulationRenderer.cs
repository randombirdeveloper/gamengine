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
        bool isDungeonScene,
        FpsSimulationState? fpsState = null)
    {
        canvas.Children.Clear();
        double sw = canvas.ActualWidth;
        double sh = canvas.ActualHeight;
        if (sw <= 0 || sh <= 0) return;

        if (is3DScene)
        {
            Render3DMode(canvas, scene, hero, texts, heroHp, heroMaxHp, gold, fpsState, sw, sh);
            return;
        }

        Render2DMode(canvas, scene, hero, arrows, texts, pulseTime, level, heroHp, heroMaxHp, gold, ammo, potions, weaponTier, isDungeonScene, sw, sh);
    }

    private static void Render3DMode(Canvas canvas, Scene scene, Entity hero, List<SimFloatText> texts, int hp, int maxHp, int gold, FpsSimulationState? fpsState, double sw, double sh)
    {
        if (fpsState != null)
        {
            FpsSimulationHandler.RenderFpsHudAndWeapon(canvas, scene, hero, fpsState, hp, maxHp, gold, sw, sh);
            foreach (var t in texts)
            {
                var tb = new TextBlock { Text = t.Text, Foreground = t.Color, FontWeight = FontWeights.Bold, FontSize = 13 };
                Canvas.SetLeft(tb, sw / 2.0 - 45); Canvas.SetTop(tb, sh / 2.0 - 50 - (1.2 - t.Life) * 35);
                canvas.Children.Add(tb);
            }
            return;
        }
        var camPos = new System.Numerics.Vector3(hero.Transform.PositionX, hero.Transform.PositionY + 3.0f, hero.Transform.PositionZ - 8.0f);
        Mesh3DRenderer.Render3DScene(canvas, scene, camPos, 0.0f, 15.0f, 60.0f, sw, sh, null);
    }

    public static void Render2DMode(Canvas canvas, Scene scene, Entity hero, List<SimArrow> arrows, List<SimFloatText> texts, float pulse, int lvl, int hp, int maxHp, int gold, int ammo, int potions, int tier, bool isDungeon, double sw, double sh)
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

        foreach (var entity in scene.RootEntities.OrderBy(e => e.GetComponent<SpriteRendererComponent>()?.SortingOrder ?? 0))
        {
            if (!entity.IsActive || !entity.IsVisible || entity == hero) continue;
            double sx = cx + entity.Transform.PositionX;
            double sy = cy - entity.Transform.PositionY;
            int beforeCount = canvas.Children.Count;
            RenderEntity(canvas, entity, sx, sy, pulse, isDungeon);
            if (Math.Abs(entity.Transform.RotationZ) > 0.05f && canvas.Children.Count > beforeCount)
            {
                for (int i = beforeCount; i < canvas.Children.Count; i++)
                {
                    if (canvas.Children[i] is FrameworkElement fe)
                    {
                        fe.RenderTransformOrigin = new Point(0.5, 0.5);
                        fe.RenderTransform = new RotateTransform(-entity.Transform.RotationZ);
                    }
                }
            }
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
            var (ww, wh) = GameSimulationRunner.GetEntitySize(entity);
            byte gv = (byte)(160 + MathF.Sin(pulse) * 80);
            var wb = new Border { Width = ww, Height = wh, Background = new SolidColorBrush(Color.FromArgb(gv, 217, 119, 6)), BorderBrush = Brushes.Gold, BorderThickness = new Thickness(2), CornerRadius = new CornerRadius(2) };
            Canvas.SetLeft(wb, sx - ww * 0.5); Canvas.SetTop(wb, sy - wh * 0.5); canvas.Children.Add(wb); return;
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
            var (lw, lh) = GameSimulationRunner.GetEntitySize(entity);
            var lava = new Border { Width = lw, Height = lh, Background = new SolidColorBrush(Color.FromArgb(210, 234, 88, 12)), BorderBrush = Brushes.Yellow, BorderThickness = new Thickness(1.5), CornerRadius = new CornerRadius(4) };
            Canvas.SetLeft(lava, sx - lw / 2.0); Canvas.SetTop(lava, sy - lh / 2.0); canvas.Children.Add(lava); return;
        }
        var col = entity.GetComponent<ColliderComponent>();
        if (col != null || entity.Name.Contains("Wall", StringComparison.OrdinalIgnoreCase) || entity.Name.Contains("Floor", StringComparison.OrdinalIgnoreCase))
        {
            var (pw, ph) = GameSimulationRunner.GetEntitySize(entity);
            DungeonBlockRenderer.RenderBrickWallBlock(canvas, sx, sy, pw, ph);
        }
    }

    private static void RenderPlatformerOrGenericEntity(Canvas canvas, Entity entity, double sx, double sy)
    {
        var col = entity.GetComponent<ColliderComponent>();
        var sprite = entity.GetComponent<SpriteRendererComponent>();
        if (sprite == null && col == null &&
            (entity.GetComponent<CameraComponent>() != null || entity.GetComponent<LightComponent>() != null ||
             entity.GetComponent<AudioSourceComponent>() != null || entity.GetComponent<TilemapComponent>() != null ||
             entity.Name.Contains("Camera", StringComparison.OrdinalIgnoreCase) ||
             entity.Name.Contains("Light", StringComparison.OrdinalIgnoreCase) ||
             entity.Name.Contains("Music", StringComparison.OrdinalIgnoreCase)))
        {
            return;
        }

        var (pw, ph) = GameSimulationRunner.GetEntitySize(entity);
        string tex = sprite?.TexturePath ?? string.Empty;

        if ((entity.Name.Contains("Cloud", StringComparison.OrdinalIgnoreCase) && !entity.Name.Contains("Platform", StringComparison.OrdinalIgnoreCase)) ||
            entity.Name.Contains("Hill", StringComparison.OrdinalIgnoreCase) ||
            entity.Name.Contains("Bush", StringComparison.OrdinalIgnoreCase) ||
            tex.Contains("scenery", StringComparison.OrdinalIgnoreCase))
        {
            PlatformerVisualRenderer.RenderScenery(canvas, entity, sx, sy, pw, ph); return;
        }
        if (entity.Name.Contains("WarpPipe", StringComparison.OrdinalIgnoreCase) || tex.Contains("pipe", StringComparison.OrdinalIgnoreCase)) { PlatformerVisualRenderer.RenderPipe(canvas, sx, sy, pw, ph); return; }
        if (entity.Name.Contains("QuestionBlock", StringComparison.OrdinalIgnoreCase) || tex.Contains("block_question", StringComparison.OrdinalIgnoreCase)) { PlatformerVisualRenderer.RenderQuestionBlock(canvas, sx, sy, MathF.Min(pw, ph)); return; }
        if (entity.Name.Contains("BrickBlock", StringComparison.OrdinalIgnoreCase) || tex.Contains("block_brick", StringComparison.OrdinalIgnoreCase)) { PlatformerVisualRenderer.RenderBrickBlock(canvas, sx, sy, MathF.Min(pw, ph)); return; }
        if (entity.Name.Contains("Spring", StringComparison.OrdinalIgnoreCase) || tex.Contains("spring", StringComparison.OrdinalIgnoreCase)) { PlatformerVisualRenderer.RenderSpringPad(canvas, sx, sy); return; }
        if (entity.Name.Contains("Spike", StringComparison.OrdinalIgnoreCase) || tex.Contains("spike", StringComparison.OrdinalIgnoreCase)) { PlatformerVisualRenderer.RenderSpikeHazard(canvas, sx, sy, pw); return; }
        if (entity.Name.Contains("Checkpoint", StringComparison.OrdinalIgnoreCase) || tex.Contains("checkpoint", StringComparison.OrdinalIgnoreCase)) { PlatformerVisualRenderer.RenderCheckpoint(canvas, sx, sy, entity.Tag == "CheckpointActive"); return; }
        if (entity.Name.Contains("Flagpole", StringComparison.OrdinalIgnoreCase) || tex.Contains("flagpole", StringComparison.OrdinalIgnoreCase)) { PlatformerVisualRenderer.RenderFlagpole(canvas, sx, sy, ph); return; }
        if (entity.Name.Contains("Castle", StringComparison.OrdinalIgnoreCase) || tex.Contains("castle", StringComparison.OrdinalIgnoreCase)) { PlatformerVisualRenderer.RenderCastle(canvas, sx, sy, pw, ph); return; }
        if (entity.HasComponent<GoldPickupComponent>() || entity.Name.Contains("Coin", StringComparison.OrdinalIgnoreCase) || tex.Contains("coin", StringComparison.OrdinalIgnoreCase)) { PlatformerVisualRenderer.RenderCoin(canvas, sx, sy); return; }
        if (entity.Name.Contains("Ground", StringComparison.OrdinalIgnoreCase) || entity.Name.Contains("Floor", StringComparison.OrdinalIgnoreCase) || entity.Name.Contains("Platform", StringComparison.OrdinalIgnoreCase) || tex.Contains("tiles_ground", StringComparison.OrdinalIgnoreCase)) { PlatformerVisualRenderer.RenderGround(canvas, sx, sy, pw, ph); return; }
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
