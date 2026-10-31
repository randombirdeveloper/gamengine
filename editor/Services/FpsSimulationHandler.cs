using System.Numerics;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Shapes;
using GameEngine.Editor.Models;
using GameEngine.Editor.Views;

namespace GameEngine.Editor.Services;

public sealed class FpsBullet { public Vector3 Position { get; set; } public Vector3 Velocity { get; set; } public float Life { get; set; } = 1.2f; }

public sealed class FpsSimulationState
{
    public float Yaw { get; set; }
    public float Pitch { get; set; } = 2.0f;
    public float VelocityY { get; set; }
    public bool IsGrounded { get; set; } = true;
    public bool IsCrouching { get; set; }
    public bool IsAds { get; set; }
    public int MagAmmo { get; set; } = 30;
    public int ReserveAmmo { get; set; } = 120;
    public int Armor { get; set; } = 50;
    public int Helmet { get; set; } = 25;
    public int Score { get; set; }
    public float ReloadTimer { get; set; }
    public float FireCooldown { get; set; }
    public float RecoilKick { get; set; }
    public float MuzzleFlashTimer { get; set; }
    public float HitMarkerTimer { get; set; }
    public List<FpsBullet> Bullets { get; } = [];
    public Dictionary<Entity, float> RespawnTimers { get; } = [];
    public Dictionary<Entity, float> InitialX { get; } = [];
}

public static class FpsSimulationHandler
{
    public static void Reset(FpsSimulationState state, Scene scene)
    {
        state.Yaw = 0.0f; state.Pitch = 2.0f; state.VelocityY = 0.0f; state.IsGrounded = true; state.IsCrouching = false; state.IsAds = false;
        state.MagAmmo = 30; state.ReserveAmmo = 120; state.Armor = 50; state.Helmet = 25; state.Score = 0;
        state.ReloadTimer = 0.0f; state.FireCooldown = 0.0f; state.RecoilKick = 0.0f; state.MuzzleFlashTimer = 0.0f; state.HitMarkerTimer = 0.0f;
        state.Bullets.Clear(); state.RespawnTimers.Clear(); state.InitialX.Clear();
        foreach (var e in scene.RootEntities) state.InitialX[e] = e.Transform.PositionX;
    }

    public static void HandleMouseMove(FpsSimulationState state, Point delta, bool rightButtonDown)
    {
        state.IsAds = rightButtonDown;
        float sens = state.IsAds ? 0.16f : 0.26f;
        state.Yaw = (state.Yaw + (float)delta.X * sens) % 360.0f;
        state.Pitch = Math.Clamp(state.Pitch + (float)delta.Y * sens, -55.0f, 55.0f);
    }

    public static void HandleKeyDown(FpsSimulationState state, Key key, List<SimFloatText> texts, Entity hero)
    {
        if (key == Key.C || key == Key.LeftCtrl) state.IsCrouching = !state.IsCrouching;
        else if (key == Key.F) state.IsAds = !state.IsAds;
        else if (key == Key.R && state.ReloadTimer <= 0.0f && state.MagAmmo < 30 && state.ReserveAmmo > 0)
        {
            state.ReloadTimer = 1.15f;
            texts.Add(new SimFloatText { X = hero.Transform.PositionX, Y = hero.Transform.PositionY + 2, Text = "ŞARJÖR DEĞİŞTİRİLİYOR...", Color = Brushes.Gold });
        }
    }

