using System.Numerics;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Shapes;
using GameEngine.Editor.Models;
using GameEngine.Editor.Views;

namespace GameEngine.Editor.Services;

public sealed class FpsBullet { public Vector3 Position { get; set; } public Vector3 Velocity { get; set; } public float Life { get; set; } = 1.2f; public bool IsPlayerBullet { get; set; } = true; public int Damage { get; set; } = 35; }

public sealed class FpsSimulationState
{
    public float Yaw { get; set; }
    public float Pitch { get; set; } = 2.0f;
    public float VelocityY { get; set; }
    public bool IsGrounded { get; set; } = true;
    public bool IsCrouching { get; set; }
    public bool IsAds { get; set; }
    public bool IsAdsKeyToggled { get; set; }
    public float EdgeTurnX { get; set; }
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
    public Dictionary<Entity, float> EnemyFireCooldowns { get; } = [];
}

public static class FpsSimulationHandler
{
    public static void Reset(FpsSimulationState state, Scene scene)
    {
        state.Yaw = 0.0f; state.Pitch = 2.0f; state.VelocityY = 0.0f; state.IsGrounded = true; state.IsCrouching = false; state.IsAds = state.IsAdsKeyToggled = false; state.EdgeTurnX = 0.0f;
        state.MagAmmo = 30; state.ReserveAmmo = 120; state.Armor = 50; state.Helmet = 25; state.Score = 0;
        state.ReloadTimer = state.FireCooldown = state.RecoilKick = state.MuzzleFlashTimer = state.HitMarkerTimer = 0.0f;
        state.Bullets.Clear(); state.RespawnTimers.Clear(); state.InitialX.Clear(); state.EnemyFireCooldowns.Clear();
        foreach (var e in scene.RootEntities) state.InitialX[e] = e.Transform.PositionX;
    }

    public static void HandleMouseMove(FpsSimulationState state, Point delta, bool rightButtonDown, Point mousePos = default, double sw = 0, double sh = 0)
    {
        state.IsAds = rightButtonDown || state.IsAdsKeyToggled; float sens = state.IsAds ? 0.22f : 0.36f;
        state.Yaw = (state.Yaw + (float)delta.X * sens) % 360.0f; state.Pitch = Math.Clamp(state.Pitch + (float)delta.Y * sens, -65.0f, 65.0f);
        state.EdgeTurnX = sw > 160 && mousePos.Y >= 0 && mousePos.Y <= sh ? (mousePos.X is >= 0 and < 56 ? -1.0f : (mousePos.X > sw - 56 && mousePos.X <= sw ? 1.0f : 0.0f)) : 0.0f;
    }

    public static void HandleKeyDown(FpsSimulationState state, Key key, List<SimFloatText> texts, Entity hero)
    {
        if (key is Key.C or Key.LeftCtrl) state.IsCrouching = !state.IsCrouching;
        else if (key == Key.F) { state.IsAdsKeyToggled = !state.IsAds; state.IsAds = state.IsAdsKeyToggled; }
        else if (key == Key.R && state.ReloadTimer <= 0.0f && state.MagAmmo < 30 && state.ReserveAmmo > 0)
        { state.ReloadTimer = 1.15f; texts.Add(new SimFloatText { X = hero.Transform.PositionX, Y = hero.Transform.PositionY + 2, Text = "ŞARJÖR DEĞİŞTİRİLİYOR...", Color = Brushes.Gold }); }
    }

    public static void FireWeapon(FpsSimulationState state, Scene scene, Entity hero, List<SimFloatText> texts, ref int gold)
    {
        if (state.ReloadTimer > 0.0f || state.FireCooldown > 0.0f) return;
        if (state.MagAmmo <= 0) { if (state.ReserveAmmo > 0) state.ReloadTimer = 1.15f; return; }
        state.MagAmmo--; state.FireCooldown = 0.11f; state.RecoilKick = state.IsAds ? 0.35f : 0.75f; state.MuzzleFlashTimer = 0.06f;
        float rad = MathF.PI / 180.0f, y = state.Yaw * rad, p = state.Pitch * rad;
        Vector3 forward = Vector3.Normalize(new Vector3(MathF.Sin(y) * MathF.Cos(p), -MathF.Sin(p), MathF.Cos(y) * MathF.Cos(p)));
        state.Pitch = Math.Clamp(state.Pitch - (state.IsAds ? 0.35f : 0.75f), -55.0f, 55.0f);
        Vector3 eyePos = new(hero.Transform.PositionX, hero.Transform.PositionY + (state.IsCrouching ? 0.95f : 1.65f), hero.Transform.PositionZ);
        var bullet = new FpsBullet { Position = eyePos + forward * 0.55f, Velocity = forward * 90.0f, Life = 1.1f, IsPlayerBullet = true, Damage = 35 };
        state.Bullets.Add(bullet);
        int dummyHp = 100;
        if (AdvanceBulletAndCheckHit(state, scene, hero, bullet, 0.22f, texts, ref dummyHp, ref gold)) state.Bullets.Remove(bullet);
    }

