using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public static class SceneTemplateService
{
    public static Scene CreateEmptyScene(string name = "EmptyScene")
    {
        var scene = new Scene { Name = name };
        var camera = scene.CreateEntity("Main Camera");
        camera.Transform.PositionZ = -10.0f;
        camera.Components.Add(new CameraComponent());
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
        var scene = new Scene { Name = "DungeonCrawl" };

        var camera = scene.CreateEntity("Dungeon Camera");
        camera.Transform.PositionZ = -10.0f;
        camera.Components.Add(new CameraComponent { Projection = "Orthographic", FovOrSize = 7.0f });

        var ambientLight = scene.CreateEntity("Ambient Light");
        ambientLight.Components.Add(new LightComponent { LightType = "Directional", Intensity = 0.35f, ColorHex = "#334466" });

        var torch1 = scene.CreateEntity("Torch_North");
        torch1.Transform.PositionX = -120.0f;
        torch1.Transform.PositionY = 120.0f;
        torch1.Components.Add(new LightComponent { LightType = "Point", Intensity = 2.0f, Range = 200.0f, ColorHex = "#FF8822" });

        var torch2 = scene.CreateEntity("Torch_South");
        torch2.Transform.PositionX = 120.0f;
        torch2.Transform.PositionY = -80.0f;
        torch2.Components.Add(new LightComponent { LightType = "Point", Intensity = 2.0f, Range = 200.0f, ColorHex = "#FF8822" });

        var hero = scene.CreateEntity("Hero");
        hero.Tag = "Player";
        hero.Transform.PositionX = 0.0f;
        hero.Transform.PositionY = 0.0f;
        hero.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/hero.png" });
        hero.Components.Add(new RigidbodyComponent { BodyType = "Dynamic", Mass = 1.0f, GravityScale = 0.0f });
        hero.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 32.0f, SizeY = 32.0f });
        hero.Components.Add(new ScriptComponent { ScriptFile = "@scripts://player_movement.c" });

        var dungeonMap = scene.CreateEntity("Dungeon_Tilemap");
        dungeonMap.Components.Add(new TilemapComponent { TileAtlasPath = "@assets://textures/dungeon.png", GridWidth = 40, GridHeight = 30 });

        scene.IsDirty = false;
        return scene;
    }
}