    public static void FireWeapon(FpsSimulationState state, Scene scene, Entity hero, List<SimFloatText> texts, ref int gold)
    {
        if (state.ReloadTimer > 0.0f || state.FireCooldown > 0.0f) return;
        if (state.MagAmmo <= 0) { if (state.ReserveAmmo > 0) state.ReloadTimer = 1.15f; return; }
        state.MagAmmo--; state.FireCooldown = 0.11f; state.RecoilKick = state.IsAds ? 0.35f : 0.75f; state.MuzzleFlashTimer = 0.06f;
        state.Pitch = Math.Clamp(state.Pitch - (state.IsAds ? 0.45f : 0.9f), -55.0f, 55.0f);

        float rad = MathF.PI / 180.0f, y = state.Yaw * rad, p = state.Pitch * rad;
        Vector3 forward = Vector3.Normalize(new Vector3(MathF.Sin(y) * MathF.Cos(p), -MathF.Sin(p), MathF.Cos(y) * MathF.Cos(p)));
        Vector3 eyePos = new(hero.Transform.PositionX, hero.Transform.PositionY + (state.IsCrouching ? 0.95f : 1.65f), hero.Transform.PositionZ);
        state.Bullets.Add(new FpsBullet { Position = eyePos + forward * 0.6f, Velocity = forward * 55.0f, Life = 0.9f });

        Entity? bestTarget = null; float bestDist = 85.0f; bool isHeadshot = false;
        foreach (var ent in scene.RootEntities)
        {
            if (!ent.IsActive || ent.GetComponent<EnemyComponent>() is not { Health: > 0 }) continue;
            Vector3 targetCenter = new(ent.Transform.PositionX, ent.Transform.PositionY + 1.0f, ent.Transform.PositionZ);
            float proj = Vector3.Dot(targetCenter - eyePos, forward);
            if (proj <= 0.5f || proj >= bestDist) continue;
            Vector3 closest = eyePos + forward * proj;
            float hitRadius = ent.Tag == "PolygonTarget" ? 0.85f : 0.95f;
            if (MathF.Abs(closest.X - targetCenter.X) <= hitRadius && closest.Y >= ent.Transform.PositionY && closest.Y <= ent.Transform.PositionY + 2.1f)
            {
                bestDist = proj; bestTarget = ent; isHeadshot = closest.Y >= ent.Transform.PositionY + 1.45f;
            }
        }

        if (bestTarget != null && bestTarget.GetComponent<EnemyComponent>() is { } hitEnemy)
        {
            int dmg = isHeadshot ? 60 : 30;
            hitEnemy.Health = Math.Max(0, hitEnemy.Health - dmg); state.HitMarkerTimer = 0.18f; state.Score += isHeadshot ? 50 : 25;
            texts.Add(new SimFloatText { X = bestTarget.Transform.PositionX, Y = bestTarget.Transform.PositionY + 2.1f, Text = isHeadshot ? $"HEADSHOT! -{dmg}" : $"HIT -{dmg}", Color = isHeadshot ? Brushes.Gold : Brushes.OrangeRed });
            if (hitEnemy.Health <= 0)
            {
                bestTarget.IsActive = false; state.RespawnTimers[bestTarget] = bestTarget.Tag == "PolygonTarget" ? 2.5f : 6.0f;
                gold += hitEnemy.GoldDrop; state.Score += 100;
            }
        }
    }