    private static bool AdvanceBulletAndCheckHit(FpsSimulationState state, Scene scene, Entity hero, FpsBullet b, float dt, List<SimFloatText> texts, ref int hp, ref int gold)
    {
        Vector3 p0 = b.Position, p1 = p0 + b.Velocity * dt, seg = p1 - p0;
        float segLen = seg.Length();
        if (segLen < 0.0001f) return false;
        Vector3 dir = seg / segLen;
        float wallDist = segLen + 0.01f;
        foreach (var cover in scene.RootEntities)
        {
            if (!cover.IsActive || cover.Tag != "SolidCover") continue;
            float hx = MathF.Abs(cover.Transform.ScaleX) * 0.5f, hy = MathF.Abs(cover.Transform.ScaleY) * 0.5f, hz = MathF.Abs(cover.Transform.ScaleZ) * 0.5f;
            Vector3 cPos = new(cover.Transform.PositionX, cover.Transform.PositionY, cover.Transform.PositionZ);
            float proj = Math.Clamp(Vector3.Dot(cPos - p0, dir), 0.0f, segLen);
            Vector3 pt = p0 + dir * proj;
            if (MathF.Abs(pt.X - cPos.X) <= hx && MathF.Abs(pt.Y - cPos.Y) <= hy && MathF.Abs(pt.Z - cPos.Z) <= hz && proj < wallDist) wallDist = proj;
        }
        bool hitWall = wallDist <= segLen;
        float maxCheckDist = hitWall ? wallDist : segLen;

        if (b.IsPlayerBullet)
        {
            Entity? bestTarget = null; float bestDist = maxCheckDist; bool isHeadshot = false;
            foreach (var ent in scene.RootEntities)
            {
                if (!ent.IsActive || ent.GetComponent<EnemyComponent>() is not { Health: > 0 }) continue;
                float sy = MathF.Max(0.4f, MathF.Abs(ent.Transform.ScaleY)), sxz = MathF.Max(0.4f, MathF.Max(MathF.Abs(ent.Transform.ScaleX), MathF.Abs(ent.Transform.ScaleZ)));
                Vector3 targetCenter = new(ent.Transform.PositionX, ent.Transform.PositionY + 1.0f * sy, ent.Transform.PositionZ);
                float proj = Math.Clamp(Vector3.Dot(targetCenter - p0, dir), 0.0f, maxCheckDist);
                Vector3 closest = p0 + dir * proj;
                float hitRadius = (ent.Tag == "PolygonTarget" ? 0.90f : 0.95f) * sxz;
                float dx = closest.X - targetCenter.X, dz = closest.Z - targetCenter.Z;
                if ((dx * dx + dz * dz) <= hitRadius * hitRadius && closest.Y >= ent.Transform.PositionY - 0.15f && closest.Y <= ent.Transform.PositionY + 2.15f * sy && proj <= bestDist)
                { bestDist = proj; bestTarget = ent; isHeadshot = closest.Y >= ent.Transform.PositionY + 1.40f * sy; }
            }
            if (bestTarget != null && bestTarget.GetComponent<EnemyComponent>() is { } hitEnemy)
            {
                int dmg = isHeadshot ? b.Damage * 2 : b.Damage;
                hitEnemy.Health = Math.Max(0, hitEnemy.Health - dmg); state.HitMarkerTimer = 0.18f; state.Score += isHeadshot ? 50 : 25;
                texts.Add(new SimFloatText { X = bestTarget.Transform.PositionX, Y = bestTarget.Transform.PositionY + 2.1f, Text = isHeadshot ? $"HEADSHOT! -{dmg}" : $"HIT -{dmg}", Color = isHeadshot ? Brushes.Gold : Brushes.OrangeRed });
                if (hitEnemy.Health <= 0) { bestTarget.IsActive = false; state.RespawnTimers[bestTarget] = bestTarget.Tag == "PolygonTarget" ? 2.5f : 5.5f; gold += hitEnemy.GoldDrop; state.Score += 100; }
                return true;
            }
        }
        else
        {
            Vector3 heroCenter = new(hero.Transform.PositionX, hero.Transform.PositionY + (state.IsCrouching ? 0.7f : 1.1f), hero.Transform.PositionZ);
            float proj = Math.Clamp(Vector3.Dot(heroCenter - p0, dir), 0.0f, maxCheckDist);
            Vector3 closest = p0 + dir * proj;
            float dx = closest.X - heroCenter.X, dz = closest.Z - heroCenter.Z;
            if ((dx * dx + dz * dz) <= 0.55f && MathF.Abs(closest.Y - heroCenter.Y) <= 0.95f) { ApplyPlayerDamage(state, hero, b.Damage, texts, ref hp); return true; }
        }
        if (hitWall) return true;
        b.Position = p1; b.Life -= dt;
        return b.Life <= 0.0f;
    }

