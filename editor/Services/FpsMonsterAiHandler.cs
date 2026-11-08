using System.Numerics;
using System.Windows.Media;
using GameEngine.Editor.Models;
using GameEngine.Editor.Views;

namespace GameEngine.Editor.Services;

public static class FpsMonsterAiHandler
{
    public static void UpdateMonstersAndPickups(FpsSimulationState state, Scene scene, Entity hero, List<SimFloatText> texts, ref int hp, int maxHp, ref int gold, float dt, ref float hazardCooldown)
    {
        Vector3 heroPos = new(hero.Transform.PositionX, hero.Transform.PositionY, hero.Transform.PositionZ);
        foreach (var ent in scene.RootEntities)
        {
            if (!ent.IsActive || ent == hero) continue;
            float dist = MathF.Sqrt(MathF.Pow(ent.Transform.PositionX - hero.Transform.PositionX, 2) + MathF.Pow(ent.Transform.PositionZ - hero.Transform.PositionZ, 2));
            if (ent.Tag is "PickupHelmet" or "PickupArmor" or "PickupAmmo" or "PickupHealth")
            {
                ent.Transform.RotationY = (ent.Transform.RotationY + 80.0f * dt) % 360.0f;
                if (dist < 1.85f)
                {
                    HandlePickup(state, ent, hero, texts, ref hp, maxHp);
                }
            }
            else if (ent.GetComponent<EnemyComponent>() is { Health: > 0 } ec)
            {
                UpdateSingleMonster(state, ent, ec, hero, heroPos, dist, texts, ref hp, dt, ref hazardCooldown);
            }
        }
    }

    private static void HandlePickup(FpsSimulationState state, Entity ent, Entity hero, List<SimFloatText> texts, ref int hp, int maxHp)
    {
        FpsAudioService.PlaySfx("sfx_equip.wav");
        if (ent.Tag == "PickupHelmet")
        {
            state.Equipment.HasHelmet = true;
            state.Helmet = Math.Min(100, state.Helmet + 50);
            texts.Add(new SimFloatText { X = hero.Transform.PositionX, Y = 2.0f, Text = "+50 TAKTİK KASK KUŞANILDI!", Color = Brushes.SpringGreen });
        }
        else if (ent.Tag == "PickupArmor")
        {
            state.Equipment.HasJacket = true;
            state.Armor = Math.Min(100, state.Armor + 100);
            texts.Add(new SimFloatText { X = hero.Transform.PositionX, Y = 2.0f, Text = "+100 KEVLAR YELEK KUŞANILDI!", Color = Brushes.DeepSkyBlue });
        }
        else if (ent.Tag == "PickupHealth")
        {
            hp = Math.Min(maxHp, hp + 40);
            texts.Add(new SimFloatText { X = hero.Transform.PositionX, Y = 2.0f, Text = "+40 İLK YARDIM KİTİ KULLANILDI!", Color = Brushes.LimeGreen });
        }
        else
        {
            var wp = state.ActiveWeapon;
            wp.ReserveAmmo += wp.MagCapacity * 2;
            texts.Add(new SimFloatText { X = hero.Transform.PositionX, Y = 2.0f, Text = $"+{wp.MagCapacity * 2} ŞARJÖR MERMİSİ ALINDI!", Color = Brushes.Gold });
        }
        ent.IsActive = false;
        state.RespawnTimers[ent] = 12.0f;
    }

    private static void UpdateSingleMonster(FpsSimulationState state, Entity ent, EnemyComponent ec, Entity hero, Vector3 heroPos, float dist, List<SimFloatText> texts, ref int hp, float dt, ref float hazardCooldown)
    {
        Vector3 entPos = new(ent.Transform.PositionX, ent.Transform.PositionY, ent.Transform.PositionZ);
        Vector3 toHero = heroPos - entPos;
        float dirAngle = ent.Transform.RotationY * (MathF.PI / 180.0f);
        Vector3 monsterFwd = new(MathF.Sin(dirAngle), 0.0f, MathF.Cos(dirAngle));
        bool canHear = dist <= MathF.Max(3.0f, state.NoiseRadius);
        bool canSee = dist < 24.0f && Vector3.Dot(monsterFwd, Vector3.Normalize(toHero)) > 0.0f;
        bool isChasing = canHear || canSee || dist < 8.0f;

        float growlCd = state.MonsterGrowlTimers.GetValueOrDefault(ent, 3.5f) - dt;
        if (growlCd <= 0.0f && dist < 22.0f)
        {
            growlCd = 4.5f + (Random.Shared.NextSingle() * 3.0f);
            FpsAudioService.PlaySfx("sfx_creature_growl.wav");
        }
        state.MonsterGrowlTimers[ent] = growlCd;

        if (isChasing)
        {
            if (dist < 16.0f && state.AmbushTriggered.Add(ent))
            {
                state.JumpScareTimer = 0.55f;
                state.DamageFlashTimer = MathF.Max(state.DamageFlashTimer, 0.35f);
                FpsAudioService.PlaySfx("sfx_creature_growl.wav");
                texts.Add(new SimFloatText { X = hero.Transform.PositionX, Y = 2.4f, Text = "KARANLIKTAN PUSU! (JUMP SCARE)", Color = Brushes.Crimson });
            }
            float targetYaw = MathF.Atan2(toHero.X, toHero.Z) * (180.0f / MathF.PI);
            ent.Transform.RotationY = targetYaw;
            Vector3 moveDir = Vector3.Normalize(new Vector3(toHero.X, 0.0f, toHero.Z));
            if (dist > 1.55f)
            {
                float lungeBoost = (dist < 2.85f && hazardCooldown <= 0.25f) ? 1.65f : 1.0f;
                Vector3 step = moveDir * (ec.MoveSpeed * lungeBoost * dt);
                ent.Transform.PositionX += step.X;
                ent.Transform.PositionZ += step.Z;
            }
            if (dist < 2.05f && hazardCooldown <= 0.0f)
            {
                hazardCooldown = 1.05f;
                state.DamageFlashTimer = 0.45f;
                state.RecoilKick = MathF.Max(state.RecoilKick, 0.85f);
                state.Pitch = Math.Clamp(state.Pitch - 4.5f, -80.0f, 80.0f);
                hero.Transform.PositionX = Math.Clamp(hero.Transform.PositionX + moveDir.X * 0.35f, -32.0f, 32.0f);
                hero.Transform.PositionZ = Math.Clamp(hero.Transform.PositionZ + moveDir.Z * 0.35f, -32.0f, 52.0f);
                FpsAudioService.PlaySfx("sfx_creature_attack.wav");
                FpsWeaponHandler.ApplyPlayerDamage(state, hero, ec.Damage, texts, ref hp);
            }
        }
        else
        {
            float startX = state.InitialX.GetValueOrDefault(ent, ent.Transform.PositionX);
            if (ec.PatrolRange > 0.1f)
            {
                float dir = ent.Transform.RotationZ >= 0.0f ? 1.0f : -1.0f;
                ent.Transform.PositionX += dir * (ec.MoveSpeed * 0.5f) * dt;
                ent.Transform.RotationY = dir > 0.0f ? 90.0f : 270.0f;
                if (MathF.Abs(ent.Transform.PositionX - startX) > ec.PatrolRange) ent.Transform.RotationZ = -dir;
            }
        }
    }
}