    public static void Update(FpsSimulationState state, Scene scene, Entity hero, HashSet<Key> keys, List<SimFloatText> texts, ref int hp, int maxHp, ref int gold, float dt, ref float hazardCooldown)
    {
        if (keys.Contains(Key.Left)) state.Yaw -= 115.0f * dt;
        if (keys.Contains(Key.Right)) state.Yaw += 115.0f * dt;
        if (keys.Contains(Key.Up)) state.Pitch = Math.Clamp(state.Pitch - 75.0f * dt, -55.0f, 55.0f);
        if (keys.Contains(Key.Down)) state.Pitch = Math.Clamp(state.Pitch + 75.0f * dt, -55.0f, 55.0f);

        if (state.FireCooldown > 0.0f) state.FireCooldown = MathF.Max(0.0f, state.FireCooldown - dt);
        if (state.MuzzleFlashTimer > 0.0f) state.MuzzleFlashTimer = MathF.Max(0.0f, state.MuzzleFlashTimer - dt);
        if (state.HitMarkerTimer > 0.0f) state.HitMarkerTimer = MathF.Max(0.0f, state.HitMarkerTimer - dt);
        state.RecoilKick = MathF.Max(0.0f, state.RecoilKick - dt * 4.5f);

        if (state.ReloadTimer > 0.0f)
        {
            state.ReloadTimer -= dt;
            if (state.ReloadTimer <= 0.0f)
            {
                int needed = 30 - state.MagAmmo;
                int load = Math.Min(needed, state.ReserveAmmo);
                state.MagAmmo += load; state.ReserveAmmo -= load;
            }
        }

        float rad = state.Yaw * (MathF.PI / 180.0f);
        float fwdX = MathF.Sin(rad), fwdZ = MathF.Cos(rad), rightX = MathF.Cos(rad), rightZ = -MathF.Sin(rad);
        float moveFwd = (keys.Contains(Key.W) ? 1f : 0f) - (keys.Contains(Key.S) ? 1f : 0f);
        float moveStrafe = (keys.Contains(Key.D) ? 1f : 0f) - (keys.Contains(Key.A) ? 1f : 0f);
        float baseSpeed = state.IsCrouching ? 4.2f : (state.IsAds ? 5.0f : (keys.Contains(Key.LeftShift) ? 10.5f : 7.5f));
        float nx = hero.Transform.PositionX + (fwdX * moveFwd + rightX * moveStrafe) * baseSpeed * dt;
        float nz = hero.Transform.PositionZ + (fwdZ * moveFwd + rightZ * moveStrafe) * baseSpeed * dt;
        hero.Transform.PositionX = Math.Clamp(nx, -16.8f, 16.8f);
        hero.Transform.PositionZ = Math.Clamp(nz, -18.8f, 33.5f);

        if (keys.Contains(Key.Space) && state.IsGrounded) { state.VelocityY = 6.5f; state.IsGrounded = false; }
        state.VelocityY -= 16.5f * dt;
        hero.Transform.PositionY += state.VelocityY * dt;
        if (hero.Transform.PositionY <= 0.0f) { hero.Transform.PositionY = 0.0f; state.VelocityY = 0.0f; state.IsGrounded = true; }

        for (int i = state.Bullets.Count - 1; i >= 0; i--)
        {
            state.Bullets[i].Position += state.Bullets[i].Velocity * dt;
            state.Bullets[i].Life -= dt;
            if (state.Bullets[i].Life <= 0.0f) state.Bullets.RemoveAt(i);
        }

        foreach (var kv in state.RespawnTimers.ToList())
        {
            state.RespawnTimers[kv.Key] = kv.Value - dt;
            if (state.RespawnTimers[kv.Key] <= 0.0f)
            {
                state.RespawnTimers.Remove(kv.Key);
                kv.Key.IsActive = true;
                if (kv.Key.GetComponent<EnemyComponent>() is { } ec) ec.Health = ec.MaxHealth;
            }
        }

        foreach (var ent in scene.RootEntities)
        {
            if (!ent.IsActive || ent == hero) continue;
            float dist = MathF.Sqrt(MathF.Pow(ent.Transform.PositionX - hero.Transform.PositionX, 2) + MathF.Pow(ent.Transform.PositionZ - hero.Transform.PositionZ, 2));
            if (ent.Tag is "PickupHelmet" or "PickupArmor" or "PickupAmmo")
            {
                ent.Transform.RotationY = (ent.Transform.RotationY + 90.0f * dt) % 360.0f;
                if (dist < 1.6f)
                {
                    if (ent.Tag == "PickupHelmet") { state.Helmet = 50; texts.Add(new SimFloatText { X = hero.Transform.PositionX, Y = 2, Text = "+50 TAKTİK KASK KUŞANILDI!", Color = Brushes.SpringGreen }); }
                    else if (ent.Tag == "PickupArmor") { state.Armor = 100; texts.Add(new SimFloatText { X = hero.Transform.PositionX, Y = 2, Text = "+100 KEVLAR ZIRH KUŞANILDI!", Color = Brushes.DeepSkyBlue }); }
                    else { state.ReserveAmmo += 60; texts.Add(new SimFloatText { X = hero.Transform.PositionX, Y = 2, Text = "+60 MERMİ (5.56mm) ALINDI!", Color = Brushes.Gold }); }
                    ent.IsActive = false; state.RespawnTimers[ent] = 7.0f;
                }
            }
            else if (ent.GetComponent<EnemyComponent>() is { Health: > 0 } ec)
            {
                float startX = state.InitialX.GetValueOrDefault(ent, ent.Transform.PositionX);
                if (ec.PatrolRange > 0.1f)
                {
                    float dir = ent.Transform.RotationZ >= 0 ? 1.0f : -1.0f;
                    ent.Transform.PositionX += dir * ec.MoveSpeed * dt;
                    if (MathF.Abs(ent.Transform.PositionX - startX) > ec.PatrolRange) ent.Transform.RotationZ = -dir;
                }
                if (ent.Tag == "EnemyBot" && dist < 2.2f && hazardCooldown <= 0.0f)
                {
                    hazardCooldown = 0.85f;
                    int rawDmg = ec.Damage;
                    if (state.Helmet > 0) { int absorb = Math.Min(state.Helmet, rawDmg / 2); state.Helmet -= absorb; rawDmg -= absorb; }
                    if (state.Armor > 0) { int absorb = Math.Min(state.Armor, rawDmg); state.Armor -= absorb; rawDmg -= absorb; }
                    hp = Math.Max(10, hp - rawDmg);
                }
            }
        }
    }

