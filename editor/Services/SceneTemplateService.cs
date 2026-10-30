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
        var scene = new Scene { Name = "Platformer2D", GameModule = "platformer" };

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
        return DungeonLevelBuilder.BuildDungeonLevel();
    }
}
