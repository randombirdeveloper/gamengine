using System.Numerics;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Shapes;
using GameEngine.Editor.Models;
using GameEngine.Editor.Views;

namespace GameEngine.Editor.Services;

public static class FpsSimulationHandler
{
    public static void Reset(FpsSimulationState state, Scene scene)
    {
        state.Yaw = 0.0f;
        state.Pitch = 2.0f;
        state.VelocityY = 0.0f;
        state.IsGrounded = true;
        state.Stance = 0;
        state.IsThirdPerson = false;
        state.IsInventoryOpen = false;
        state.IsAds = state.IsAdsKeyToggled = false;
        state.Armor = 50;
        state.Helmet = 35;
        state.Score = 0;
        state.ReloadTimer = state.FireCooldown = state.RecoilKick = state.MuzzleFlashTimer = state.HitMarkerTimer = state.StepTimer = state.NoiseRadius = state.DamageFlashTimer = state.JumpScareTimer = 0.0f;
        state.Bullets.Clear();
        state.RespawnTimers.Clear();
        state.InitialX.Clear();
        state.EnemyFireCooldowns.Clear();
        state.MonsterGrowlTimers.Clear();
        state.AmbushTriggered.Clear();
        FpsWeaponHandler.InitializeWeapons(state);
        foreach (var e in scene.RootEntities) state.InitialX[e] = e.Transform.PositionX;
    }

    public static void HandleMouseMove(FpsSimulationState state, double deltaX, double deltaY, bool rightButtonDown)
    {
        state.IsAds = rightButtonDown || state.IsAdsKeyToggled;
        float sens = state.IsAds ? 0.16f : 0.26f;
        state.Yaw = (state.Yaw + (float)deltaX * sens) % 360.0f;
        state.Pitch = Math.Clamp(state.Pitch + (float)deltaY * sens, -80.0f, 80.0f);
    }

    public static void HandleMouseMove(FpsSimulationState state, Point delta, bool rightButtonDown, Point mousePos = default, double sw = 0, double sh = 0) =>
        HandleMouseMove(state, delta.X, delta.Y, rightButtonDown);

    public static void HandleKeyDown(FpsSimulationState state, Key key, List<SimFloatText> texts, Entity hero)
    {
        if (key == Key.C)
        {
            state.Stance = state.Stance == 1 ? 0 : 1;
            FpsAudioService.PlaySfx("sfx_crouch.wav");
            texts.Add(new SimFloatText { X = hero.Transform.PositionX, Y = hero.Transform.PositionY + 2.0f, Text = state.Stance == 1 ? "ÇÖMELME DURUŞU (CROUCH)" : "AYAKTA DURUŞ", Color = Brushes.LightGreen });
        }
        else if (key == Key.Z)
        {
            state.Stance = state.Stance == 2 ? 0 : 2;
            FpsAudioService.PlaySfx("sfx_prone.wav");
            texts.Add(new SimFloatText { X = hero.Transform.PositionX, Y = hero.Transform.PositionY + 2.0f, Text = state.Stance == 2 ? "SÜRÜNME DURUŞU (PRONE)" : "AYAKTA DURUŞ", Color = Brushes.Khaki });
        }
        else if (key is Key.LeftCtrl or Key.LeftAlt)
        {
            state.Stance = state.Stance == 3 ? 0 : 3;
            texts.Add(new SimFloatText { X = hero.Transform.PositionX, Y = hero.Transform.PositionY + 2.0f, Text = state.Stance == 3 ? "SESSİZ YÜRÜYÜŞ (SNEAK)" : "NORMAL YÜRÜYÜŞ", Color = Brushes.Cyan });
        }
        else if (key == Key.V)
        {
            state.IsThirdPerson = !state.IsThirdPerson;
            FpsAudioService.PlaySfx("sfx_equip.wav");
            texts.Add(new SimFloatText { X = hero.Transform.PositionX, Y = hero.Transform.PositionY + 2.0f, Text = state.IsThirdPerson ? "3. ŞAHIS KAMERA (TPS)" : "1. ŞAHIS KAMERA (FPS)", Color = Brushes.MediumTurquoise });
        }
        else if (key == Key.I)
        {
            state.IsInventoryOpen = !state.IsInventoryOpen;
            FpsAudioService.PlaySfx("sfx_equip.wav");
        }
        else if (key == Key.F)
        {
            state.IsAdsKeyToggled = !state.IsAds;
            state.IsAds = state.IsAdsKeyToggled;
        }
        else if (key == Key.R)
        {
            FpsWeaponHandler.StartReload(state, texts, hero);
        }
        else if (key is Key.D1 or Key.NumPad1) FpsWeaponHandler.SwitchWeapon(state, 0, texts, hero);
        else if (key is Key.D2 or Key.NumPad2) FpsWeaponHandler.SwitchWeapon(state, 1, texts, hero);
        else if (key is Key.D3 or Key.NumPad3) FpsWeaponHandler.SwitchWeapon(state, 2, texts, hero);
        else if (key is Key.D4 or Key.NumPad4) FpsWeaponHandler.SwitchWeapon(state, 3, texts, hero);
        else if (key is Key.D5 or Key.NumPad5) FpsWeaponHandler.SwitchWeapon(state, 4, texts, hero);
        else if (key == Key.U && state.IsInventoryOpen)
        {
            state.Equipment.HasBackpack = !state.Equipment.HasBackpack;
            FpsAudioService.PlaySfx("sfx_equip.wav");
            texts.Add(new SimFloatText { X = hero.Transform.PositionX, Y = hero.Transform.PositionY + 2.0f, Text = state.Equipment.HasBackpack ? "ÇANTA TAKILDI" : "ÇANTA ÇIKARILDI", Color = Brushes.Orange });
        }
    }