    public static void UpdatePlatformerEnemies(Scene scene, Entity hero, List<SimFloatText> texts, Dictionary<Entity, float> initialX, ref int hp, ref int gold, ref float velocityY, ref int jumpsLeft, ref float hazardCooldown, float checkpointX, float checkpointY, float dt)
    {
        foreach (var ent in scene.RootEntities)
        {
            if (!ent.IsActive || ent == hero || ent.GetComponent<EnemyComponent>() is not { Health: > 0 } enemy) continue;
            if (!initialX.TryGetValue(ent, out float startX)) { startX = ent.Transform.PositionX; initialX[ent] = startX; }
            float dir = ent.Transform.RotationX >= 0.0f ? 1.0f : -1.0f;
            float speed = Math.Clamp(enemy.MoveSpeed, 30.0f, 85.0f);
            float range = Math.Max(48.0f, enemy.PatrolRange);
            ent.Transform.PositionX += dir * speed * dt;
            if (MathF.Abs(ent.Transform.PositionX - startX) >= range)
            {
                ent.Transform.PositionX = startX + MathF.Sign(ent.Transform.PositionX - startX) * range;
                ent.Transform.RotationX = -dir;
            }
            float dx = MathF.Abs(hero.Transform.PositionX - ent.Transform.PositionX);
            float dy = hero.Transform.PositionY - ent.Transform.PositionY;
            if (dx < 24.0f && MathF.Abs(dy) < 24.0f)
            {
                if (velocityY < -10.0f || dy > 8.0f)
                {
                    enemy.Health = 0; ent.IsActive = false; velocityY = 320.0f; jumpsLeft = 2; gold += enemy.GoldDrop;
                    texts.Add(new SimFloatText { X = ent.Transform.PositionX, Y = ent.Transform.PositionY + 20, Text = $"+{enemy.GoldDrop} EZME!", Color = Brushes.Gold });
                }
                else if (hazardCooldown <= 0.0f)
                {
                    hazardCooldown = 0.95f;
                    hp -= Math.Max(10, enemy.Damage);
                    velocityY = 220.0f;
                    texts.Add(new SimFloatText { X = hero.Transform.PositionX, Y = hero.Transform.PositionY + 24, Text = $"-{enemy.Damage} HP!", Color = Brushes.OrangeRed });
                    if (hp <= 0)
                    {
                        hp = 100; hero.Transform.PositionX = checkpointX; hero.Transform.PositionY = checkpointY; velocityY = 0.0f;
                        texts.Add(new SimFloatText { X = checkpointX, Y = checkpointY + 28, Text = "CHECKPOINT'TE YENİDEN DOĞULDU!", Color = Brushes.Cyan });
                    }
                }
            }
        }
    }

