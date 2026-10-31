using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public static class DungeonLevelBuilder
{
    public static Scene BuildDungeonLevel(string sceneName = "DungeonCrawl_Citadel_L1")
    {
        var scene = new Scene { Name = sceneName, GameModule = "dungeon" };

        var camera = scene.CreateEntity("Dungeon Camera");
        camera.Transform.PositionZ = -10.0f;
        camera.Components.Add(new CameraComponent { Projection = "Orthographic", FovOrSize = 7.0f });
        camera.Components.Add(new CameraFollowComponent { TargetEntityName = "Hero", SmoothSpeed = 5.0f });

        var ambientLight = scene.CreateEntity("Ambient Light");
        ambientLight.Components.Add(new LightComponent { LightType = "Directional", Intensity = 0.35f, ColorHex = "#2A3644" });

        CreateTorch(scene, "Torch_Entrance", -40.0f, 30.0f, "#FFAA33");
        CreateTorch(scene, "Torch_WestArmory", -220.0f, 90.0f, "#F97316");
        CreateTorch(scene, "Torch_NorthTraps", 0.0f, 170.0f, "#EF4444");
        CreateTorch(scene, "Torch_EastShrine", 210.0f, 90.0f, "#38BDF8");
        CreateTorch(scene, "Torch_SecretVault", 0.0f, 250.0f, "#FACC15");
        CreateTorch(scene, "Torch_BossSanctum", 220.0f, -170.0f, "#DC2626");

        var hero = scene.CreateEntity("Hero");
        hero.Tag = "Player";
        hero.Transform.PositionX = 0.0f;
        hero.Transform.PositionY = 0.0f;
        hero.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/hero.png", ColorHex = "#38BDF8" });
        hero.Components.Add(new RigidbodyComponent { BodyType = "Dynamic", Mass = 1.0f, GravityScale = 0.0f });
        hero.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 28.0f, SizeY = 28.0f });
        hero.Components.Add(new ScriptComponent { ScriptFile = "@scripts://player_movement.c" });
        hero.Components.Add(new ArmorComponent { ArmorType = "Şövalye Zırhı", Defense = 25, Durability = 100 });
        hero.Components.Add(new BowComponent { Ammo = 35, MaxAmmo = 99, Damage = 20, ArrowSpeed = 440.0f });

        CreateShrine(scene, "Healing_Shrine_East", 210.0f, 110.0f);
        CreateBlacksmithAnvil(scene, "Blacksmith_Anvil_West", -220.0f, -120.0f);

        CreateSpikeTrap(scene, "SpikeTrap_Corridor_1", -35.0f, 115.0f);
        CreateSpikeTrap(scene, "SpikeTrap_Corridor_2", 35.0f, 115.0f);
        CreateSpikeTrap(scene, "SpikeTrap_BossEntry", 120.0f, -110.0f);
        CreateLavaHazard(scene, "LavaHazard_Pit_1", -190.0f, -20.0f, 48.0f, 32.0f);
        CreateLavaHazard(scene, "LavaHazard_Boss", 165.0f, -195.0f, 52.0f, 32.0f);

        CreateDestructibleWall(scene, "SecretWall_NorthVault", 0.0f, 190.0f, "Gizli Hazine Odasi");
        CreateDestructibleWall(scene, "SecretWall_EastAlcove", 140.0f, 35.0f, "Simya Tapinagi");
        CreateDestructibleWall(scene, "SecretWall_WestShortcut", -130.0f, -65.0f, "Demirci Gecidi");

        CreateChest(scene, "Chest_Wooden_Start", -90.0f, 55.0f, "Wooden", 35, "Saglik Iksiri", false);
        CreateChest(scene, "Chest_Iron_Armory", -235.0f, 135.0f, "Iron", 75, "Celik Yay", false);
        CreateChest(scene, "Chest_Mystic_Shrine", 245.0f, 140.0f, "Mystic", 110, "Buyulu Oklar", false);
        CreateChest(scene, "Chest_Mystic_SecretVault", 0.0f, 255.0f, "Mystic", 200, "Kraliyet Zirhi", false);
        CreateChest(scene, "Chest_Golden_Boss", 255.0f, -210.0f, "Golden", 300, "Ejderha Kilici", true);

        CreateEnemy(scene, "Enemy_Goblin_Scout", -155.0f, 75.0f, "Goblin", 35, 10, 25, 95.0f);
        CreateEnemy(scene, "Enemy_Goblin_Raider", 145.0f, 85.0f, "Goblin", 40, 12, 30, 95.0f);
        CreateEnemy(scene, "Enemy_Skeleton_Guard", -175.0f, 130.0f, "Skeleton", 50, 15, 35, 78.0f);
        CreateEnemy(scene, "Enemy_Skeleton_Crypt", 35.0f, 155.0f, "Skeleton", 55, 16, 40, 78.0f);
        CreateEnemy(scene, "Enemy_Archer_Watch", 185.0f, -45.0f, "Archer", 45, 16, 45, 85.0f);
        CreateEnemy(scene, "Enemy_Orc_Brute", -180.0f, -145.0f, "Orc", 90, 22, 65, 62.0f);
        CreateEnemy(scene, "Enemy_Orc_Champion", 140.0f, -165.0f, "Orc", 105, 24, 80, 64.0f);
        CreateEnemy(scene, "Boss_Overlord", 225.0f, -175.0f, "Boss", 280, 36, 300, 52.0f);

        CreateGoldDrop(scene, "Gold_Hall", -55.0f, -35.0f, 30);
        CreateGoldDrop(scene, "Gold_Armory", -205.0f, 45.0f, 45);
        CreateGoldDrop(scene, "Gold_Shrine", 175.0f, 125.0f, 50);
        CreateGoldDrop(scene, "Gold_Secret_1", -35.0f, 245.0f, 85);
        CreateGoldDrop(scene, "Gold_Secret_2", 35.0f, 245.0f, 85);

        var portal = scene.CreateEntity("Dungeon_Portal");
        portal.Transform.PositionX = 265.0f;
        portal.Transform.PositionY = -225.0f;
        portal.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/portal.png", ColorHex = "#A855F7" });
        portal.Components.Add(new ColliderComponent { ShapeType = "Circle2D", SizeX = 40.0f, SizeY = 40.0f, IsTrigger = true });

        CreateWall(scene, "Wall_Outer_North", 0.0f, 285.0f, 640.0f, 28.0f);
        CreateWall(scene, "Wall_Outer_South", 0.0f, -265.0f, 640.0f, 28.0f);
        CreateWall(scene, "Wall_Outer_West", -306.0f, 10.0f, 28.0f, 578.0f);
        CreateWall(scene, "Wall_Outer_East", 306.0f, 10.0f, 28.0f, 578.0f);

        CreateWall(scene, "Wall_Vault_Left", -110.0f, 190.0f, 160.0f, 24.0f);
        CreateWall(scene, "Wall_Vault_Right", 110.0f, 190.0f, 160.0f, 24.0f);
        CreateWall(scene, "Wall_WestRoom_Top", -100.0f, 85.0f, 24.0f, 150.0f);
        CreateWall(scene, "Wall_WestRoom_Bottom", -100.0f, -155.0f, 24.0f, 170.0f);
        CreateWall(scene, "Wall_EastRoom_Top", 100.0f, 115.0f, 24.0f, 110.0f);
        CreateWall(scene, "Wall_BossRoom_Split", 100.0f, -175.0f, 24.0f, 150.0f);

        var dungeonMap = scene.CreateEntity("Dungeon_Tilemap");
        dungeonMap.Components.Add(new TilemapComponent { TileAtlasPath = "@assets://textures/dungeon.png", GridWidth = 48, GridHeight = 36 });

        DungeonSimulationHandler.RespawnLevel(scene, 1);
        scene.IsDirty = false;
        return scene;
    }

    private static void CreateTorch(Scene scene, string name, float x, float y, string colorHex)
    {
        var torch = scene.CreateEntity(name);
        torch.Transform.PositionX = x;
        torch.Transform.PositionY = y;
        torch.Components.Add(new LightComponent { LightType = "Point", Intensity = 1.85f, Range = 190.0f, ColorHex = colorHex });
    }

    private static void CreateShrine(Scene scene, string name, float x, float y)
    {
        var shrine = scene.CreateEntity(name);
        shrine.Transform.PositionX = x;
        shrine.Transform.PositionY = y;
        shrine.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/shrine.png", ColorHex = "#38BDF8" });
        shrine.Components.Add(new ColliderComponent { ShapeType = "Circle2D", SizeX = 32.0f, SizeY = 32.0f, IsTrigger = true });
    }

    private static void CreateBlacksmithAnvil(Scene scene, string name, float x, float y)
    {
        var anvil = scene.CreateEntity(name);
        anvil.Transform.PositionX = x;
        anvil.Transform.PositionY = y;
        anvil.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/anvil.png", ColorHex = "#F97316" });
        anvil.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 32.0f, SizeY = 28.0f, IsTrigger = true });
    }

    private static void CreateSpikeTrap(Scene scene, string name, float x, float y)
    {
        var trap = scene.CreateEntity(name);
        trap.Transform.PositionX = x;
        trap.Transform.PositionY = y;
        trap.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/spikes.png", ColorHex = "#94A3B8" });
        trap.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 28.0f, SizeY = 28.0f, IsTrigger = true });
    }

    private static void CreateLavaHazard(Scene scene, string name, float x, float y, float w, float h)
    {
        var lava = scene.CreateEntity(name);
        lava.Transform.PositionX = x;
        lava.Transform.PositionY = y;
        lava.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/lava.png", ColorHex = "#EA580C" });
        lava.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = w, SizeY = h, IsTrigger = true });
    }

    private static void CreateDestructibleWall(Scene scene, string name, float x, float y, string room)
    {
        var wall = scene.CreateEntity(name);
        wall.Transform.PositionX = x;
        wall.Transform.PositionY = y;
        wall.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/cracked_wall.png", ColorHex = "#CA8A04" });
        wall.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 32.0f, SizeY = 32.0f });
        wall.Components.Add(new DestructibleWallComponent { Health = 3, MaxHealth = 3, RevealRoomName = room, PulseSpeed = 3.5f });
    }

    private static void CreateChest(Scene scene, string name, float x, float y, string type, int gold, string item, bool key)
    {
        var chest = scene.CreateEntity(name);
        chest.Transform.PositionX = x;
        chest.Transform.PositionY = y;
        chest.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/chest.png", ColorHex = "#F59E0B" });
        chest.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 24.0f, SizeY = 24.0f, IsTrigger = true });
        chest.Components.Add(new ChestComponent { ChestType = type, GoldReward = gold, ItemReward = item, RequiresKey = key });
    }

    private static void CreateEnemy(Scene scene, string name, float x, float y, string type, int hp, int dmg, int gold, float speed)
    {
        var enemy = scene.CreateEntity(name);
        enemy.Transform.PositionX = x;
        enemy.Transform.PositionY = y;
        enemy.Components.Add(new SpriteRendererComponent { TexturePath = $"@assets://textures/{type.ToLowerInvariant()}.png" });
        enemy.Components.Add(new RigidbodyComponent { BodyType = "Dynamic", Mass = 1.0f, GravityScale = 0.0f });
        enemy.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 28.0f, SizeY = 28.0f });
        enemy.Components.Add(new EnemyComponent { EnemyType = type, Health = hp, MaxHealth = hp, AttackDamage = dmg, GoldDrop = gold, MoveSpeed = speed });
    }

    private static void CreateGoldDrop(Scene scene, string name, float x, float y, int amount)
    {
        var gold = scene.CreateEntity(name);
        gold.Transform.PositionX = x;
        gold.Transform.PositionY = y;
        gold.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/gold.png", ColorHex = "#FBBF24" });
        gold.Components.Add(new ColliderComponent { ShapeType = "Circle2D", SizeX = 16.0f, SizeY = 16.0f, IsTrigger = true });
        gold.Components.Add(new GoldPickupComponent { Amount = amount });
    }

    private static void CreateWall(Scene scene, string name, float x, float y, float width, float height)
    {
        var wall = scene.CreateEntity(name);
        wall.Transform.PositionX = x;
        wall.Transform.PositionY = y;
        wall.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/wall.png", ColorHex = "#334155" });
        wall.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = width, SizeY = height });
    }
}
