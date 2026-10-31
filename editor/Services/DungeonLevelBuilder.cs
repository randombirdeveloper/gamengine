using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public static class DungeonLevelBuilder
{
    public static Scene BuildDungeonLevel(string sceneName = "DungeonCrawl_Level1")
    {
        var scene = new Scene { Name = sceneName, GameModule = "dungeon" };

        var camera = scene.CreateEntity("Dungeon Camera");
        camera.Transform.PositionZ = -10.0f;
        camera.Components.Add(new CameraComponent { Projection = "Orthographic", FovOrSize = 7.0f });
        camera.Components.Add(new CameraFollowComponent { TargetEntityName = "Hero", SmoothSpeed = 5.0f });

        var ambientLight = scene.CreateEntity("Ambient Light");
        ambientLight.Components.Add(new LightComponent { LightType = "Directional", Intensity = 0.35f, ColorHex = "#2A3644" });

        CreateTorch(scene, "Torch_Entrance", -160.0f, 140.0f);
        CreateTorch(scene, "Torch_Corridor", 0.0f, 60.0f);
        CreateTorch(scene, "Torch_Armory", -150.0f, -80.0f);
        CreateTorch(scene, "Torch_BossChamber", 220.0f, -160.0f);

        var hero = scene.CreateEntity("Hero");
        hero.Tag = "Player";
        hero.Transform.PositionX = 0.0f;
        hero.Transform.PositionY = 0.0f;
        hero.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/hero.png" });
        hero.Components.Add(new RigidbodyComponent { BodyType = "Dynamic", Mass = 1.0f, GravityScale = 0.0f });
        hero.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 32.0f, SizeY = 32.0f });
        hero.Components.Add(new ScriptComponent { ScriptFile = "@scripts://player_movement.c" });
        hero.Components.Add(new ArmorComponent { ArmorType = "Demir Zırh", Defense = 22, Durability = 100 });
        hero.Components.Add(new BowComponent { Ammo = 30, MaxAmmo = 99, Damage = 18, ArrowSpeed = 420.0f });

        CreateDestructibleWall(scene, "SecretWall_North", 0.0f, 140.0f, "Hazine Odasi");
        CreateDestructibleWall(scene, "SecretWall_East", 160.0f, 30.0f, "Simyaci Odasi");

        CreateChest(scene, "Chest_Wooden", -140.0f, 90.0f, "Tahta Sandik", 25, "Saglik Iksiri", false);
        CreateChest(scene, "Chest_Iron", 180.0f, 100.0f, "Demir Sandik", 60, "Celik Zirh", false);
        CreateChest(scene, "Chest_Golden_Boss", 240.0f, -190.0f, "Altin Sandik", 150, "Efsanevi Kilic", true);

        CreateEnemy(scene, "Enemy_Goblin_A", 140.0f, 80.0f, "Goblin", 35, 10, 20, 95.0f);
        CreateEnemy(scene, "Enemy_Goblin_B", -140.0f, 120.0f, "Goblin", 35, 10, 20, 95.0f);
        CreateEnemy(scene, "Enemy_Skeleton_A", -130.0f, 80.0f, "Skeleton", 45, 14, 25, 75.0f);
        CreateEnemy(scene, "Enemy_Skeleton_B", 140.0f, -90.0f, "Skeleton", 45, 14, 25, 75.0f);
        CreateEnemy(scene, "Enemy_Orc_A", -150.0f, -100.0f, "Orc", 80, 22, 50, 60.0f);
        CreateEnemy(scene, "Enemy_Archer_A", 170.0f, -70.0f, "Archer", 40, 15, 30, 85.0f);
        CreateEnemy(scene, "Boss_Overlord", 220.0f, -180.0f, "Boss", 260, 35, 250, 50.0f);

        CreateGoldDrop(scene, "Gold_Pickup_A", -50.0f, 30.0f, 25);
        CreateGoldDrop(scene, "Gold_Pickup_B", 120.0f, -30.0f, 40);
        CreateGoldDrop(scene, "Gold_Pickup_C", 190.0f, 120.0f, 60);

        var portal = scene.CreateEntity("Dungeon_Portal");
        portal.Transform.PositionX = 250.0f;
        portal.Transform.PositionY = -210.0f;
        portal.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/portal.png" });
        portal.Components.Add(new ColliderComponent { ShapeType = "Circle2D", SizeX = 40.0f, SizeY = 40.0f, IsTrigger = true });

        CreateWall(scene, "Wall_North", 0.0f, 180.0f, 500.0f, 32.0f);
        CreateWall(scene, "Wall_South", 0.0f, -240.0f, 500.0f, 32.0f);
        CreateWall(scene, "Wall_West", -250.0f, -30.0f, 32.0f, 420.0f);
        CreateWall(scene, "Wall_East", 250.0f, -30.0f, 32.0f, 420.0f);
        CreateWall(scene, "Wall_Divider_1", -60.0f, -50.0f, 32.0f, 220.0f);
        CreateWall(scene, "Wall_Divider_2", 80.0f, 40.0f, 32.0f, 180.0f);

        var dungeonMap = scene.CreateEntity("Dungeon_Tilemap");
        dungeonMap.Components.Add(new TilemapComponent { TileAtlasPath = "@assets://textures/dungeon.png", GridWidth = 40, GridHeight = 30 });

        scene.IsDirty = false;
        return scene;
    }

    private static void CreateTorch(Scene scene, string name, float x, float y)
    {
        var torch = scene.CreateEntity(name);
        torch.Transform.PositionX = x;
        torch.Transform.PositionY = y;
        torch.Components.Add(new LightComponent { LightType = "Point", Intensity = 1.8f, Range = 180.0f, ColorHex = "#FFAA33" });
    }

    private static void CreateDestructibleWall(Scene scene, string name, float x, float y, string room)
    {
        var wall = scene.CreateEntity(name);
        wall.Transform.PositionX = x;
        wall.Transform.PositionY = y;
        wall.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/cracked_wall.png" });
        wall.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 32.0f, SizeY = 32.0f });
        wall.Components.Add(new DestructibleWallComponent { Health = 3, MaxHealth = 3, RevealRoomName = room, PulseSpeed = 3.5f });
    }

    private static void CreateChest(Scene scene, string name, float x, float y, string type, int gold, string item, bool key)
    {
        var chest = scene.CreateEntity(name);
        chest.Transform.PositionX = x;
        chest.Transform.PositionY = y;
        chest.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/chest.png" });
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
        gold.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/gold.png" });
        gold.Components.Add(new ColliderComponent { ShapeType = "Circle2D", SizeX = 16.0f, SizeY = 16.0f, IsTrigger = true });
        gold.Components.Add(new GoldPickupComponent { Amount = amount });
    }

    private static void CreateWall(Scene scene, string name, float x, float y, float width, float height)
    {
        var wall = scene.CreateEntity(name);
        wall.Transform.PositionX = x;
        wall.Transform.PositionY = y;
        wall.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/wall.png" });
        wall.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = width, SizeY = height });
    }
}