    public static void FireWeapon(FpsSimulationState state, Scene scene, Entity hero, List<SimFloatText> texts, ref int gold) =>
        FpsWeaponHandler.FireWeapon(state, scene, hero, texts, ref gold);

    public static void Update(FpsSimulationState state, Scene scene, Entity hero, HashSet<Key> keys, List<SimFloatText> texts, ref int hp, int maxHp, ref int gold, float dt, ref float hazardCooldown)
    {
        if (keys.Contains(Key.Left) || keys.Contains(Key.Q)) state.Yaw = (state.Yaw - 115.0f * dt) % 360.0f;
        if (keys.Contains(Key.Right) || keys.Contains(Key.E)) state.Yaw = (state.Yaw + 115.0f * dt) % 360.0f;
        if (keys.Contains(Key.Up)) state.Pitch = Math.Clamp(state.Pitch - 75.0f * dt, -80.0f, 80.0f);
        if (keys.Contains(Key.Down)) state.Pitch = Math.Clamp(state.Pitch + 75.0f * dt, -80.0f, 80.0f);

        if (state.FireCooldown > 0.0f) state.FireCooldown = MathF.Max(0.0f, state.FireCooldown - dt);
        if (state.MuzzleFlashTimer > 0.0f) state.MuzzleFlashTimer = MathF.Max(0.0f, state.MuzzleFlashTimer - dt);
        if (state.HitMarkerTimer > 0.0f) state.HitMarkerTimer = MathF.Max(0.0f, state.HitMarkerTimer - dt);
        if (state.DamageFlashTimer > 0.0f) state.DamageFlashTimer = MathF.Max(0.0f, state.DamageFlashTimer - dt);
        if (state.JumpScareTimer > 0.0f) state.JumpScareTimer = MathF.Max(0.0f, state.JumpScareTimer - dt);
        state.RecoilKick = MathF.Max(0.0f, state.RecoilKick - dt * 4.5f);
        state.NoiseRadius = MathF.Max(0.0f, state.NoiseRadius - dt * 18.0f);

        var curWp = state.ActiveWeapon;
        if (state.ReloadTimer > 0.0f && (state.ReloadTimer -= dt) <= 0.0f)
        {
            int load = Math.Min(curWp.MagCapacity - curWp.MagAmmo, curWp.ReserveAmmo);
            curWp.MagAmmo += load;
            curWp.ReserveAmmo -= load;
        }

        float rad = state.Yaw * (MathF.PI / 180.0f), fwdX = MathF.Sin(rad), fwdZ = MathF.Cos(rad), rightX = MathF.Cos(rad), rightZ = -MathF.Sin(rad);
        float moveFwd = (keys.Contains(Key.W) ? 1f : 0f) - (keys.Contains(Key.S) ? 1f : 0f);
        float moveStrafe = (keys.Contains(Key.D) ? 1f : 0f) - (keys.Contains(Key.A) ? 1f : 0f);
        bool isMoving = MathF.Abs(moveFwd) > 0.01f || MathF.Abs(moveStrafe) > 0.01f;

        float baseSpeed = state.IsProne ? 2.2f : (state.IsCrouching ? 4.2f : (state.IsSneaking ? 3.5f : (state.IsAds ? 4.8f : (keys.Contains(Key.LeftShift) ? 10.5f : 7.5f))));
        if (isMoving)
        {
            float noiseGen = state.IsSneaking ? 1.5f : (state.IsProne ? 2.0f : (state.IsCrouching ? 6.0f : (keys.Contains(Key.LeftShift) ? 26.0f : 14.0f)));
            state.NoiseRadius = MathF.Max(state.NoiseRadius, noiseGen);
            state.StepTimer -= dt;
            if (state.StepTimer <= 0.0f && state.IsGrounded)
            {
                state.StepTimer = state.IsSneaking ? 0.65f : (state.IsCrouching ? 0.52f : (keys.Contains(Key.LeftShift) ? 0.28f : 0.38f));
                if (!state.IsSneaking && !state.IsProne) FpsAudioService.PlaySfx("sfx_step_walk.wav");
                else if (state.IsSneaking) FpsAudioService.PlaySfx("sfx_step_sneak.wav");
            }
        }
        else
        {
            state.StepTimer = 0.1f;
        }

        float nx = Math.Clamp(hero.Transform.PositionX + (fwdX * moveFwd + rightX * moveStrafe) * baseSpeed * dt, -32.0f, 32.0f);
        float nz = Math.Clamp(hero.Transform.PositionZ + (fwdZ * moveFwd + rightZ * moveStrafe) * baseSpeed * dt, -32.0f, 52.0f);
        foreach (var cover in scene.RootEntities)
        {
            if (!cover.IsActive || cover.Tag != "SolidCover") continue;
            float hx = MathF.Abs(cover.Transform.ScaleX) * 0.5f + 0.45f, hz = MathF.Abs(cover.Transform.ScaleZ) * 0.5f + 0.45f;
            if (MathF.Abs(nx - cover.Transform.PositionX) < hx && MathF.Abs(hero.Transform.PositionZ - cover.Transform.PositionZ) < hz) nx = hero.Transform.PositionX;
            if (MathF.Abs(nx - cover.Transform.PositionX) < hx && MathF.Abs(nz - cover.Transform.PositionZ) < hz) nz = hero.Transform.PositionZ;
        }
        if (MathF.Abs(nx - hero.Transform.PositionX) > 0.0001f) hero.Transform.PositionX = nx;
        if (MathF.Abs(nz - hero.Transform.PositionZ) > 0.0001f) hero.Transform.PositionZ = nz;
        if (MathF.Abs(state.Yaw - hero.Transform.RotationY) > 0.01f) hero.Transform.RotationY = state.Yaw;
        if (MathF.Abs(state.Pitch - hero.Transform.RotationX) > 0.01f) hero.Transform.RotationX = state.Pitch;

        if (keys.Contains(Key.Space) && state.IsGrounded && !state.IsProne) { state.VelocityY = 6.5f; state.IsGrounded = false; }
        if (!state.IsGrounded || state.VelocityY > 0.0f || hero.Transform.PositionY > 0.0f)
        {
            state.VelocityY -= 16.5f * dt;
            float nextY = hero.Transform.PositionY + state.VelocityY * dt;
            if (nextY <= 0.0f) { hero.Transform.PositionY = 0.0f; state.VelocityY = 0.0f; state.IsGrounded = true; }
            else hero.Transform.PositionY = nextY;
        }

        for (int i = state.Bullets.Count - 1; i >= 0; i--)
            if (FpsWeaponHandler.AdvanceBulletAndCheckHit(state, scene, hero, state.Bullets[i], dt, texts, ref hp, ref gold)) state.Bullets.RemoveAt(i);
        if (state.RespawnTimers.Count > 0)
            foreach (var kv in state.RespawnTimers.ToList())
                if ((state.RespawnTimers[kv.Key] = kv.Value - dt) <= 0.0f)
                { state.RespawnTimers.Remove(kv.Key); kv.Key.IsActive = true; if (kv.Key.GetComponent<EnemyComponent>() is { } ec) ec.Health = ec.MaxHealth; }

        FpsMonsterAiHandler.UpdateMonstersAndPickups(state, scene, hero, texts, ref hp, maxHp, ref gold, dt, ref hazardCooldown);
    }