    private static void ApplyPlayerDamage(FpsSimulationState state, Entity hero, int rawDmg, List<SimFloatText> texts, ref int hp)
    {
        if (state.Helmet > 0) { int absorb = Math.Min(state.Helmet, rawDmg / 2); state.Helmet -= absorb; rawDmg -= absorb; }
        if (state.Armor > 0) { int absorb = Math.Min(state.Armor, rawDmg); state.Armor -= absorb; rawDmg -= absorb; }
        hp -= Math.Max(2, rawDmg);
        if (hp <= 0) { hp = 100; state.Armor = 50; state.Helmet = 25; hero.Transform.PositionX = 0.0f; hero.Transform.PositionY = 0.0f; hero.Transform.PositionZ = -12.0f; texts.Add(new SimFloatText { X = 0, Y = 2, Text = "BAŞLANGIÇ NOKTASINDA YENİDEN DOĞULDU!", Color = Brushes.Cyan }); }
    }

    public static void Update(FpsSimulationState state, Scene scene, Entity hero, HashSet<Key> keys, List<SimFloatText> texts, ref int hp, int maxHp, ref int gold, float dt, ref float hazardCooldown)
    {
        if (keys.Contains(Key.Left) || keys.Contains(Key.Q)) state.Yaw = (state.Yaw - 115.0f * dt) % 360.0f;
        if (keys.Contains(Key.Right) || keys.Contains(Key.E)) state.Yaw = (state.Yaw + 115.0f * dt) % 360.0f;
        if (MathF.Abs(state.EdgeTurnX) > 0.01f) state.Yaw = (state.Yaw + state.EdgeTurnX * 110.0f * dt) % 360.0f;
        if (keys.Contains(Key.Up)) state.Pitch = Math.Clamp(state.Pitch - 75.0f * dt, -65.0f, 65.0f);
        if (keys.Contains(Key.Down)) state.Pitch = Math.Clamp(state.Pitch + 75.0f * dt, -65.0f, 65.0f);

        if (state.FireCooldown > 0.0f) state.FireCooldown = MathF.Max(0.0f, state.FireCooldown - dt);
        if (state.MuzzleFlashTimer > 0.0f) state.MuzzleFlashTimer = MathF.Max(0.0f, state.MuzzleFlashTimer - dt);
        if (state.HitMarkerTimer > 0.0f) state.HitMarkerTimer = MathF.Max(0.0f, state.HitMarkerTimer - dt);
        state.RecoilKick = MathF.Max(0.0f, state.RecoilKick - dt * 4.5f);
        if (state.ReloadTimer > 0.0f && (state.ReloadTimer -= dt) <= 0.0f) { int load = Math.Min(30 - state.MagAmmo, state.ReserveAmmo); state.MagAmmo += load; state.ReserveAmmo -= load; }

        float rad = state.Yaw * (MathF.PI / 180.0f), fwdX = MathF.Sin(rad), fwdZ = MathF.Cos(rad), rightX = MathF.Cos(rad), rightZ = -MathF.Sin(rad);
        float moveFwd = (keys.Contains(Key.W) ? 1f : 0f) - (keys.Contains(Key.S) ? 1f : 0f), moveStrafe = (keys.Contains(Key.D) ? 1f : 0f) - (keys.Contains(Key.A) ? 1f : 0f);
        float baseSpeed = state.IsCrouching ? 4.2f : (state.IsAds ? 5.0f : (keys.Contains(Key.LeftShift) ? 10.5f : 7.5f));
        float nx = Math.Clamp(hero.Transform.PositionX + (fwdX * moveFwd + rightX * moveStrafe) * baseSpeed * dt, -26.0f, 26.0f);
        float nz = Math.Clamp(hero.Transform.PositionZ + (fwdZ * moveFwd + rightZ * moveStrafe) * baseSpeed * dt, -22.0f, 34.0f);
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

        if (keys.Contains(Key.Space) && state.IsGrounded) { state.VelocityY = 6.5f; state.IsGrounded = false; }
        if (!state.IsGrounded || state.VelocityY > 0.0f || hero.Transform.PositionY > 0.0f)
        {
            state.VelocityY -= 16.5f * dt;
            float nextY = hero.Transform.PositionY + state.VelocityY * dt;
            if (nextY <= 0.0f) { hero.Transform.PositionY = 0.0f; state.VelocityY = 0.0f; state.IsGrounded = true; }
            else hero.Transform.PositionY = nextY;
        }

        for (int i = state.Bullets.Count - 1; i >= 0; i--)
            if (AdvanceBulletAndCheckHit(state, scene, hero, state.Bullets[i], dt, texts, ref hp, ref gold)) state.Bullets.RemoveAt(i);
        if (state.RespawnTimers.Count > 0)
            foreach (var kv in state.RespawnTimers.ToList())
                if ((state.RespawnTimers[kv.Key] = kv.Value - dt) <= 0.0f)
                { state.RespawnTimers.Remove(kv.Key); kv.Key.IsActive = true; if (kv.Key.GetComponent<EnemyComponent>() is { } ec) ec.Health = ec.MaxHealth; }

        foreach (var ent in scene.RootEntities)
        {
            if (!ent.IsActive || ent == hero) continue;
            float dist = MathF.Sqrt(MathF.Pow(ent.Transform.PositionX - hero.Transform.PositionX, 2) + MathF.Pow(ent.Transform.PositionZ - hero.Transform.PositionZ, 2));
            if (ent.Tag is "PickupHelmet" or "PickupArmor" or "PickupAmmo")
            {
                ent.Transform.RotationY = (ent.Transform.RotationY + 90.0f * dt) % 360.0f;
                if (dist < 1.75f)
                {
                    if (ent.Tag == "PickupHelmet") { state.Helmet = Math.Min(100, state.Helmet + 50); texts.Add(new SimFloatText { X = hero.Transform.PositionX, Y = 2, Text = "+50 TAKTİK KASK KUŞANILDI!", Color = Brushes.SpringGreen }); }
                    else if (ent.Tag == "PickupArmor") { state.Armor = Math.Min(100, state.Armor + 100); texts.Add(new SimFloatText { X = hero.Transform.PositionX, Y = 2, Text = "+100 KEVLAR ZIRH KUŞANILDI!", Color = Brushes.DeepSkyBlue }); }
                    else { state.ReserveAmmo += 60; texts.Add(new SimFloatText { X = hero.Transform.PositionX, Y = 2, Text = "+60 MERMİ (5.56mm) ALINDI!", Color = Brushes.Gold }); }
                    ent.IsActive = false; state.RespawnTimers[ent] = 7.0f;
                }
            }
            else if (ent.GetComponent<EnemyComponent>() is { Health: > 0 } ec)
            {
                float startX = state.InitialX.GetValueOrDefault(ent, ent.Transform.PositionX);
                if (ec.PatrolRange > 0.1f) { float dir = ent.Transform.RotationZ >= 0 ? 1.0f : -1.0f; ent.Transform.PositionX += dir * ec.MoveSpeed * dt; if (MathF.Abs(ent.Transform.PositionX - startX) > ec.PatrolRange) ent.Transform.RotationZ = -dir; }
                if (ent.Tag == "EnemyBot")
                {
                    float cd = state.EnemyFireCooldowns.GetValueOrDefault(ent, 1.2f) - dt;
                    if (dist < 28.0f && cd <= 0.0f)
                    {
                        cd = 1.65f; Vector3 botEye = new(ent.Transform.PositionX, ent.Transform.PositionY + 1.3f, ent.Transform.PositionZ);
                        Vector3 fireDir = Vector3.Normalize(new Vector3(hero.Transform.PositionX, hero.Transform.PositionY + (state.IsCrouching ? 0.7f : 1.2f), hero.Transform.PositionZ) - botEye);
                        state.Bullets.Add(new FpsBullet { Position = botEye + fireDir * 0.7f, Velocity = fireDir * 24.0f, Life = 1.5f, IsPlayerBullet = false, Damage = Math.Max(8, ec.Damage) });
                    }
                    state.EnemyFireCooldowns[ent] = cd;
                    if (dist < 2.1f && hazardCooldown <= 0.0f) { hazardCooldown = 0.85f; ApplyPlayerDamage(state, hero, ec.Damage, texts, ref hp); }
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

    public static void RenderFpsHudAndWeapon(Canvas canvas, Scene scene, Entity hero, FpsSimulationState state, int hp, int maxHp, int gold, double sw, double sh)
    {
        float eyeH = state.IsCrouching ? 0.95f : 1.65f, fov = state.IsAds ? 42.0f : 65.0f;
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
        hudStack.Children.Add(new TextBlock { Text = $"MERMİ: {state.MagAmmo}/{state.ReserveAmmo}  |  SKOR: {state.Score}  |  [{stance}]", Foreground = Brushes.White, FontSize = 11.5, FontWeight = FontWeights.Bold, VerticalAlignment = VerticalAlignment.Center });
        var hud = new Border { Background = Mesh3DRenderer.GetBrush(225, 15, 23, 42), BorderBrush = Mesh3DRenderer.GetBrush(56, 189, 248), BorderThickness = new Thickness(1.5), CornerRadius = new CornerRadius(6), Padding = new Thickness(12, 7, 12, 7), Child = hudStack, IsHitTestVisible = false };
        Canvas.SetLeft(hud, 14); Canvas.SetTop(hud, 12); canvas.Children.Add(hud);
        var help = new Border { Background = Mesh3DRenderer.GetBrush(195, 15, 23, 42), CornerRadius = new CornerRadius(4), Padding = new Thickness(10, 4, 10, 4), IsHitTestVisible = false, Child = new TextBlock { Text = "WASD: Hareket | Fare/Q-E/Yön: Nişan | Sol Tık: Ateş | Sağ Tık/F: Dürbün (ADS) | Space: Zıpla | R: Şarjör | C/Ctrl: Çömelme", Foreground = Mesh3DRenderer.GetBrush(148, 163, 184), FontSize = 10 } };
        Canvas.SetLeft(help, 14); Canvas.SetTop(help, sh - 34); canvas.Children.Add(help);
    }

    private static void AddHudBar(StackPanel parent, string label, double ratio, Color fill)
    {
        var wrap = new StackPanel { Orientation = Orientation.Horizontal, Margin = new Thickness(0, 0, 12, 0), VerticalAlignment = VerticalAlignment.Center };
        wrap.Children.Add(new TextBlock { Text = label + " ", Foreground = Brushes.White, FontSize = 11, FontWeight = FontWeights.Bold, VerticalAlignment = VerticalAlignment.Center });
        var bg = new Border { Width = 68, Height = 12, Background = Mesh3DRenderer.GetBrush(30, 41, 59), BorderBrush = Mesh3DRenderer.GetBrush(100, 116, 139), BorderThickness = new Thickness(1), CornerRadius = new CornerRadius(2), Child = new Rectangle { Width = Math.Max(0, 64 * Math.Clamp(ratio, 0.0, 1.0)), Height = 8, Fill = Mesh3DRenderer.GetBrush(fill), HorizontalAlignment = HorizontalAlignment.Left } };
        wrap.Children.Add(bg); parent.Children.Add(wrap);
    }
}
