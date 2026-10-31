using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public static class MarioPlatformerBuilder
{
    public static Scene BuildMarioLevel(string sceneName = "SuperMario_World1_1")
    {
        var scene = new Scene { Name = sceneName, GameModule = "platformer" };

        var camera = scene.CreateEntity("Main Camera");
        camera.Transform.PositionZ = -10.0f;
        camera.Components.Add(new CameraComponent { Projection = "Orthographic", FovOrSize = 6.0f });
        camera.Components.Add(new CameraFollowComponent { TargetEntityName = "Mario", SmoothSpeed = 5.0f });

        var sunLight = scene.CreateEntity("Sky Sun Light");
        sunLight.Transform.PositionY = 200.0f;
        sunLight.Components.Add(new LightComponent { LightType = "Directional", Intensity = 1.3f, ColorHex = "#FFF5E0" });

        var backgroundMusic = scene.CreateEntity("Overworld Music");
        backgroundMusic.Components.Add(new AudioSourceComponent { ClipPath = "@assets://audio/mario_theme.wav", Volume = 0.8f, Loop = true });

        CreateScenery(scene, "Cloud_1", -240.0f, 120.0f, 64.0f, 24.0f);
        CreateScenery(scene, "Cloud_2", 40.0f, 140.0f, 80.0f, 28.0f);
        CreateScenery(scene, "Cloud_3", 360.0f, 110.0f, 72.0f, 26.0f);
        CreateScenery(scene, "Cloud_4", 680.0f, 130.0f, 88.0f, 30.0f);

        CreateScenery(scene, "Hill_Green_1", -180.0f, -135.0f, 96.0f, 48.0f);
        CreateScenery(scene, "Bush_1", -40.0f, -145.0f, 48.0f, 24.0f);
        CreateScenery(scene, "Hill_Green_2", 260.0f, -135.0f, 112.0f, 52.0f);
        CreateScenery(scene, "Bush_2", 460.0f, -145.0f, 56.0f, 26.0f);

        CreateMarioHero(scene, -280.0f, -110.0f);

        CreateGround(scene, "Ground_Section_1", -180.0f, -160.0f, 14.0f, 448.0f);
        CreateGround(scene, "Ground_Section_2", 320.0f, -160.0f, 11.0f, 352.0f);
        CreateGround(scene, "Ground_Section_3", 740.0f, -160.0f, 14.0f, 448.0f);

        CreateWarpPipe(scene, "WarpPipe_Small", -30.0f, -134.0f, 40.0f, 48.0f);
        CreateWarpPipe(scene, "WarpPipe_Medium", 200.0f, -122.0f, 40.0f, 72.0f);
        CreateWarpPipe(scene, "WarpPipe_Tall", 460.0f, -106.0f, 40.0f, 104.0f);

        CreateQuestionBlock(scene, "QuestionBlock_1", -140.0f, -70.0f);
        CreateBrickBlock(scene, "BrickBlock_1", -108.0f, -70.0f);
        CreateQuestionBlock(scene, "QuestionBlock_2", -76.0f, -70.0f);
        CreateBrickBlock(scene, "BrickBlock_2", -44.0f, -70.0f);
        CreateQuestionBlock(scene, "QuestionBlock_High", -76.0f, -10.0f);

        CreateBrickBlock(scene, "BrickBlock_3", 270.0f, -60.0f);
        CreateQuestionBlock(scene, "QuestionBlock_3", 302.0f, -60.0f);
        CreateBrickBlock(scene, "BrickBlock_4", 334.0f, -60.0f);
        CreateQuestionBlock(scene, "QuestionBlock_4", 366.0f, -60.0f);

        CreateCoin(scene, "Coin_1", -140.0f, -35.0f);
        CreateCoin(scene, "Coin_2", -76.0f, 25.0f);
        CreateCoin(scene, "Coin_Pit_1", 80.0f, -90.0f);
        CreateCoin(scene, "Coin_Pit_2", 100.0f, -70.0f);
        CreateCoin(scene, "Coin_Pit_3", 120.0f, -90.0f);
        CreateCoin(scene, "Coin_3", 302.0f, -25.0f);
        CreateCoin(scene, "Coin_4", 366.0f, -25.0f);

        CreateEnemyGoomba(scene, "Enemy_Goomba_1", -90.0f, -142.0f, 20, 40.0f);
        CreateEnemyGoomba(scene, "Enemy_Goomba_2", 250.0f, -142.0f, 20, 45.0f);
        CreateEnemyGoomba(scene, "Enemy_Koopa_1", 400.0f, -140.0f, 35, 55.0f);
        CreateEnemyGoomba(scene, "Enemy_Goomba_Guard", 560.0f, -142.0f, 25, 50.0f);

        CreateSpringPad(scene, "SpringPad_Secret", 130.0f, -136.0f);
        CreateCheckpoint(scene, "Checkpoint_World1", 235.0f, -124.0f);
        CreateMovingCloudPlatform(scene, "MovingPlatform_Cloud", 95.0f, -110.0f, 65.0f, 125.0f);

        CreatePyramidStep(scene, "Stair_Step_1", 600.0f, -144.0f, 32.0f, 32.0f);
        CreatePyramidStep(scene, "Stair_Step_2", 632.0f, -128.0f, 32.0f, 64.0f);
        CreatePyramidStep(scene, "Stair_Step_3", 664.0f, -112.0f, 32.0f, 96.0f);
        CreatePyramidStep(scene, "Stair_Step_4", 696.0f, -96.0f, 32.0f, 128.0f);

        CreateGoalFlagpole(scene, "Goal_Flagpole", 770.0f, -56.0f);
        CreateCastle(scene, "Peach_Castle", 870.0f, -96.0f);

        scene.IsDirty = false;
        return scene;
    }

    private static void CreateMarioHero(Scene scene, float positionX, float positionY)
    {
        var mario = scene.CreateEntity("Mario");
        mario.Tag = "Player";
        mario.Transform.PositionX = positionX;
        mario.Transform.PositionY = positionY;
        mario.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/mario.png", ColorHex = "#EF4444" });
        mario.Components.Add(new RigidbodyComponent { BodyType = "Dynamic", Mass = 1.0f, GravityScale = 1.0f });
        mario.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 28.0f, SizeY = 38.0f });
        mario.Components.Add(new ScriptComponent { ScriptFile = "@scripts://mario_movement.c" });
    }

    private static void CreateGround(Scene scene, string name, float positionX, float positionY, float scaleX, float sizeX)
    {
        var ground = scene.CreateEntity(name);
        ground.Transform.PositionX = positionX;
        ground.Transform.PositionY = positionY;
        ground.Transform.ScaleX = 1.0f;
        ground.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/tiles_ground.png", ColorHex = "#92400E" });
        ground.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = sizeX > 0 ? sizeX : scaleX * 32.0f, SizeY = 32.0f });
    }

    private static void CreateWarpPipe(Scene scene, string name, float positionX, float positionY, float width, float height)
    {
        var pipe = scene.CreateEntity(name);
        pipe.Transform.PositionX = positionX;
        pipe.Transform.PositionY = positionY;
        pipe.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/pipe.png", ColorHex = "#22C55E" });
        pipe.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = width, SizeY = height });
    }

    private static void CreateQuestionBlock(Scene scene, string name, float positionX, float positionY)
    {
        var block = scene.CreateEntity(name);
        block.Transform.PositionX = positionX;
        block.Transform.PositionY = positionY;
        block.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/block_question.png", ColorHex = "#F59E0B" });
        block.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 32.0f, SizeY = 32.0f });
    }

    private static void CreateBrickBlock(Scene scene, string name, float positionX, float positionY)
    {
        var block = scene.CreateEntity(name);
        block.Transform.PositionX = positionX;
        block.Transform.PositionY = positionY;
        block.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/block_brick.png", ColorHex = "#B45309" });
        block.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 32.0f, SizeY = 32.0f });
    }

    private static void CreateCoin(Scene scene, string name, float positionX, float positionY)
    {
        var coin = scene.CreateEntity(name);
        coin.Transform.PositionX = positionX;
        coin.Transform.PositionY = positionY;
        coin.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/coin.png", ColorHex = "#FBBF24" });
        coin.Components.Add(new ColliderComponent { ShapeType = "Circle2D", SizeX = 18.0f, SizeY = 18.0f, IsTrigger = true });
        coin.Components.Add(new GoldPickupComponent { Amount = 100 });
    }

    private static void CreateEnemyGoomba(Scene scene, string name, float positionX, float positionY, int health, float speed)
    {
        var enemy = scene.CreateEntity(name);
        enemy.Transform.PositionX = positionX;
        enemy.Transform.PositionY = positionY;
        enemy.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/goomba.png", ColorHex = "#78350F" });
        enemy.Components.Add(new RigidbodyComponent { BodyType = "Dynamic", Mass = 1.0f });
        enemy.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 26.0f, SizeY = 26.0f });
        enemy.Components.Add(new EnemyComponent { EnemyType = "Goomba", Health = health, MaxHealth = health, AttackDamage = 15, GoldDrop = 50, MoveSpeed = speed });
    }

    private static void CreatePyramidStep(Scene scene, string name, float positionX, float positionY, float width, float height)
    {
        var step = scene.CreateEntity(name);
        step.Transform.PositionX = positionX;
        step.Transform.PositionY = positionY;
        step.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/tiles_stair.png", ColorHex = "#78350F" });
        step.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = width, SizeY = height });
    }

    private static void CreateGoalFlagpole(Scene scene, string name, float positionX, float positionY)
    {
        var pole = scene.CreateEntity(name);
        pole.Transform.PositionX = positionX;
        pole.Transform.PositionY = positionY;
        pole.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/flagpole.png", ColorHex = "#FCD34D" });
        pole.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 10.0f, SizeY = 192.0f, IsTrigger = true });

        var flag = scene.CreateEntity("Goal_Flag_Pennant");
        flag.Transform.PositionX = positionX + 16.0f;
        flag.Transform.PositionY = positionY + 80.0f;
        flag.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/flag_red.png", ColorHex = "#EF4444" });
    }

    private static void CreateCastle(Scene scene, string name, float positionX, float positionY)
    {
        var castle = scene.CreateEntity(name);
        castle.Transform.PositionX = positionX;
        castle.Transform.PositionY = positionY;
        castle.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/castle.png", ColorHex = "#F8FAFC" });
        castle.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 96.0f, SizeY = 112.0f });
    }

    private static void CreateScenery(Scene scene, string name, float positionX, float positionY, float width, float height)
    {
        var scenery = scene.CreateEntity(name);
        scenery.Transform.PositionX = positionX;
        scenery.Transform.PositionY = positionY;
        scenery.Transform.ScaleX = width / 32.0f;
        scenery.Transform.ScaleY = height / 32.0f;
        string color = name.Contains("Hill", StringComparison.OrdinalIgnoreCase) ? "#16A34A"
            : (name.Contains("Bush", StringComparison.OrdinalIgnoreCase) ? "#22C55E" : "#E0F2FE");
        scenery.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/scenery.png", ColorHex = color, SortingOrder = -1 });
    }

    private static void CreateSpringPad(Scene scene, string name, float positionX, float positionY)
    {
        var spring = scene.CreateEntity(name);
        spring.Transform.PositionX = positionX;
        spring.Transform.PositionY = positionY;
        spring.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/spring.png", ColorHex = "#EC4899" });
        spring.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 28.0f, SizeY = 16.0f, IsTrigger = true });
    }

    private static void CreateCheckpoint(Scene scene, string name, float positionX, float positionY)
    {
        var cp = scene.CreateEntity(name);
        cp.Transform.PositionX = positionX;
        cp.Transform.PositionY = positionY;
        cp.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/checkpoint.png", ColorHex = "#22C55E" });
        cp.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 20.0f, SizeY = 44.0f, IsTrigger = true });
    }

    private static void CreateMovingCloudPlatform(Scene scene, string name, float positionX, float positionY, float minX, float maxX)
    {
        var mp = scene.CreateEntity(name);
        mp.Transform.PositionX = positionX;
        mp.Transform.PositionY = positionY;
        mp.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/tiles.png", ColorHex = "#38BDF8" });
        mp.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 80.0f, SizeY = 16.0f });
        var anim = new AnimationComponent { ClipName = $"{name}_Anim", Duration = 3.0f, Loop = true, IsPlaying = true };
        var track = new AnimationTrack { PropertyName = "PositionX" };
        track.Keyframes.Add(new AnimationKeyframe(0.0f, minX));
        track.Keyframes.Add(new AnimationKeyframe(1.5f, maxX));
        track.Keyframes.Add(new AnimationKeyframe(3.0f, minX));
        anim.Tracks.Add(track);
        mp.Components.Add(anim);
    }
}
