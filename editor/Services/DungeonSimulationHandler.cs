using System.Windows;
using System.Windows.Media;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public static class DungeonSimulationHandler
{
    public static void HandleAttack(
        Scene scene,
        Entity hero,
        List<SimArrow> arrows,
        List<SimFloatText> texts,
        ref int ammo,
        ref int gold,
        bool isRanged,
        Point mouseWorld)
    {
        float heroX = hero.Transform.PositionX;
        float heroY = hero.Transform.PositionY;
        if (isRanged)
        {
            if (ammo <= 0)
            {
                texts.Add(new SimFloatText { X = heroX, Y = heroY + 20, Text = "NO AMMO!", Color = Brushes.Red });
                return;
            }
            ammo--;
            float deltaX = (float)mouseWorld.X - heroX;
            float deltaY = (float)mouseWorld.Y - heroY;
            float length = MathF.Max(0.01f, MathF.Sqrt(deltaX * deltaX + deltaY * deltaY));
            arrows.Add(new SimArrow { X = heroX, Y = heroY, Vx = (deltaX / length) * 450.0f, Vy = (deltaY / length) * 450.0f, IsPlayer = true });
            return;
        }

        foreach (var entity in scene.RootEntities)
        {
            if (!entity.IsActive) continue;
            var wall = entity.GetComponent<DestructibleWallComponent>();
            var enemy = entity.GetComponent<EnemyComponent>();
            float entityX = entity.Transform.PositionX;
            float entityY = entity.Transform.PositionY;
            float distance = MathF.Sqrt(MathF.Pow(entityX - heroX, 2) + MathF.Pow(entityY - heroY, 2));
            if (distance <= 55.0f)
            {
                if (wall != null && wall.Health > 0)
                {
                    wall.Health--;
                    texts.Add(new SimFloatText { X = entityX, Y = entityY + 15, Text = $"-1 HP ({wall.Health} left)", Color = Brushes.Orange });
                    if (wall.Health <= 0)
                    {
                        entity.IsActive = false;
                        texts.Add(new SimFloatText { X = entityX, Y = entityY + 25, Text = $"SECRET BROKEN! {wall.RevealRoomName}", Color = Brushes.Yellow });
                    }
                }
                else if (enemy != null && enemy.Health > 0)
                {
                    enemy.Health -= 25;
                    texts.Add(new SimFloatText { X = entityX, Y = entityY + 15, Text = "-25", Color = Brushes.Red });
                    if (enemy.Health <= 0)
                    {
                        entity.IsActive = false;
                        gold += enemy.GoldDrop;
                        texts.Add(new SimFloatText { X = entityX, Y = entityY + 25, Text = $"+{enemy.GoldDrop} Gold!", Color = Brushes.Gold });
                    }
                }
            }
        }
    }

    public static void HandleInteract(Scene scene, Entity hero, List<SimFloatText> texts, ref int gold)
    {
        float heroX = hero.Transform.PositionX;
        float heroY = hero.Transform.PositionY;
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
                    texts.Add(new SimFloatText { X = entity.Transform.PositionX, Y = entity.Transform.PositionY + 25, Text = $"CHEST OPENED! +{chest.GoldReward}g +{chest.ItemReward}", Color = Brushes.Gold });
                }
            }
        }
    }

    public static void UpdateEnemies(Scene scene, Entity hero, List<SimFloatText> texts, ref int heroHp, ref int gold, ref int level, float deltaTime)
    {
        float heroX = hero.Transform.PositionX;
        float heroY = hero.Transform.PositionY;
        int activeEnemies = 0;
        foreach (var entity in scene.RootEntities)
        {
            if (!entity.IsActive) continue;
            var enemy = entity.GetComponent<EnemyComponent>();
            if (enemy == null || enemy.Health <= 0) continue;
            activeEnemies++;
            float entityX = entity.Transform.PositionX;
            float entityY = entity.Transform.PositionY;
            float deltaX = heroX - entityX;
            float deltaY = heroY - entityY;
            float distance = MathF.Sqrt(deltaX * deltaX + deltaY * deltaY);
            if (distance < enemy.AggroRadius && distance > 20.0f)
            {
                entity.Transform.PositionX += (deltaX / distance) * enemy.MoveSpeed * deltaTime;
                entity.Transform.PositionY += (deltaY / distance) * enemy.MoveSpeed * deltaTime;
            }
            else if (distance <= 24.0f)
            {
                var armor = hero.GetComponent<ArmorComponent>();
                int defense = armor?.Defense ?? 0;
                int damage = Math.Max(1, enemy.AttackDamage - defense);
                heroHp -= damage;
                texts.Add(new SimFloatText { X = heroX, Y = heroY + 20, Text = $"-{damage} HP", Color = Brushes.Crimson });
                if (heroHp <= 0)
                {
                    heroHp = 100;
                    hero.Transform.PositionX = 0;
                    hero.Transform.PositionY = 0;
                    texts.Add(new SimFloatText { X = 0, Y = 0, Text = "RESPAWNED!", Color = Brushes.Red });
                }
            }
        }
        if (activeEnemies == 0 && level < 20)
        {
            level++;
            texts.Add(new SimFloatText { X = heroX, Y = heroY + 35, Text = $"FLOOR CLEARED! ADVANCING TO LEVEL {level}", Color = Brushes.Cyan });
            RespawnLevel(scene, level);
        }
    }

    public static void UpdateArrows(Scene scene, List<SimArrow> arrows, List<SimFloatText> texts, ref int gold, float deltaTime)
    {
        for (int arrowIndex = arrows.Count - 1; arrowIndex >= 0; arrowIndex--)
        {
            var arrow = arrows[arrowIndex];
            arrow.X += arrow.Vx * deltaTime;
            arrow.Y += arrow.Vy * deltaTime;
            arrow.Life -= deltaTime;
            if (arrow.Life <= 0) { arrows.RemoveAt(arrowIndex); continue; }

            foreach (var entity in scene.RootEntities)
            {
                if (!entity.IsActive) continue;
                var enemy = entity.GetComponent<EnemyComponent>();
                if (enemy != null && enemy.Health > 0)
                {
                    float distance = MathF.Sqrt(MathF.Pow(entity.Transform.PositionX - arrow.X, 2) + MathF.Pow(entity.Transform.PositionY - arrow.Y, 2));
                    if (distance < 22.0f)
                    {
                        enemy.Health -= 20;
                        texts.Add(new SimFloatText { X = entity.Transform.PositionX, Y = entity.Transform.PositionY + 15, Text = "-20 Arrow", Color = Brushes.LightGreen });
                        if (enemy.Health <= 0)
                        {
                            entity.IsActive = false;
                            gold += enemy.GoldDrop;
                            texts.Add(new SimFloatText { X = entity.Transform.PositionX, Y = entity.Transform.PositionY + 25, Text = $"+{enemy.GoldDrop} Gold!", Color = Brushes.Gold });
                        }
                        arrows.RemoveAt(arrowIndex);
                        break;
                    }
                }
            }
        }
    }

    public static void UpdatePickups(Scene scene, Entity hero, List<SimFloatText> texts, ref int gold)
    {
        float heroX = hero.Transform.PositionX;
        float heroY = hero.Transform.PositionY;
        foreach (var entity in scene.RootEntities)
        {
            if (!entity.IsActive) continue;
            var goldComponent = entity.GetComponent<GoldPickupComponent>();
            if (goldComponent != null && !goldComponent.IsCollected)
            {
                float distance = MathF.Sqrt(MathF.Pow(entity.Transform.PositionX - heroX, 2) + MathF.Pow(entity.Transform.PositionY - heroY, 2));
                if (distance < 30.0f)
                {
                    goldComponent.IsCollected = true;
                    entity.IsActive = false;
                    gold += goldComponent.Amount;
                    texts.Add(new SimFloatText { X = heroX, Y = heroY + 20, Text = $"+{goldComponent.Amount} GOLD", Color = Brushes.Gold });
                }
            }
        }
    }

    private static void RespawnLevel(Scene scene, int level)
    {
        foreach (var entity in scene.RootEntities)
        {
            var enemy = entity.GetComponent<EnemyComponent>();
            if (enemy != null) { entity.IsActive = true; enemy.Health = enemy.MaxHealth + (level * 10); }
            var chest = entity.GetComponent<ChestComponent>();
            if (chest != null) { entity.IsActive = true; chest.IsOpened = false; }
            var wall = entity.GetComponent<DestructibleWallComponent>();
            if (wall != null) { entity.IsActive = true; wall.Health = wall.MaxHealth; }
        }
    }
}
