using System.Numerics;
using System.Windows.Media;
using GameEngine.Editor.Models;
using GameEngine.Editor.Views;

namespace GameEngine.Editor.Services;

public static class FpsWeaponHandler
{
    public static void InitializeWeapons(FpsSimulationState state)
    {
        state.Weapons.Clear();
        state.Weapons.Add(new FpsWeaponSlotState { Name = "AK-47 PİYADE TÜFEĞİ", MeshPath = "@assets://models/ak47.obj", MagAmmo = 30, MagCapacity = 30, ReserveAmmo = 150, Damage = 38, FireRate = 0.105f, ReloadDuration = 1.85f, Recoil = 0.65f, IsMelee = false, SfxFire = "sfx_rifle_shot.wav" });
        state.Weapons.Add(new FpsWeaponSlotState { Name = "FN P90 HAFİF MAKİNELİ", MeshPath = "@assets://models/p90_smg.obj", MagAmmo = 50, MagCapacity = 50, ReserveAmmo = 200, Damage = 24, FireRate = 0.065f, ReloadDuration = 1.65f, Recoil = 0.40f, IsMelee = false, SfxFire = "sfx_smg_shot.wav" });
        state.Weapons.Add(new FpsWeaponSlotState { Name = "GLOCK-19 TABANCA", MeshPath = "@assets://models/glock_pistol.obj", MagAmmo = 17, MagCapacity = 17, ReserveAmmo = 102, Damage = 28, FireRate = 0.18f, ReloadDuration = 1.25f, Recoil = 0.35f, IsMelee = false, SfxFire = "sfx_pistol_shot.wav" });
        state.Weapons.Add(new FpsWeaponSlotState { Name = "KOMANDO BIÇAĞI", MeshPath = "@assets://models/combat_knife.obj", MagAmmo = 1, MagCapacity = 1, ReserveAmmo = 0, Damage = 60, FireRate = 0.45f, ReloadDuration = 0.0f, Recoil = 0.10f, IsMelee = true, SfxFire = "sfx_knife_slash.wav" });
        state.Weapons.Add(new FpsWeaponSlotState { Name = "SPAS-12 POMPALI TÜFEK", MeshPath = "@assets://models/spas12_shotgun.obj", MagAmmo = 8, MagCapacity = 8, ReserveAmmo = 48, Damage = 22, FireRate = 0.75f, ReloadDuration = 2.2f, Recoil = 1.20f, IsMelee = false, SfxFire = "sfx_rifle_shot.wav" });
        state.ActiveWeaponIndex = 0;
    }

    public static void SwitchWeapon(FpsSimulationState state, int newIndex, List<SimFloatText> texts, Entity hero)
    {
        if (state.Weapons.Count == 0 || newIndex < 0 || newIndex >= state.Weapons.Count || newIndex == state.ActiveWeaponIndex) return;
        state.ActiveWeaponIndex = newIndex;
        state.ReloadTimer = 0.0f;
        state.FireCooldown = 0.25f;
        FpsAudioService.PlaySfx("sfx_equip.wav");
        texts.Add(new SimFloatText { X = hero.Transform.PositionX, Y = hero.Transform.PositionY + 2.0f, Text = $"SİLAH: {state.ActiveWeapon.Name}", Color = Brushes.Cyan });
    }

    public static void StartReload(FpsSimulationState state, List<SimFloatText> texts, Entity hero)
    {
        var wp = state.ActiveWeapon;
        if (wp.IsMelee || state.ReloadTimer > 0.0f || wp.MagAmmo >= wp.MagCapacity || wp.ReserveAmmo <= 0) return;
        state.ReloadTimer = wp.ReloadDuration;
        FpsAudioService.PlaySfx("sfx_reload.wav");
        texts.Add(new SimFloatText { X = hero.Transform.PositionX, Y = hero.Transform.PositionY + 2.0f, Text = $"{wp.Name} ŞARJÖR DEĞİŞTİRİLİYOR...", Color = Brushes.Gold });
    }

