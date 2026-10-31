using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public static class FpsShooterBuilder
{
    public static Scene BuildFpsScene()
    {
        var scene = new Scene
        {
            Name = "3D FPS Tactical Polygon & Bot Arena",
            GameModule = "fps3d"
        };

        var sun = scene.CreateEntity("DirectionalSunLight");
        sun.Transform.PositionX = 12.0f; sun.Transform.PositionY = 25.0f; sun.Transform.PositionZ = -15.0f;
        sun.Transform.RotationX = 45.0f; sun.Transform.RotationY = -30.0f;
        sun.Components.Add(new LightComponent { LightType = "Directional", ColorHex = "#FFFBEB", Intensity = 1.35f, Range = 150.0f });

        var player = scene.CreateEntity("FpsPlayer");
        player.Tag = "Player";
        player.Transform.PositionX = 0.0f; player.Transform.PositionY = 0.0f; player.Transform.PositionZ = -14.0f;
        player.Components.Add(new CameraComponent { Projection = "Perspective", FovOrSize = 65.0f, NearPlane = 0.1f, FarPlane = 500.0f });
        player.Components.Add(new BowComponent { Ammo = 30, MaxAmmo = 150, Damage = 28, ArrowSpeed = 48.0f, FireRate = 0.11f });
        player.Components.Add(new ColliderComponent { ShapeType = "Box3D", SizeX = 0.9f, SizeY = 1.8f });

        AddFloorTile(scene, "ArenaFloor_Center", 0.0f, 0.0f, 3.6f, 1.0f, 3.6f, "#1E293B");
        AddFloorTile(scene, "RangeFloor_North", 0.0f, 24.0f, 3.6f, 1.0f, 2.4f, "#0F172A");
        AddFloorTile(scene, "ArmoryPad_West", -10.0f, -10.0f, 1.2f, 1.0f, 1.2f, "#1E3A8A");
        AddFloorTile(scene, "CombatPad_East", 10.0f, 6.0f, 1.6f, 1.0f, 1.6f, "#31102F");

        AddWallOrCover(scene, "PerimeterWall_North", 0.0f, 2.2f, 35.0f, 36.0f, 4.4f, 0.8f, "#334155");
        AddWallOrCover(scene, "PerimeterWall_South", 0.0f, 2.2f, -20.0f, 36.0f, 4.4f, 0.8f, "#334155");
        AddWallOrCover(scene, "PerimeterWall_West", -18.0f, 2.2f, 7.5f, 0.8f, 4.4f, 55.0f, "#334155");
        AddWallOrCover(scene, "PerimeterWall_East", 18.0f, 2.2f, 7.5f, 0.8f, 4.4f, 55.0f, "#334155");

        AddWallOrCover(scene, "ShootingBooth_DividerL", -4.5f, 0.6f, -8.0f, 3.2f, 1.2f, 0.6f, "#475569");
        AddWallOrCover(scene, "ShootingBooth_DividerR", 4.5f, 0.6f, -8.0f, 3.2f, 1.2f, 0.6f, "#475569");
        AddWallOrCover(scene, "TacticalCover_MidL", -6.5f, 0.6f, 2.0f, 2.8f, 1.2f, 0.7f, "#64748B");
        AddWallOrCover(scene, "TacticalCover_MidR", 6.5f, 0.6f, 2.0f, 2.8f, 1.2f, 0.7f, "#64748B");
        AddWallOrCover(scene, "TacticalBunker_Center", 0.0f, 0.55f, 9.0f, 3.4f, 1.1f, 0.8f, "#475569");

        AddPolygonTarget(scene, "PolygonTarget_10m_L", -3.5f, 0.0f, -2.0f, 60, 0.0f, "#F59E0B");
        AddPolygonTarget(scene, "PolygonTarget_10m_R", 3.5f, 0.0f, -2.0f, 60, 0.0f, "#F59E0B");
        AddPolygonTarget(scene, "PolygonTarget_20m_MovingL", -5.0f, 0.0f, 6.0f, 80, 4.5f, "#38BDF8");
        AddPolygonTarget(scene, "PolygonTarget_20m_MovingR", 5.0f, 0.0f, 6.0f, 80, 4.5f, "#38BDF8");
        AddPolygonTarget(scene, "PolygonTarget_30m_SniperL", -8.0f, 0.0f, 18.0f, 100, 6.0f, "#EC4899");
        AddPolygonTarget(scene, "PolygonTarget_30m_SniperC", 0.0f, 0.0f, 22.0f, 100, 7.5f, "#EC4899");
        AddPolygonTarget(scene, "PolygonTarget_30m_SniperR", 8.0f, 0.0f, 18.0f, 100, 6.0f, "#EC4899");

        AddEnemyBot(scene, "TacticalBot_Scout_1", -9.0f, 0.0f, 4.0f, "TacticalBot", 100, 10, 3.2f, 5.5f, "#EF4444");
        AddEnemyBot(scene, "TacticalBot_Scout_2", 9.0f, 0.0f, 5.0f, "TacticalBot", 100, 10, 3.2f, 5.5f, "#EF4444");
        AddEnemyBot(scene, "TacticalBot_Assault_3", -6.0f, 0.0f, 14.0f, "TacticalBot", 140, 14, 3.6f, 7.0f, "#DC2626");
        AddEnemyBot(scene, "TacticalBot_Assault_4", 6.0f, 0.0f, 14.0f, "TacticalBot", 140, 14, 3.6f, 7.0f, "#DC2626");
        AddEnemyBot(scene, "TacticalBot_HeavyCommander", 0.0f, 0.0f, 26.0f, "Boss", 260, 20, 2.8f, 8.0f, "#991B1B");

        AddPickupItem(scene, "TacticalHelmet_Kask_1", "PickupHelmet", "@assets://models/tactical_helmet.obj", -8.5f, 0.45f, -10.0f, 1.3f, "#10B981");
        AddPickupItem(scene, "TacticalHelmet_Kask_2", "PickupHelmet", "@assets://models/tactical_helmet.obj", 11.0f, 0.45f, 8.0f, 1.3f, "#10B981");
        AddPickupItem(scene, "KevlarArmor_Zirh_1", "PickupArmor", "@assets://models/kevlar_armor.obj", -11.0f, 0.45f, -10.0f, 1.25f, "#3B82F6");
        AddPickupItem(scene, "KevlarArmor_Zirh_2", "PickupArmor", "@assets://models/kevlar_armor.obj", -11.0f, 0.45f, 10.0f, 1.25f, "#3B82F6");
        AddPickupItem(scene, "AmmoCrate_556mm_1", "PickupAmmo", "@assets://models/ammo_crate.obj", -6.0f, 0.25f, -10.0f, 1.2f, "#EAB308");
        AddPickupItem(scene, "AmmoCrate_556mm_2", "PickupAmmo", "@assets://models/ammo_crate.obj", 6.0f, 0.25f, -10.0f, 1.2f, "#EAB308");
        AddPickupItem(scene, "AmmoCrate_556mm_3", "PickupAmmo", "@assets://models/ammo_crate.obj", 0.0f, 0.25f, 12.0f, 1.2f, "#EAB308");

        var weaponRack = scene.CreateEntity("ArmoryRifleDisplay");
        weaponRack.Transform.PositionX = -9.5f; weaponRack.Transform.PositionY = 1.1f; weaponRack.Transform.PositionZ = -13.0f;
        weaponRack.Transform.RotationY = 45.0f;
        weaponRack.Transform.ScaleX = 1.8f; weaponRack.Transform.ScaleY = 1.8f; weaponRack.Transform.ScaleZ = 1.8f;
        weaponRack.Components.Add(new Mesh3DComponent { PrimitiveType = "Custom", MeshPath = "@assets://models/assault_rifle.obj", TintColorHex = "#38BDF8" });
        weaponRack.Components.Add(new Material3DComponent { ShaderName = "PBR_Standard", AlbedoColorHex = "#38BDF8", Metallic = 0.85f, Roughness = 0.2f });

        return scene;
    }

    private static void AddFloorTile(Scene scene, string name, float x, float z, float sx, float sy, float sz, string colorHex)
    {
        var floor = scene.CreateEntity(name);
        floor.Transform.PositionX = x; floor.Transform.PositionY = 0.0f; floor.Transform.PositionZ = z;
        floor.Transform.ScaleX = sx; floor.Transform.ScaleY = sy; floor.Transform.ScaleZ = sz;
        floor.Components.Add(new Mesh3DComponent { PrimitiveType = "Plane", MeshPath = "Plane", TintColorHex = colorHex });
        floor.Components.Add(new Material3DComponent { ShaderName = "PBR_Standard", AlbedoColorHex = colorHex, Roughness = 0.85f });
    }

    private static void AddWallOrCover(Scene scene, string name, float x, float y, float z, float sx, float sy, float sz, string colorHex)
    {
        var wall = scene.CreateEntity(name);
        wall.Tag = "SolidCover";
        wall.Transform.PositionX = x; wall.Transform.PositionY = y; wall.Transform.PositionZ = z;
        wall.Transform.ScaleX = sx; wall.Transform.ScaleY = sy; wall.Transform.ScaleZ = sz;
        wall.Components.Add(new Mesh3DComponent { PrimitiveType = "Cube", MeshPath = "Cube", TintColorHex = colorHex });
        wall.Components.Add(new Material3DComponent { ShaderName = "PBR_Standard", AlbedoColorHex = colorHex, Roughness = 0.7f });
        wall.Components.Add(new ColliderComponent { ShapeType = "Box3D", SizeX = 1.0f, SizeY = 1.0f });
    }

    private static void AddPolygonTarget(Scene scene, string name, float x, float y, float z, int hp, float patrolRange, string colorHex)
    {
        var target = scene.CreateEntity(name);
        target.Tag = "PolygonTarget";
        target.Transform.PositionX = x; target.Transform.PositionY = y; target.Transform.PositionZ = z;
        target.Components.Add(new Mesh3DComponent { PrimitiveType = "Custom", MeshPath = "@assets://models/polygon_target.obj", TintColorHex = colorHex });
        target.Components.Add(new Material3DComponent { ShaderName = "PBR_Standard", AlbedoColorHex = colorHex, Roughness = 0.35f });
        target.Components.Add(new EnemyComponent { EnemyType = "PolygonTarget", Health = hp, MaxHealth = hp, Damage = 0, MoveSpeed = patrolRange > 0 ? 2.8f : 0.0f, PatrolRange = patrolRange, GoldDrop = 15, XpReward = 20 });
    }

    private static void AddEnemyBot(Scene scene, string name, float x, float y, float z, string type, int hp, int dmg, float speed, float patrol, string colorHex)
    {
        var bot = scene.CreateEntity(name);
        bot.Tag = "EnemyBot";
        bot.Transform.PositionX = x; bot.Transform.PositionY = y; bot.Transform.PositionZ = z;
        if (type == "Boss") { bot.Transform.ScaleX = 1.35f; bot.Transform.ScaleY = 1.35f; bot.Transform.ScaleZ = 1.35f; }
        bot.Components.Add(new Mesh3DComponent { PrimitiveType = "Custom", MeshPath = "@assets://models/enemy_bot.obj", TintColorHex = colorHex });
        bot.Components.Add(new Material3DComponent { ShaderName = "PBR_Standard", AlbedoColorHex = colorHex, Metallic = 0.6f, Roughness = 0.3f });
        bot.Components.Add(new EnemyComponent { EnemyType = type, Health = hp, MaxHealth = hp, Damage = dmg, MoveSpeed = speed, PatrolRange = patrol, DetectionRadius = 18.0f, AttackRange = 2.2f, GoldDrop = 35, XpReward = 50 });
    }

    private static void AddPickupItem(Scene scene, string name, string tag, string meshPath, float x, float y, float z, float scale, string colorHex)
    {
        var item = scene.CreateEntity(name);
        item.Tag = tag;
        item.Transform.PositionX = x; item.Transform.PositionY = y; item.Transform.PositionZ = z;
        item.Transform.ScaleX = scale; item.Transform.ScaleY = scale; item.Transform.ScaleZ = scale;
        item.Components.Add(new Mesh3DComponent { PrimitiveType = "Custom", MeshPath = meshPath, TintColorHex = colorHex });
        item.Components.Add(new Material3DComponent { ShaderName = "PBR_Standard", AlbedoColorHex = colorHex, Metallic = 0.5f, Roughness = 0.25f });
    }
}