    public static void RenderFpsHudAndWeapon(Canvas canvas, Scene scene, Entity hero, FpsSimulationState state, int hp, int maxHp, int gold, double sw, double sh)
    {
        float eyeH = state.Stance switch { 1 => 0.95f, 2 => 0.35f, 3 => 1.55f, _ => 1.65f };
        float fov = state.IsAds ? 42.0f : 65.0f;
        Vector3 camPos = new(hero.Transform.PositionX, hero.Transform.PositionY + eyeH, hero.Transform.PositionZ);
        Mesh3DRenderer.Render3DScene(canvas, scene, camPos, state.Yaw, state.Pitch, fov, sw, sh, null);
        var vp = Mesh3DRenderer.ComputeViewMatrix(camPos, state.Yaw, state.Pitch) * Mesh3DRenderer.ComputeProjectionMatrix(fov, (float)(sw / Math.Max(1.0, sh)), 0.1f, 1000.0f);
        foreach (var b in state.Bullets)
        {
            if (Mesh3DRenderer.ProjectToScreen(b.Position, vp, sw, sh, out Point p1, out _) && Mesh3DRenderer.ProjectToScreen(b.Position - Vector3.Normalize(b.Velocity) * 1.1f, vp, sw, sh, out Point p2, out _))
            {
                Mesh3DRenderer.RentLine(canvas, p1.X, p1.Y, p2.X, p2.Y, b.IsPlayerBullet ? Brushes.Gold : Brushes.OrangeRed, b.IsPlayerBullet ? 2.8 : 3.5);
                var tip = new Ellipse { Width = 6, Height = 6, Fill = b.IsPlayerBullet ? Brushes.Cyan : Brushes.Red, IsHitTestVisible = false };
                Canvas.SetLeft(tip, p1.X - 3); Canvas.SetTop(tip, p1.Y - 3); canvas.Children.Add(tip);
            }
        }
        Mesh3DRenderer.RenderFirstPersonWeapon3D(canvas, state.IsAds, state.RecoilKick, state.ReloadTimer, state.MuzzleFlashTimer, sw, sh);
        double cx = sw / 2.0, cy = sh / 2.0, gap = state.IsAds ? 4.0 : 10.0 + state.RecoilKick * 12.0;
        Brush chBrush = state.HitMarkerTimer > 0 ? Brushes.Red : Brushes.LimeGreen;
        Mesh3DRenderer.RentLine(canvas, cx - gap - 8, cy, cx - gap, cy, chBrush, 2);
        Mesh3DRenderer.RentLine(canvas, cx + gap, cy, cx + gap + 8, cy, chBrush, 2);
        Mesh3DRenderer.RentLine(canvas, cx, cy - gap - 8, cx, cy - gap, chBrush, 2);
        Mesh3DRenderer.RentLine(canvas, cx, cy + gap, cx, cy + gap + 8, chBrush, 2);
        string stance = state.ReloadTimer > 0 ? "ŞARJÖR DEĞİŞTİRİLİYOR..." : (state.IsCrouching ? "EĞİLDİ (CROUCH)" : (state.IsAds ? "NİŞAN (ADS)" : "AYAKTA"));
        var hudStack = new StackPanel { Orientation = Orientation.Horizontal, VerticalAlignment = VerticalAlignment.Center };
        AddHudBar(hudStack, $"CAN {hp}/{maxHp}", (double)hp / Math.Max(1, maxHp), Color.FromRgb(34, 197, 94));
        AddHudBar(hudStack, $"ZIRH {state.Armor}", state.Armor / 100.0, Color.FromRgb(59, 130, 246));
        AddHudBar(hudStack, $"KASK {state.Helmet}", state.Helmet / 100.0, Color.FromRgb(16, 185, 129));
        hudStack.Children.Add(new TextBlock { Text = $"MERMİ: {state.ActiveWeapon.MagAmmo}/{state.ActiveWeapon.ReserveAmmo}  |  SKOR: {state.Score}  |  [{stance}]", Foreground = Brushes.White, FontSize = 11.5, FontWeight = FontWeights.Bold, VerticalAlignment = VerticalAlignment.Center });
        var hud = new Border { Background = Mesh3DRenderer.GetBrush(225, 15, 23, 42), BorderBrush = Mesh3DRenderer.GetBrush(56, 189, 248), BorderThickness = new Thickness(1.5), CornerRadius = new CornerRadius(6), Padding = new Thickness(12, 7, 12, 7), Child = hudStack, IsHitTestVisible = false };
        Canvas.SetLeft(hud, 14); Canvas.SetTop(hud, 12); canvas.Children.Add(hud);
        var help = new Border { Background = Mesh3DRenderer.GetBrush(195, 15, 23, 42), CornerRadius = new CornerRadius(4), Padding = new Thickness(10, 4, 10, 4), IsHitTestVisible = false, Child = new TextBlock { Text = "WASD: Hareket | Fare: Nişan | Sol Tık: Ateş | Sağ Tık/F: Dürbün | C: Çömel | Z: Sürün | V: TPS | I: Envanter", Foreground = Mesh3DRenderer.GetBrush(148, 163, 184), FontSize = 10 } };
        Canvas.SetLeft(help, 14); Canvas.SetTop(help, sh - 34); canvas.Children.Add(help);
    }