    public static void RenderFpsHudAndWeapon(Canvas canvas, Scene scene, Entity hero, FpsSimulationState state, int hp, int maxHp, int gold, double sw, double sh)
    {
        float eyeH = state.IsCrouching ? 0.95f : 1.65f;
        float fov = state.IsAds ? 42.0f : 65.0f;
        Vector3 camPos = new(hero.Transform.PositionX, hero.Transform.PositionY + eyeH, hero.Transform.PositionZ);
        Mesh3DRenderer.Render3DScene(canvas, scene, camPos, state.Yaw, state.Pitch, fov, sw, sh, null);

        var vp = Mesh3DRenderer.ComputeViewMatrix(camPos, state.Yaw, state.Pitch) * Mesh3DRenderer.ComputeProjectionMatrix(fov, (float)(sw / sh), 0.1f, 1000.0f);
        foreach (var b in state.Bullets)
        {
            if (Mesh3DRenderer.ProjectToScreen(b.Position, vp, sw, sh, out Point p1, out _) &&
                Mesh3DRenderer.ProjectToScreen(b.Position - Vector3.Normalize(b.Velocity) * 1.1f, vp, sw, sh, out Point p2, out _))
            {
                canvas.Children.Add(new Line { X1 = p1.X, Y1 = p1.Y, X2 = p2.X, Y2 = p2.Y, Stroke = Brushes.Gold, StrokeThickness = 2.8, IsHitTestVisible = false });
            }
        }

        double cx = sw / 2.0, cy = sh / 2.0;
        double gap = state.IsAds ? 4.0 : 10.0 + state.RecoilKick * 12.0;
        Brush chBrush = state.HitMarkerTimer > 0 ? Brushes.Red : Brushes.LimeGreen;
        canvas.Children.Add(new Line { X1 = cx - gap - 8, Y1 = cy, X2 = cx - gap, Y2 = cy, Stroke = chBrush, StrokeThickness = 2 });
        canvas.Children.Add(new Line { X1 = cx + gap, Y1 = cy, X2 = cx + gap + 8, Y2 = cy, Stroke = chBrush, StrokeThickness = 2 });
        canvas.Children.Add(new Line { X1 = cx, Y1 = cy - gap - 8, X2 = cx, Y2 = cy - gap, Stroke = chBrush, StrokeThickness = 2 });
        canvas.Children.Add(new Line { X1 = cx, Y1 = cy + gap, X2 = cx, Y2 = cy + gap + 8, Stroke = chBrush, StrokeThickness = 2 });

        double gunX = state.IsAds ? cx + 18 : sw - 210 + state.RecoilKick * 18;
        double gunY = state.IsAds ? sh - 135 + state.RecoilKick * 14 : sh - 125 + state.RecoilKick * 22 + (state.ReloadTimer > 0 ? 35 : 0);
        if (state.MuzzleFlashTimer > 0)
        {
            var flash = new Ellipse { Width = 46, Height = 46, Fill = new SolidColorBrush(Color.FromArgb(220, 250, 204, 21)), Stroke = Brushes.OrangeRed, StrokeThickness = 2 };
            Canvas.SetLeft(flash, gunX - 32); Canvas.SetTop(flash, gunY - 36); canvas.Children.Add(flash);
        }
        var gunBody = new Polygon
        {
            Points = [new(gunX - 18, gunY - 14), new(gunX + 34, gunY - 18), new(gunX + 125, gunY + 130), new(gunX + 42, gunY + 130)],
            Fill = new SolidColorBrush(Color.FromRgb(30, 41, 59)), Stroke = new SolidColorBrush(Color.FromRgb(56, 189, 248)), StrokeThickness = 2
        };
        canvas.Children.Add(gunBody);

        string stance = state.ReloadTimer > 0 ? "ŞARJÖR DEĞİŞTİRİLİYOR..." : (state.IsCrouching ? "EĞİLDİ (CROUCH)" : (state.IsAds ? "NİŞAN (ADS)" : "AYAKTA"));
        var hud = new Border
        {
            Background = new SolidColorBrush(Color.FromArgb(220, 15, 23, 42)), BorderBrush = new SolidColorBrush(Color.FromRgb(56, 189, 248)),
            BorderThickness = new Thickness(1.5), CornerRadius = new CornerRadius(6), Padding = new Thickness(14, 8, 14, 8),
            Child = new TextBlock
            {
                Text = $"♥ HP: {hp}/{maxHp}   |   🛡 ZIRH: {state.Armor}   |   🪖 KASK: {state.Helmet}   |   🔫 MERMİ: {state.MagAmmo} / {state.ReserveAmmo}   |   🎯 SKOR: {state.Score}   |   [{stance}]",
                Foreground = Brushes.White, FontSize = 11.5, FontWeight = FontWeights.Bold
            }
        };
        Canvas.SetLeft(hud, 14); Canvas.SetTop(hud, 12); canvas.Children.Add(hud);

        var help = new Border
        {
            Background = new SolidColorBrush(Color.FromArgb(195, 15, 23, 42)), CornerRadius = new CornerRadius(4), Padding = new Thickness(10, 4, 10, 4),
            Child = new TextBlock { Text = "WASD: Hareket  |  Fare / Yön Tuşları: Nişan  |  Sol Tık / Boşluk: Ateş Et  |  Sağ Tık / F: Dürbün (ADS)  |  R: Şarjör  |  C: Eğil  |  F11: Tam Ekran", Foreground = new SolidColorBrush(Color.FromRgb(148, 163, 184)), FontSize = 10 }
        };
        Canvas.SetLeft(help, 14); Canvas.SetTop(help, sh - 34); canvas.Children.Add(help);
    }
}
