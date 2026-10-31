using System.Windows;
using System.Windows.Media;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public static class DungeonSimulationHandler
{
    public static readonly string[] WeaponNames = ["BIÇAK", "KILIÇ", "BALTA", "BÜYÜK KILIÇ", "SAVAŞ ÇEKİCİ"];
    public static readonly int[] WeaponDamages = [15, 35, 65, 110, 180];
    public static readonly int[] WeaponUpgradeCosts = [40, 80, 150, 250, 0];
    private static float s_damageCooldown;
    private static float s_bowCooldown;

    public static void HandleAttack(Scene scene, Entity hero, List<SimArrow> arrows, List<SimFloatText> texts, ref int ammo, ref int gold, ref int potions, int weaponTier, bool isRanged, Point mouseWorld)
    {
        float heroX = hero.Transform.PositionX, heroY = hero.Transform.PositionY;
        if (isRanged)
        {
            if (s_bowCooldown > 0.0f) return;
            var bow = hero.GetComponent<BowComponent>();
            if (ammo <= 0)
            {
                texts.Add(new SimFloatText { X = heroX, Y = heroY + 20, Text = "OK TÜKENDİ!", Color = Brushes.Red });
                return;
            }
            ammo--;
            if (bow != null) bow.Ammo = ammo;
            s_bowCooldown = bow?.FireRate ?? 0.25f;
            float speed = bow?.ArrowSpeed ?? 450.0f;
            int arrowDmg = bow?.Damage ?? 20;
            float deltaX = (float)mouseWorld.X - heroX, deltaY = (float)mouseWorld.Y - heroY;
            float length = MathF.Max(0.01f, MathF.Sqrt(deltaX * deltaX + deltaY * deltaY));
            arrows.Add(new SimArrow { X = heroX, Y = heroY, Vx = (deltaX / length) * speed, Vy = (deltaY / length) * speed, Damage = arrowDmg, IsPlayer = true });
            return;
        }

        int meleeDamage = weaponTier < WeaponDamages.Length ? WeaponDamages[weaponTier] : 15;
        foreach (var entity in scene.RootEntities)
        {
            if (!entity.IsActive) continue;
            var wall = entity.GetComponent<DestructibleWallComponent>();
            var enemy = entity.GetComponent<EnemyComponent>();
            float entityX = entity.Transform.PositionX, entityY = entity.Transform.PositionY;
            float distance = MathF.Sqrt(MathF.Pow(entityX - heroX, 2) + MathF.Pow(entityY - heroY, 2));
            if (distance <= 60.0f)
            {
                if (wall != null && wall.Health > 0)
                {
                    wall.Health--;
                    texts.Add(new SimFloatText { X = entityX, Y = entityY + 15, Text = $"-1 HP ({wall.Health} kaldı)", Color = Brushes.Orange });
                    if (wall.Health <= 0)
                    {
                        entity.IsActive = false;
                        texts.Add(new SimFloatText { X = entityX, Y = entityY + 25, Text = $"GİZLİ ODA AÇILDI! {wall.RevealRoomName}", Color = Brushes.Yellow });
                    }
                }
                else if (enemy != null && enemy.Health > 0)
                {
                    enemy.Health -= meleeDamage;
                    texts.Add(new SimFloatText { X = entityX, Y = entityY + 15, Text = $"-{meleeDamage}", Color = Brushes.Crimson });
                    if (enemy.Health <= 0)
                    {
                        entity.IsActive = false;
                        gold += enemy.GoldDrop;
                        texts.Add(new SimFloatText { X = entityX, Y = entityY + 25, Text = $"+{enemy.GoldDrop} Altın!", Color = Brushes.Gold });
                        if (Random.Shared.Next(0, 100) < 35)
                        {
                            potions++;
                            texts.Add(new SimFloatText { X = entityX, Y = entityY + 40, Text = "+1 İKSİR!", Color = Brushes.LightGreen });
                        }
                    }
                }
            }
        }
    }

    public static void HandleInteract(
        Scene scene,
        Entity hero,
        List<SimFloatText> texts,
        ref int gold,
        ref int weaponTier,
        ref int level,
        ref int potions,
        ref int heroHp,
        int heroMaxHp)
    {
        float heroX = hero.Transform.PositionX, heroY = hero.Transform.PositionY;
        var shrine = scene.RootEntities.FirstOrDefault(e => e.IsActive && e.Name.Contains("Shrine", StringComparison.OrdinalIgnoreCase));
        if (shrine != null && MathF.Sqrt(MathF.Pow(shrine.Transform.PositionX - heroX, 2) + MathF.Pow(shrine.Transform.PositionY - heroY, 2)) < 55.0f)
        {
            heroHp = heroMaxHp; potions++;
            texts.Add(new SimFloatText { X = heroX, Y = heroY + 30, Text = "ŞİFA TAPINAĞI: TAM CAN & +1 İKSİR!", Color = Brushes.Cyan });
            return;
        }
        var portal = scene.RootEntities.FirstOrDefault(e => e.Name.Contains("Portal") || e.Name.Contains("Exit"));
        if (portal != null)
        {
            float portalDist = MathF.Sqrt(MathF.Pow(portal.Transform.PositionX - heroX, 2) + MathF.Pow(portal.Transform.PositionY - heroY, 2));
            if (portalDist < 60.0f)
            {
                int remainingEnemies = scene.RootEntities.Count(e => e.IsActive && e.HasComponent<EnemyComponent>() && (e.GetComponent<EnemyComponent>()?.Health ?? 0) > 0);
                if (remainingEnemies == 0)
                {
                    if (level < 20)
                    {
                        level++;
                        texts.Add(new SimFloatText { X = heroX, Y = heroY + 35, Text = $"KAT {level} / 20 GEÇİLDİ!", Color = Brushes.Cyan });
                        RespawnLevel(scene, level);
                        hero.Transform.PositionX = 0; hero.Transform.PositionY = 0;
                        return;
                    }
                    texts.Add(new SimFloatText { X = heroX, Y = heroY + 35, Text = "*** ZİNDAN FETHEDİLDİ! ZAFER! ***", Color = Brushes.Gold });
                    return;
                }
                texts.Add(new SimFloatText { X = heroX, Y = heroY + 25, Text = $"KAPI KİLİTLİ! {remainingEnemies} CANAVAR KALDI", Color = Brushes.OrangeRed });
                return;
            }
        }

        foreach (var entity in scene.RootEntities)
        {
            if (!entity.IsActive) continue;
            var chest = entity.GetComponent<ChestComponent>();
            if (chest != null && !chest.IsOpened)
            {
                float distance = MathF.Sqrt(MathF.Pow(entity.Transform.PositionX - heroX, 2) + MathF.Pow(entity.Transform.PositionY - heroY, 2));
                if (distance < 50.0f)
                {
                    chest.IsOpened = true;
                    gold += chest.GoldReward;
                    potions++;
                    texts.Add(new SimFloatText { X = entity.Transform.PositionX, Y = entity.Transform.PositionY + 25, Text = $"SANDIK AÇILDI! +{chest.GoldReward} Altın +1 İksir", Color = Brushes.Gold });
                    return;
                }
            }
        }

        if (weaponTier < 4)
        {
            int cost = WeaponUpgradeCosts[weaponTier];
            if (gold >= cost)
            {
                gold -= cost;
                weaponTier++;
                texts.Add(new SimFloatText { X = heroX, Y = heroY + 30, Text = $"SİLAH GELİŞTİRİLDİ: {WeaponNames[weaponTier]}!", Color = Brushes.Gold });
            }
            else
            {
                texts.Add(new SimFloatText { X = heroX, Y = heroY + 30, Text = $"YETERSİZ ALTIN! ({cost} Altın Gerekli)", Color = Brushes.OrangeRed });
            }
        }
        else
        {
            texts.Add(new SimFloatText { X = heroX, Y = heroY + 30, Text = "SİLAH SON SEVİYEDE!", Color = Brushes.Silver });
        }
    }

    public static void HandleDrinkPotion(Entity hero, List<SimFloatText> texts, ref int heroHp, int heroMaxHp, ref int potions)
    {
        float heroX = hero.Transform.PositionX, heroY = hero.Transform.PositionY;
        if (potions > 0 && heroHp < heroMaxHp)
        {
            potions--;
            int healAmount = Math.Min(35, heroMaxHp - heroHp);
            heroHp += healAmount;
            texts.Add(new SimFloatText { X = heroX, Y = heroY + 25, Text = $"+{healAmount} HP", Color = Brushes.LightGreen });
        }
        else if (potions <= 0)
        {
            texts.Add(new SimFloatText { X = heroX, Y = heroY + 25, Text = "İKSİR TÜKENDİ!", Color = Brushes.Red });
        }
        else
        {
            texts.Add(new SimFloatText { X = heroX, Y = heroY + 25, Text = "CAN ZATEN DOLU!", Color = Brushes.Silver });
        }
    }

    public static void UpdateEnemies(Scene scene, Entity hero, List<SimFloatText> texts, ref int heroHp, ref int gold, ref int level, float deltaTime)
    {
        if (s_damageCooldown > 0.0f) s_damageCooldown = MathF.Max(0.0f, s_damageCooldown - deltaTime);
        float heroX = hero.Transform.PositionX, heroY = hero.Transform.PositionY;
        foreach (var entity in scene.RootEntities)
        {
            if (!entity.IsActive || entity.GetComponent<EnemyComponent>() is not { Health: > 0 } enemy) continue;
            float deltaX = heroX - entity.Transform.PositionX, deltaY = heroY - entity.Transform.PositionY;
            float distance = MathF.Sqrt(deltaX * deltaX + deltaY * deltaY);
            if (enemy.Health <= Math.Max(1, enemy.MaxHealth / 4) && distance < enemy.AggroRadius && distance > 1.0f)
            {
                enemy.AiState = "Flee";
                entity.Transform.PositionX -= (deltaX / distance) * enemy.MoveSpeed * deltaTime;
                entity.Transform.PositionY -= (deltaY / distance) * enemy.MoveSpeed * deltaTime;
            }
            else if (distance < enemy.AggroRadius && distance > 22.0f)
            {
                enemy.AiState = "Chase";
                entity.Transform.PositionX += (deltaX / distance) * enemy.MoveSpeed * deltaTime;
                entity.Transform.PositionY += (deltaY / distance) * enemy.MoveSpeed * deltaTime;
            }
            else if (distance <= 24.0f)
            {
                enemy.AiState = "Attack";
                if (s_damageCooldown <= 0.0f)
                {
                    s_damageCooldown = 0.8f;
                    int damage = Math.Max(1, enemy.AttackDamage - (hero.GetComponent<ArmorComponent>()?.DamageReduction ?? 0));
                    heroHp -= damage;
                    texts.Add(new SimFloatText { X = heroX, Y = heroY + 20, Text = $"-{damage} HP", Color = Brushes.Crimson });
                    if (heroHp <= 0) { heroHp = 100; hero.Transform.PositionX = 0; hero.Transform.PositionY = 0; texts.Add(new SimFloatText { X = 0, Y = 0, Text = "KAHRAMAN DÜŞTÜ... YENİDEN DOĞDU!", Color = Brushes.Red }); }
                }
            }
            else enemy.AiState = distance < enemy.AggroRadius * 1.4f ? "Alert" : (enemy.AiState == "Patrol" ? "Patrol" : "Idle");
        }
    }

    public static void UpdateArrows(Scene scene, List<SimArrow> arrows, List<SimFloatText> texts, ref int gold, float deltaTime, Entity? hero = null)
    {
        if (s_bowCooldown > 0.0f) s_bowCooldown = MathF.Max(0.0f, s_bowCooldown - deltaTime);
        int fallbackDmg = hero?.GetComponent<BowComponent>()?.Damage ?? 20;
        for (int arrowIndex = arrows.Count - 1; arrowIndex >= 0; arrowIndex--)
        {
            var arrow = arrows[arrowIndex];
            arrow.X += arrow.Vx * deltaTime; arrow.Y += arrow.Vy * deltaTime; arrow.Life -= deltaTime;
            if (arrow.Life <= 0) { arrows.RemoveAt(arrowIndex); continue; }
            int dmg = arrow.Damage > 0 ? arrow.Damage : fallbackDmg;
            foreach (var entity in scene.RootEntities)
            {
                if (!entity.IsActive || entity.GetComponent<EnemyComponent>() is not { Health: > 0 } enemy) continue;
                if (MathF.Sqrt(MathF.Pow(entity.Transform.PositionX - arrow.X, 2) + MathF.Pow(entity.Transform.PositionY - arrow.Y, 2)) < 22.0f)
                {
                    enemy.Health -= dmg;
                    texts.Add(new SimFloatText { X = entity.Transform.PositionX, Y = entity.Transform.PositionY + 15, Text = $"-{dmg} Ok", Color = Brushes.LightGreen });
                    if (enemy.Health <= 0) { entity.IsActive = false; gold += enemy.GoldDrop; texts.Add(new SimFloatText { X = entity.Transform.PositionX, Y = entity.Transform.PositionY + 25, Text = $"+{enemy.GoldDrop} Altın!", Color = Brushes.Gold }); }
                    arrows.RemoveAt(arrowIndex);
                    break;
                }
            }
        }
    }

    public static void UpdatePickups(Scene scene, Entity hero, List<SimFloatText> texts, ref int gold)
    {
        float heroX = hero.Transform.PositionX, heroY = hero.Transform.PositionY;
        foreach (var entity in scene.RootEntities)
        {
            if (!entity.IsActive || entity == hero || entity.GetComponent<GoldPickupComponent>() is not { IsCollected: false } goldComponent) continue;
            if (MathF.Sqrt(MathF.Pow(entity.Transform.PositionX - heroX, 2) + MathF.Pow(entity.Transform.PositionY - heroY, 2)) < 30.0f)
            {
                goldComponent.IsCollected = true; entity.IsActive = false; gold += goldComponent.Amount;
                texts.Add(new SimFloatText { X = heroX, Y = heroY + 20, Text = $"+{goldComponent.Amount} ALTIN", Color = Brushes.Gold });
            }
        }
    }

    public static void RespawnLevel(Scene scene, int level)
    {
        var rng = Random.Shared;
        bool isDungeon = !string.Equals(scene.GameModule, "platformer", StringComparison.OrdinalIgnoreCase);
        float mult = 1.0f + 0.15f * Math.Max(0, level - 1);
        foreach (var entity in scene.RootEntities)
        {
            bool isSecret = entity.Name.Contains("Secret", StringComparison.OrdinalIgnoreCase);
            if (entity.GetComponent<EnemyComponent>() is { } enemy)
            {
                entity.IsActive = true;
                int baseDmg = enemy.EnemyType == "Boss" ? 36 : (enemy.EnemyType == "Orc" ? 22 : (enemy.EnemyType == "Archer" ? 16 : (enemy.EnemyType == "Skeleton" ? 15 : 11)));
                int baseGold = enemy.EnemyType == "Boss" ? 300 : (enemy.EnemyType == "Orc" ? 70 : (enemy.EnemyType == "Archer" ? 45 : (enemy.EnemyType == "Skeleton" ? 38 : 28)));
                enemy.Health = (int)(enemy.MaxHealth * mult);
                enemy.AttackDamage = (int)(baseDmg * mult);
                enemy.GoldDrop = (int)(baseGold * mult);
                if (isDungeon)
                {
                    entity.Transform.PositionX = enemy.EnemyType == "Boss" ? rng.Next(150, 235) : (rng.Next(0, 2) == 0 ? rng.Next(-250, -135) : rng.Next(135, 250));
                    entity.Transform.PositionY = enemy.EnemyType == "Boss" ? rng.Next(-195, -135) : rng.Next(-160, 145);
                }
            }
            if (entity.GetComponent<ChestComponent>() is { } chest)
            {
                entity.IsActive = true; chest.IsOpened = false;
                if (isDungeon && !isSecret && !entity.Name.Contains("Boss", StringComparison.OrdinalIgnoreCase))
                {
                    entity.Transform.PositionX = rng.Next(0, 2) == 0 ? rng.Next(-250, -135) : rng.Next(135, 250);
                    entity.Transform.PositionY = rng.Next(-155, 145);
                }
            }
            if (entity.GetComponent<GoldPickupComponent>() is { } goldPickup)
            {
                entity.IsActive = true; goldPickup.IsCollected = false;
                if (isDungeon && !isSecret)
                {
                    entity.Transform.PositionX = rng.Next(0, 2) == 0 ? rng.Next(-245, -135) : rng.Next(135, 245);
                    entity.Transform.PositionY = rng.Next(-160, 145);
                }
            }
            if (entity.GetComponent<DestructibleWallComponent>() is { } wall) { entity.IsActive = true; wall.Health = wall.MaxHealth; }
        }
    }
}