    public static void FireWeapon(FpsSimulationState state, Scene scene, Entity hero, List<SimFloatText> texts, ref int gold)
    {
        var wp = state.ActiveWeapon;
        if (state.ReloadTimer > 0.0f || state.FireCooldown > 0.0f) return;
        if (wp.IsMelee)
        {
            PerformMeleeSlash(state, scene, hero, wp, texts, ref gold);
            return;
        }
        if (wp.MagAmmo <= 0)
        {
            if (wp.ReserveAmmo > 0) StartReload(state, texts, hero);
            return;
        }
        wp.MagAmmo--;
        state.FireCooldown = wp.FireRate;
        state.RecoilKick = state.IsAds ? wp.Recoil * 0.5f : wp.Recoil;
        state.MuzzleFlashTimer = 0.06f;
        state.NoiseRadius = 36.0f;
        FpsAudioService.PlaySfx(wp.SfxFire);
        float rad = MathF.PI / 180.0f, y = state.Yaw * rad, p = state.Pitch * rad;
        Vector3 forward = Vector3.Normalize(new Vector3(MathF.Sin(y) * MathF.Cos(p), -MathF.Sin(p), MathF.Cos(y) * MathF.Cos(p)));
        state.Pitch = Math.Clamp(state.Pitch - (state.IsAds ? wp.Recoil * 0.45f : wp.Recoil * 0.9f), -55.0f, 55.0f);
        Vector3 eyePos = new(hero.Transform.PositionX, hero.Transform.PositionY + (state.IsCrouching ? 0.95f : (state.IsProne ? 0.35f : 1.65f)), hero.Transform.PositionZ);

        if (wp.Name.Contains("POMPALI", StringComparison.OrdinalIgnoreCase))
        {
            for (int s = 0; s < 6; s++)
            {
                float spreadX = (Random.Shared.NextSingle() - 0.5f) * 0.08f;
                float spreadY = (Random.Shared.NextSingle() - 0.5f) * 0.08f;
                Vector3 pelletDir = Vector3.Normalize(forward + new Vector3(spreadX, spreadY, spreadX * 0.5f));
                var pellet = new FpsBullet { Position = eyePos + pelletDir * 0.55f, Velocity = pelletDir * 80.0f, Life = 0.65f, IsPlayerBullet = true, Damage = wp.Damage };
                state.Bullets.Add(pellet);
                int dummyHp = 100;
                if (AdvanceBulletAndCheckHit(state, scene, hero, pellet, 0.22f, texts, ref dummyHp, ref gold)) state.Bullets.Remove(pellet);
            }
        }
        else
        {
            var bullet = new FpsBullet { Position = eyePos + forward * 0.55f, Velocity = forward * 95.0f, Life = 1.1f, IsPlayerBullet = true, Damage = wp.Damage };
            state.Bullets.Add(bullet);
            int dummyHp = 100;
            if (AdvanceBulletAndCheckHit(state, scene, hero, bullet, 0.22f, texts, ref dummyHp, ref gold)) state.Bullets.Remove(bullet);
        }
    }

    private static void PerformMeleeSlash(FpsSimulationState state, Scene scene, Entity hero, FpsWeaponSlotState wp, List<SimFloatText> texts, ref int gold)
    {
        state.FireCooldown = wp.FireRate;
        state.RecoilKick = 0.25f;
        state.NoiseRadius = 2.5f;
        FpsAudioService.PlaySfx("sfx_knife_slash.wav");
        float rad = MathF.PI / 180.0f, y = state.Yaw * rad, p = state.Pitch * rad;
        Vector3 forward = Vector3.Normalize(new Vector3(MathF.Sin(y) * MathF.Cos(p), -MathF.Sin(p), MathF.Cos(y) * MathF.Cos(p)));
        Vector3 eyePos = new(hero.Transform.PositionX, hero.Transform.PositionY + (state.IsCrouching ? 0.95f : (state.IsProne ? 0.35f : 1.65f)), hero.Transform.PositionZ);
        Entity? hitEnemyEnt = null;
        float bestDist = 2.65f;
        foreach (var ent in scene.RootEntities)
        {
            if (!ent.IsActive || ent.GetComponent<EnemyComponent>() is not { Health: > 0 }) continue;
            Vector3 entPos = new(ent.Transform.PositionX, ent.Transform.PositionY + 1.0f, ent.Transform.PositionZ);
            Vector3 toEnt = entPos - eyePos;
            float dist = toEnt.Length();
            if (dist > bestDist) continue;
            float dot = Vector3.Dot(forward, Vector3.Normalize(toEnt));
            if (dot > 0.65f)
            {
                bestDist = dist;
                hitEnemyEnt = ent;
            }
        }

        if (hitEnemyEnt != null && hitEnemyEnt.GetComponent<EnemyComponent>() is { } ec)
        {
            FpsAudioService.PlaySfx("sfx_knife_hit.wav");
            float enemyRad = hitEnemyEnt.Transform.RotationY * (MathF.PI / 180.0f);
            Vector3 enemyFwd = new(MathF.Sin(enemyRad), 0.0f, MathF.Cos(enemyRad));
            bool isBackstab = Vector3.Dot(enemyFwd, forward) > 0.25f || state.IsSneaking;
            int dmg = isBackstab ? wp.Damage * 3 : wp.Damage;
            ec.Health = Math.Max(0, ec.Health - dmg);
            state.HitMarkerTimer = 0.25f;
            state.Score += isBackstab ? 75 : 20;
            string txt = isBackstab ? $"ARKADAN BIÇAKLAMA! (BACKSTAB) -{dmg}" : $"BIÇAK DARBESİ! -{dmg}";
            texts.Add(new SimFloatText { X = hitEnemyEnt.Transform.PositionX, Y = hitEnemyEnt.Transform.PositionY + 2.1f, Text = txt, Color = isBackstab ? Brushes.Gold : Brushes.OrangeRed });
            if (ec.Health <= 0)
            {
                hitEnemyEnt.IsActive = false;
                state.RespawnTimers[hitEnemyEnt] = 6.0f;
                gold += ec.GoldDrop;
                state.Score += 120;
            }
        }
    }