    private static void AddHudBar(StackPanel parent, string label, double ratio, Color fill)
    {
        var wrap = new StackPanel { Orientation = Orientation.Horizontal, Margin = new Thickness(0, 0, 12, 0), VerticalAlignment = VerticalAlignment.Center };
        wrap.Children.Add(new TextBlock { Text = label + " ", Foreground = Brushes.White, FontSize = 11, FontWeight = FontWeights.Bold, VerticalAlignment = VerticalAlignment.Center });
        var bg = new Border { Width = 68, Height = 12, Background = Mesh3DRenderer.GetBrush(30, 41, 59), BorderBrush = Mesh3DRenderer.GetBrush(100, 116, 139), BorderThickness = new Thickness(1), CornerRadius = new CornerRadius(2), Child = new Rectangle { Width = Math.Max(0, 64 * Math.Clamp(ratio, 0.0, 1.0)), Height = 8, Fill = Mesh3DRenderer.GetBrush(fill), HorizontalAlignment = HorizontalAlignment.Left } };
        wrap.Children.Add(bg); parent.Children.Add(wrap);
    }

    public static void UpdatePlatformerEnemies(Scene scene, Entity hero, List<SimFloatText> texts, Dictionary<Entity, float> initialX, ref int hp, ref int gold, ref float velocityY, ref int jumpsLeft, ref float hazardCooldown, float checkpointX, float checkpointY, float dt)
    {
        foreach (var ent in scene.RootEntities)
        {
            if (!ent.IsActive || ent == hero || ent.GetComponent<EnemyComponent>() is not { Health: > 0 } enemy) continue;
            if (!initialX.TryGetValue(ent, out float startX)) { startX = ent.Transform.PositionX; initialX[ent] = startX; }
            float dir = ent.Transform.RotationX >= 0.0f ? 1.0f : -1.0f, speed = Math.Clamp(enemy.MoveSpeed, 20.0f, 180.0f), range = Math.Max(48.0f, enemy.PatrolRange);
            ent.Transform.PositionX += dir * speed * dt;
            if (MathF.Abs(ent.Transform.PositionX - startX) >= range) { ent.Transform.PositionX = startX + MathF.Sign(ent.Transform.PositionX - startX) * range; ent.Transform.RotationX = -dir; }
            var (ehw, ehh) = GameSimulationRunner.GetEntityHalfExtents(ent); var (hhw, hhh) = GameSimulationRunner.GetEntityHalfExtents(hero);
            float dx = MathF.Abs(hero.Transform.PositionX - ent.Transform.PositionX), dy = hero.Transform.PositionY - ent.Transform.PositionY;
            if (dx < (ehw + hhw * 0.8f) && MathF.Abs(dy) < (ehh + hhh * 0.8f))
            {
                if (velocityY < -10.0f || dy > ehh * 0.5f) { enemy.Health = 0; ent.IsActive = false; velocityY = 320.0f; jumpsLeft = 2; gold += enemy.GoldDrop; texts.Add(new SimFloatText { X = ent.Transform.PositionX, Y = ent.Transform.PositionY + 20, Text = $"+{enemy.GoldDrop} EZME!", Color = Brushes.Gold }); }
                else if (hazardCooldown <= 0.0f)
                {
                    hazardCooldown = 0.95f; int dmg = Math.Max(5, enemy.Damage); hp -= dmg; velocityY = 220.0f;
                    texts.Add(new SimFloatText { X = hero.Transform.PositionX, Y = hero.Transform.PositionY + 24, Text = $"-{dmg} HP!", Color = Brushes.OrangeRed });
                    if (hp <= 0) { hp = 100; hero.Transform.PositionX = checkpointX; hero.Transform.PositionY = checkpointY; velocityY = 0.0f; texts.Add(new SimFloatText { X = checkpointX, Y = checkpointY + 28, Text = "CHECKPOINT'TE YENİDEN DOĞULDU!", Color = Brushes.Cyan }); }
                }
            }
        }
    }
}
