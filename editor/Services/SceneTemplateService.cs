using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public static class SceneTemplateService
{
    public static Scene CreateEmptyScene(string name = "EmptyScene")
    {
        var scene = new Scene { Name = name, GameModule = "generic" };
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
        var scene = new Scene { Name = name, GameModule = "3d" };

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
        ground.Transform.ScaleX = 20.0f;
        ground.Transform.ScaleY = 0.2f;
        ground.Transform.ScaleZ = 20.0f;
        ground.Components.Add(new Mesh3DComponent { PrimitiveType = "Plane", TintColorHex = "#334155" });
        ground.Components.Add(new Material3DComponent { AlbedoColorHex = "#223042", Roughness = 0.8f });
        ground.Components.Add(new ColliderComponent { ShapeType = "Box3D", SizeX = 20.0f, SizeY = 0.2f });

        var cube = scene.CreateEntity("Hero_Cube_3D");
        cube.Tag = "Player";
        cube.Transform.PositionY = 1.0f;
        cube.Components.Add(new Mesh3DComponent { PrimitiveType = "Cube", TintColorHex = "#38BDF8" });
        cube.Components.Add(new Material3DComponent { AlbedoColorHex = "#38BDF8", Roughness = 0.3f, Metallic = 0.2f });
        cube.Components.Add(new ColliderComponent { ShapeType = "Box3D", SizeX = 1.0f, SizeY = 1.0f });

        var sphere = scene.CreateEntity("Metallic_Sphere_3D");
        sphere.Transform.PositionX = 3.0f;
        sphere.Transform.PositionY = 1.2f;
        sphere.Transform.PositionZ = 2.0f;
        sphere.Components.Add(new Mesh3DComponent { PrimitiveType = "Sphere", TintColorHex = "#F59E0B" });
        sphere.Components.Add(new Material3DComponent { AlbedoColorHex = "#F59E0B", Roughness = 0.15f, Metallic = 0.85f });

        var pillar = scene.CreateEntity("Ancient_Cylinder_3D");
        pillar.Transform.PositionX = -3.5f;
        pillar.Transform.PositionY = 1.5f;
        pillar.Transform.PositionZ = 1.5f;
        pillar.Transform.ScaleY = 2.5f;
        pillar.Components.Add(new Mesh3DComponent { PrimitiveType = "Cylinder", TintColorHex = "#10B981" });
        pillar.Components.Add(new Material3DComponent { AlbedoColorHex = "#10B981", Roughness = 0.4f, Metallic = 0.1f });

        scene.IsDirty = false;
        return scene;
    }

    public static Scene Create2DPlatformerScene()
    {
        var scene = new Scene { Name = "Platformer2D_Deluxe", GameModule = "platformer" };

        var camera = scene.CreateEntity("Main Camera");
        camera.Transform.PositionZ = -10.0f;
        camera.Components.Add(new CameraComponent { Projection = "Orthographic", FovOrSize = 6.0f });
        camera.Components.Add(new CameraFollowComponent { TargetEntityName = "Player", SmoothSpeed = 5.0f });

        var light = scene.CreateEntity("Sun Light");
        light.Transform.PositionY = 220.0f;
        light.Components.Add(new LightComponent { LightType = "Directional", Intensity = 1.25f, ColorHex = "#FFFBEB" });

        var music = scene.CreateEntity("Level Music");
        music.Components.Add(new AudioSourceComponent { ClipPath = "@assets://audio/theme.wav", Volume = 0.75f, Loop = true });

        var player = scene.CreateEntity("Player");
        player.Tag = "Player";
        player.Transform.PositionX = -260.0f;
        player.Transform.PositionY = -100.0f;
        player.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/hero.png", ColorHex = "#38BDF8" });
        player.Components.Add(new RigidbodyComponent { BodyType = "Dynamic", Mass = 1.0f });
        player.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 28.0f, SizeY = 36.0f });
        player.Components.Add(new BowComponent { Ammo = 25, MaxAmmo = 60, Damage = 20, ArrowSpeed = 440.0f });
        player.Components.Add(new ArmorComponent { ArmorType = "Hafif Zırh", Defense = 12, Durability = 100 });
        player.Components.Add(new ScriptComponent { ScriptFile = "@scripts://platformer_controller.c" });

        AddPlatform(scene, "Ground_Start", -160.0f, -160.0f, 12.0f, 384.0f, 32.0f, "#15803D");
        AddPlatform(scene, "Ground_Mid", 240.0f, -160.0f, 10.0f, 320.0f, 32.0f, "#15803D");
        AddPlatform(scene, "Ground_Goal", 680.0f, -160.0f, 12.0f, 384.0f, 32.0f, "#15803D");

        AddPlatform(scene, "Platform_Left", -190.0f, -85.0f, 4.0f, 128.0f, 20.0f, "#0F766E");
        AddPlatform(scene, "Platform_Center", 20.0f, -50.0f, 4.5f, 144.0f, 20.0f, "#0F766E");
        AddPlatform(scene, "Platform_High", 230.0f, 15.0f, 5.0f, 160.0f, 20.0f, "#0F766E");
        AddPlatform(scene, "Platform_SkyBridge", 460.0f, 55.0f, 4.0f, 128.0f, 20.0f, "#0F766E");

        AddMovingPlatform(scene, "MovingPlatform_Bridge", 45.0f, -120.0f, 96.0f, 18.0f, "PositionX", -10.0f, 95.0f, 3.2f);
        AddMovingPlatform(scene, "MovingPlatform_Lift", 430.0f, -80.0f, 96.0f, 18.0f, "PositionY", -130.0f, 35.0f, 3.6f);

        AddSpringPad(scene, "SpringPad_1", -70.0f, -136.0f);
        AddSpringPad(scene, "SpringPad_2", 340.0f, -136.0f);

        AddSpikeHazard(scene, "SpikeHazard_1", 155.0f, -138.0f, 48.0f);
        AddSpikeHazard(scene, "SpikeHazard_2", 560.0f, -138.0f, 48.0f);

        AddQuestionBlock(scene, "QuestionBlock_Coins", -190.0f, -20.0f);
        AddQuestionBlock(scene, "QuestionBlock_Power", 20.0f, 15.0f);
        AddQuestionBlock(scene, "QuestionBlock_Sky", 230.0f, 80.0f);

        AddCheckpoint(scene, "Checkpoint_Midway", 180.0f, -124.0f);

        AddCoin(scene, "Coin_1", -210.0f, -50.0f, 25);
        AddCoin(scene, "Coin_2", -170.0f, -50.0f, 25);
        AddCoin(scene, "Coin_3", 0.0f, -15.0f, 25);
        AddCoin(scene, "Coin_4", 40.0f, -15.0f, 25);
        AddCoin(scene, "Coin_5", 210.0f, 50.0f, 50);
        AddCoin(scene, "Coin_6", 250.0f, 50.0f, 50);
        AddCoin(scene, "Coin_7", 460.0f, 95.0f, 100);

        var bonusChest = scene.CreateEntity("Chest_SkyBonus");
        bonusChest.Transform.PositionX = 485.0f;
        bonusChest.Transform.PositionY = 80.0f;
        bonusChest.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/chest.png", ColorHex = "#F59E0B" });
        bonusChest.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 26.0f, SizeY = 24.0f, IsTrigger = true });
        bonusChest.Components.Add(new ChestComponent { ChestType = "Golden", GoldReward = 150, ItemReward = "Yay Güçlendirmesi", RequiresKey = false });

        AddEnemy(scene, "Enemy_Goomba_1", -120.0f, -130.0f, "Goomba", 25, 12, 40, 48.0f);
        AddEnemy(scene, "Enemy_Slime_1", 250.0f, -130.0f, "Goblin", 35, 15, 60, 55.0f);
        AddEnemy(scene, "Enemy_Koopa_Sky", 230.0f, 42.0f, "Orc", 50, 18, 90, 45.0f);
        AddEnemy(scene, "Enemy_Guard_Goal", 640.0f, -130.0f, "Skeleton", 60, 20, 120, 52.0f);

        var flagpole = scene.CreateEntity("Goal_Flagpole");
        flagpole.Transform.PositionX = 760.0f;
        flagpole.Transform.PositionY = -56.0f;
        flagpole.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/flagpole.png", ColorHex = "#FCD34D" });
        flagpole.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 12.0f, SizeY = 192.0f, IsTrigger = true });

        var castle = scene.CreateEntity("Victory_Castle");
        castle.Transform.PositionX = 835.0f;
        castle.Transform.PositionY = -96.0f;
        castle.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/castle.png", ColorHex = "#E2E8F0" });
        castle.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 92.0f, SizeY = 110.0f });

        scene.IsDirty = false;
        return scene;
    }

    public static Scene CreateMarioPlatformerScene() => MarioPlatformerBuilder.BuildMarioLevel();

    public static Scene CreateDungeonScene() => DungeonLevelBuilder.BuildDungeonLevel();

    public static Scene CreateFpsShooterScene() => FpsShooterBuilder.BuildFpsScene();

    private static void AddPlatform(Scene scene, string name, float x, float y, float scaleX, float w, float h, string hex)
    {
        var p = scene.CreateEntity(name);
        p.Transform.PositionX = x; p.Transform.PositionY = y; p.Transform.ScaleX = 1.0f;
        p.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/tiles.png", ColorHex = hex });
        p.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = w > 0 ? w : scaleX * 32.0f, SizeY = h });
    }

    private static void AddMovingPlatform(Scene scene, string name, float x, float y, float w, float h, string prop, float minV, float maxV, float dur)
    {
        var mp = scene.CreateEntity(name);
        mp.Transform.PositionX = x; mp.Transform.PositionY = y;
        mp.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/tiles.png", ColorHex = "#0284C7" });
        mp.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = w, SizeY = h });
        var anim = new AnimationComponent { ClipName = $"{name}_Move", Duration = dur, Loop = true, IsPlaying = true };
        var track = new AnimationTrack { PropertyName = prop };
        track.Keyframes.Add(new AnimationKeyframe(0.0f, minV));
        track.Keyframes.Add(new AnimationKeyframe(dur * 0.5f, maxV));
        track.Keyframes.Add(new AnimationKeyframe(dur, minV));
        anim.Tracks.Add(track);
        mp.Components.Add(anim);
    }

    private static void AddSpringPad(Scene scene, string name, float x, float y)
    {
        var sp = scene.CreateEntity(name);
        sp.Transform.PositionX = x; sp.Transform.PositionY = y;
        sp.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/spring.png", ColorHex = "#EC4899" });
        sp.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 28.0f, SizeY = 16.0f, IsTrigger = true });
    }

    private static void AddSpikeHazard(Scene scene, string name, float x, float y, float width)
    {
        var sk = scene.CreateEntity(name);
        sk.Transform.PositionX = x; sk.Transform.PositionY = y;
        sk.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/spikes.png", ColorHex = "#DC2626" });
        sk.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = width, SizeY = 16.0f, IsTrigger = true });
    }

    private static void AddQuestionBlock(Scene scene, string name, float x, float y)
    {
        var qb = scene.CreateEntity(name);
        qb.Transform.PositionX = x; qb.Transform.PositionY = y;
        qb.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/block_question.png", ColorHex = "#F59E0B" });
        qb.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 32.0f, SizeY = 32.0f });
    }

    private static void AddCheckpoint(Scene scene, string name, float x, float y)
    {
        var cp = scene.CreateEntity(name);
        cp.Transform.PositionX = x; cp.Transform.PositionY = y;
        cp.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/checkpoint.png", ColorHex = "#22C55E" });
        cp.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 20.0f, SizeY = 44.0f, IsTrigger = true });
    }

    private static void AddCoin(Scene scene, string name, float x, float y, int amount)
    {
        var coin = scene.CreateEntity(name);
        coin.Transform.PositionX = x; coin.Transform.PositionY = y;
        coin.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/coin.png", ColorHex = "#FBBF24" });
        coin.Components.Add(new ColliderComponent { ShapeType = "Circle2D", SizeX = 18.0f, SizeY = 18.0f, IsTrigger = true });
        coin.Components.Add(new GoldPickupComponent { Amount = amount });
    }

    private static void AddEnemy(Scene scene, string name, float x, float y, string type, int hp, int dmg, int gold, float speed)
    {
        var en = scene.CreateEntity(name);
        en.Transform.PositionX = x; en.Transform.PositionY = y;
        en.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/goomba.png", ColorHex = "#EF4444" });
        en.Components.Add(new RigidbodyComponent { BodyType = "Dynamic", Mass = 1.0f });
        en.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 26.0f, SizeY = 26.0f });
        en.Components.Add(new EnemyComponent { EnemyType = type, Health = hp, MaxHealth = hp, AttackDamage = dmg, GoldDrop = gold, MoveSpeed = speed, PatrolRange = 64.0f });
    }
}