    public static bool AdvanceBulletAndCheckHit(FpsSimulationState state, Scene scene, Entity hero, FpsBullet b, float dt, List<SimFloatText> texts, ref int hp, ref int gold)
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
            Entity? bestTarget = null;
            float bestDist = maxCheckDist;
            bool isHeadshot = false;
            foreach (var ent in scene.RootEntities)
            {
                if (!ent.IsActive || ent.GetComponent<EnemyComponent>() is not { Health: > 0 }) continue;
                float sy = MathF.Max(0.4f, MathF.Abs(ent.Transform.ScaleY)), sxz = MathF.Max(0.4f, MathF.Max(MathF.Abs(ent.Transform.ScaleX), MathF.Abs(ent.Transform.ScaleZ)));
                Vector3 targetCenter = new(ent.Transform.PositionX, ent.Transform.PositionY + 1.0f * sy, ent.Transform.PositionZ);
                float proj = Math.Clamp(Vector3.Dot(targetCenter - p0, dir), 0.0f, maxCheckDist);
                Vector3 closest = p0 + dir * proj;
                float hitRadius = 0.95f * sxz;
                float dx = closest.X - targetCenter.X, dz = closest.Z - targetCenter.Z;
                if ((dx * dx + dz * dz) <= hitRadius * hitRadius && closest.Y >= ent.Transform.PositionY - 0.15f && closest.Y <= ent.Transform.PositionY + 2.15f * sy && proj <= bestDist)
                {
                    bestDist = proj;
                    bestTarget = ent;
                    isHeadshot = closest.Y >= ent.Transform.PositionY + 1.40f * sy;
                }
            }
            if (bestTarget != null && bestTarget.GetComponent<EnemyComponent>() is { } hitEnemy)
            {
                FpsAudioService.PlaySfx("sfx_creature_hit.wav");
                int dmg = isHeadshot ? b.Damage * 2 : b.Damage;
                hitEnemy.Health = Math.Max(0, hitEnemy.Health - dmg);
                state.HitMarkerTimer = 0.18f;
                state.Score += isHeadshot ? 50 : 25;
                texts.Add(new SimFloatText { X = bestTarget.Transform.PositionX, Y = bestTarget.Transform.PositionY + 2.1f, Text = isHeadshot ? $"KAFADAN VURUŞ! (HEADSHOT) -{dmg}" : $"İSABET -{dmg}", Color = isHeadshot ? Brushes.Gold : Brushes.OrangeRed });
                if (hitEnemy.Health <= 0)
                {
                    bestTarget.IsActive = false;
                    state.RespawnTimers[bestTarget] = 6.0f;
                    gold += hitEnemy.GoldDrop;
                    state.Score += 100;
                }
                return true;
            }
        }
        else
        {
            float eyeOffset = state.IsCrouching ? 0.7f : (state.IsProne ? 0.3f : 1.1f);
            Vector3 heroCenter = new(hero.Transform.PositionX, hero.Transform.PositionY + eyeOffset, hero.Transform.PositionZ);
            float proj = Math.Clamp(Vector3.Dot(heroCenter - p0, dir), 0.0f, maxCheckDist);
            Vector3 closest = p0 + dir * proj;
            float dx = closest.X - heroCenter.X, dz = closest.Z - heroCenter.Z;
            if ((dx * dx + dz * dz) <= 0.55f && MathF.Abs(closest.Y - heroCenter.Y) <= 0.95f)
            {
                ApplyPlayerDamage(state, hero, b.Damage, texts, ref hp);
                return true;
            }
        }
        if (hitWall) return true;
        b.Position = p1;
        b.Life -= dt;
        return b.Life <= 0.0f;
    }

    public static void ApplyPlayerDamage(FpsSimulationState state, Entity hero, int rawDmg, List<SimFloatText> texts, ref int hp)
    {
        int def = state.Equipment.GetTotalDefense();
        if (def > 0)
        {
            int mitigation = (rawDmg * def) / (def + 100);
            rawDmg = Math.Max(1, rawDmg - mitigation);
        }
        if (state.Helmet > 0)
        {
            int absorb = Math.Min(state.Helmet, rawDmg / 2);
            state.Helmet -= absorb;
            rawDmg -= absorb;
        }
        if (state.Armor > 0)
        {
            int absorb = Math.Min(state.Armor, rawDmg);
            state.Armor -= absorb;
            rawDmg -= absorb;
        }
        hp -= Math.Max(2, rawDmg);
        texts.Add(new SimFloatText { X = hero.Transform.PositionX, Y = hero.Transform.PositionY + 2.2f, Text = $"-{rawDmg} HP HASAR ALINDI!", Color = Brushes.Red });
        if (hp <= 0)
        {
            hp = 100;
            state.Armor = 50;
            state.Helmet = 35;
            hero.Transform.PositionX = 0.0f;
            hero.Transform.PositionY = 0.0f;
            hero.Transform.PositionZ = -12.0f;
            texts.Add(new SimFloatText { X = 0, Y = 2, Text = "HASTANE GİRİŞİNDE YENİDEN DOĞULDU!", Color = Brushes.Cyan });
        }
    }
}
