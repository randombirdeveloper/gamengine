using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public static class SceneTemplateService
{
    public static Scene CreateEmptyScene(string name = "EmptyScene")
    {
        var scene = new Scene { Name = name };
        var camera = scene.CreateEntity("Main Camera");
        camera.Transform.PositionX = 0.0f;
        camera.Transform.PositionY = 3.0f;
        camera.Transform.PositionZ = -10.0f;
        camera.Transform.RotationX = 15.0f;
        camera.Components.Add(new CameraComponent { Projection = "Perspective", FovOrSize = 60.0f, NearPlane = 0.1f, FarPlane = 1000.0f });

        var light = scene.CreateEntity("Sun Light");
        light.Transform.PositionY = 100.0f;
        light.Transform.RotationX = 45.0f;
        light.Transform.RotationY = -30.0f;
        light.Components.Add(new LightComponent { LightType = "Directional", Intensity = 1.0f, ColorHex = "#FFFFEE" });

        scene.IsDirty = false;
        return scene;
    }

    public static Scene Create3DSandboxScene(string name = "Sandbox3D")
    {
        var scene = new Scene { Name = name };

        var camera = scene.CreateEntity("Main Camera 3D");
        camera.Transform.PositionX = 0.0f;
        camera.Transform.PositionY = 3.0f;
        camera.Transform.PositionZ = -10.0f;
        camera.Transform.RotationX = 15.0f;
        camera.Components.Add(new CameraComponent { Projection = "Perspective", FovOrSize = 60.0f, NearPlane = 0.1f, FarPlane = 1000.0f });

        var sun = scene.CreateEntity("Directional Sun");
        sun.Transform.PositionY = 100.0f;
        sun.Transform.RotationX = 50.0f;
        sun.Transform.RotationY = -30.0f;
        sun.Components.Add(new LightComponent { LightType = "Directional", Intensity = 1.2f, ColorHex = "#FFF8E7" });

        var ground = scene.CreateEntity("Ground_Plane_3D");
        ground.Transform.PositionX = 0.0f;
        ground.Transform.PositionY = 0.0f;
        ground.Transform.PositionZ = 0.0f;
        ground.Transform.ScaleX = 20.0f;
        ground.Transform.ScaleY = 0.2f;
        ground.Transform.ScaleZ = 20.0f;
        ground.Components.Add(new Mesh3DComponent { PrimitiveType = "Plane", TintColorHex = "#334155" });
        ground.Components.Add(new Material3DComponent { AlbedoColorHex = "#223042", Roughness = 0.8f });
        ground.Components.Add(new ColliderComponent { ShapeType = "Box3D", SizeX = 20.0f, SizeY = 0.2f });

        var cube = scene.CreateEntity("Sample_Cube_3D");
        cube.Transform.PositionX = 0.0f;
        cube.Transform.PositionY = 1.0f;
        cube.Transform.PositionZ = 0.0f;
        cube.Components.Add(new Mesh3DComponent { PrimitiveType = "Cube", TintColorHex = "#38BDF8" });
        cube.Components.Add(new Material3DComponent { AlbedoColorHex = "#38BDF8", Roughness = 0.3f, Metallic = 0.2f });
        cube.Components.Add(new ColliderComponent { ShapeType = "Box3D", SizeX = 1.0f, SizeY = 1.0f });

        scene.IsDirty = false;
        return scene;
    }

    public static Scene Create2DPlatformerScene()
    {
        var scene = new Scene { Name = "Platformer2D" };

        var camera = scene.CreateEntity("Main Camera");
        camera.Transform.PositionZ = -10.0f;
        camera.Components.Add(new CameraComponent { Projection = "Orthographic", FovOrSize = 6.0f });
        camera.Components.Add(new CameraFollowComponent { TargetEntityName = "Player", SmoothSpeed = 4.0f });

        var light = scene.CreateEntity("Sun Light");
        light.Transform.PositionY = 200.0f;
        light.Components.Add(new LightComponent { LightType = "Directional", Intensity = 1.2f, ColorHex = "#FFFFEE" });

        var music = scene.CreateEntity("Level Music");
        music.Components.Add(new AudioSourceComponent { ClipPath = "@assets://audio/theme.wav", Volume = 0.7f, Loop = true });

        var player = scene.CreateEntity("Player");
        player.Tag = "Player";
        player.Transform.PositionX = 0.0f;
        player.Transform.PositionY = 0.0f;
        player.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/hero.png" });
        player.Components.Add(new RigidbodyComponent { BodyType = "Dynamic", Mass = 1.0f });
        player.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 32.0f, SizeY = 48.0f });
        player.Components.Add(new ScriptComponent { ScriptFile = "@scripts://player_movement.c" });

        var ground = scene.CreateEntity("Ground_Floor");
        ground.Transform.PositionX = 0.0f;
        ground.Transform.PositionY = -160.0f;
        ground.Transform.ScaleX = 25.0f;
        ground.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/tiles.png" });
        ground.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 800.0f, SizeY = 32.0f });

        var platform1 = scene.CreateEntity("Platform_Left");
        platform1.Transform.PositionX = -180.0f;
        platform1.Transform.PositionY = -60.0f;
        platform1.Transform.ScaleX = 5.0f;
        platform1.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/tiles.png" });
        platform1.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 160.0f, SizeY = 20.0f });

        var platform2 = scene.CreateEntity("Platform_Right");
        platform2.Transform.PositionX = 180.0f;
        platform2.Transform.PositionY = -20.0f;
        platform2.Transform.ScaleX = 5.0f;
        platform2.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/tiles.png" });
        platform2.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 160.0f, SizeY = 20.0f });

        var coin = scene.CreateEntity("Coin_Pickup");
        coin.Transform.PositionX = 180.0f;
        coin.Transform.PositionY = 30.0f;
        coin.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/coin.png" });
        coin.Components.Add(new ColliderComponent { ShapeType = "Circle2D", SizeX = 20.0f, SizeY = 20.0f, IsTrigger = true });

        scene.IsDirty = false;
        return scene;
    }

    public static Scene CreateDungeonScene()
    {
        var scene = new Scene { Name = "DungeonCrawl_Level1" };

        var camera = scene.CreateEntity("Dungeon Camera");
        camera.Transform.PositionZ = -10.0f;
        camera.Components.Add(new CameraComponent { Projection = "Orthographic", FovOrSize = 7.0f });
        camera.Components.Add(new CameraFollowComponent { TargetEntityName = "Hero", SmoothSpeed = 5.0f });

        var ambientLight = scene.CreateEntity("Ambient Light");
        ambientLight.Components.Add(new LightComponent { LightType = "Directional", Intensity = 0.35f, ColorHex = "#2A3644" });

        CreateTorch(scene, "Torch_Entrance", -160.0f, 140.0f);
        CreateTorch(scene, "Torch_Corridor", 0.0f, 0.0f);
        CreateTorch(scene, "Torch_BossChamber", 220.0f, -160.0f);

        var hero = scene.CreateEntity("Hero");
        hero.Tag = "Player";
        hero.Transform.PositionX = 0.0f;
        hero.Transform.PositionY = 0.0f;
        hero.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/hero.png" });
        hero.Components.Add(new RigidbodyComponent { BodyType = "Dynamic", Mass = 1.0f, GravityScale = 0.0f });
        hero.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 32.0f, SizeY = 32.0f });
        hero.Components.Add(new ScriptComponent { ScriptFile = "@scripts://player_movement.c" });
        hero.Components.Add(new ArmorComponent { ArmorType = "Iron Plate", Defense = 22, Durability = 100 });
        hero.Components.Add(new BowComponent { Ammo = 30, MaxAmmo = 99, Damage = 18, ArrowSpeed = 420.0f });

        CreateDestructibleWall(scene, "SecretWall_North", 0.0f, 140.0f, "Treasury Vault");
        CreateDestructibleWall(scene, "SecretWall_East", 160.0f, 30.0f, "Alchemist Altar");

        CreateChest(scene, "Chest_Wooden", -140.0f, 90.0f, "Wooden", 15, "Health Potion", false);
        CreateChest(scene, "Chest_Iron", 180.0f, 100.0f, "Iron", 40, "Chainmail Armor", false);
        CreateChest(scene, "Chest_Golden_Boss", 240.0f, -190.0f, "Golden", 100, "Mythril Blade", true);

        CreateEnemy(scene, "Enemy_Skeleton", -80.0f, 80.0f, "Skeleton", 45, 12, 25, 75.0f);
        CreateEnemy(scene, "Enemy_Goblin", 90.0f, 60.0f, "Goblin", 35, 10, 20, 95.0f);
        CreateEnemy(scene, "Enemy_Orc", -120.0f, -90.0f, "Orc", 80, 22, 50, 60.0f);
        CreateEnemy(scene, "Enemy_Archer", 150.0f, -70.0f, "Archer", 40, 15, 30, 85.0f);
        CreateEnemy(scene, "Boss_Overlord", 220.0f, -180.0f, "Boss", 250, 35, 250, 50.0f);

        CreateGoldDrop(scene, "Gold_Pickup_A", -50.0f, 30.0f, 25);
        CreateGoldDrop(scene, "Gold_Pickup_B", 120.0f, -30.0f, 40);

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
}
