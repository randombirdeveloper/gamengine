using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public static class FpsShooterBuilder
{
    public static Scene BuildFpsScene()
    {
        var scene = new Scene
        {
            Name = "3D FPS Hospital Horror - Creature Outbreak",
            GameModule = "fps3d"
        };

        var sun = scene.CreateEntity("DirectionalSunLight");
        sun.Transform.PositionX = 6.0f; sun.Transform.PositionY = 20.0f; sun.Transform.PositionZ = -10.0f;
        sun.Transform.RotationX = 45.0f; sun.Transform.RotationY = -25.0f;
        sun.Components.Add(new LightComponent { LightType = "Directional", ColorHex = "#94A3B8", Intensity = 1.05f, Range = 180.0f });

        var player = scene.CreateEntity("FpsPlayer");
        player.Tag = "Player";
        player.Transform.PositionX = 0.0f; player.Transform.PositionY = 0.0f; player.Transform.PositionZ = -6.0f;
        player.Components.Add(new CameraComponent { Projection = "Perspective", FovOrSize = 65.0f, NearPlane = 0.1f, FarPlane = 600.0f });
        player.Components.Add(new BowComponent { Ammo = 30, MaxAmmo = 180, Damage = 38, ArrowSpeed = 90.0f, FireRate = 0.105f });
        player.Components.Add(new ColliderComponent { ShapeType = "Box3D", SizeX = 0.8f, SizeY = 1.8f });

        var hospitalFacility = scene.CreateEntity("Hospital_FacilityStructure");
        hospitalFacility.Tag = "HospitalStructure";
        hospitalFacility.Transform.PositionX = 0.0f; hospitalFacility.Transform.PositionY = 0.0f; hospitalFacility.Transform.PositionZ = 8.0f;
        hospitalFacility.Components.Add(new Mesh3DComponent { PrimitiveType = "Custom", MeshPath = "@assets://models/hospital_structure.obj", TintColorHex = "#64748B" });
        hospitalFacility.Components.Add(new Material3DComponent { ShaderName = "PBR_Standard", AlbedoColorHex = "#64748B", Roughness = 0.8f });

        AddHospitalFloor(scene, "HospitalFloor_Reception", 0.0f, -25.0f, 3.6f, 1.0f, 1.8f, "#1E293B");
        AddHospitalFloor(scene, "HospitalFloor_Hallway", 0.0f, 10.0f, 2.8f, 1.0f, 6.0f, "#0F172A");
        AddHospitalFloor(scene, "HospitalFloor_ICU", -23.0f, 10.0f, 1.8f, 1.0f, 5.0f, "#1E293B");
        AddHospitalFloor(scene, "HospitalFloor_Morgue", 23.0f, 10.0f, 1.8f, 1.0f, 5.0f, "#331E2A");

        AddHospitalDoor(scene, "HospitalDoor_Reception_ICU", 0.0f, 0.0f, -20.0f, 0.0f, 0u, false);
        AddHospitalDoor(scene, "HospitalDoor_Reception_Morgue", -14.0f, 0.0f, -10.0f, 90.0f, 1u, false);
        AddHospitalDoor(scene, "HospitalDoor_QuarantineGate", 14.0f, 0.0f, 30.0f, 90.0f, 7u, true);

        AddMedicalDesk(scene, "ReceptionDesk_West", -3.8f, 0.45f, -1.0f, 2.8f, 0.9f, 0.8f, "#475569");
        AddMedicalDesk(scene, "MedicalCabinet_East", 3.8f, 0.65f, -1.0f, 2.6f, 1.3f, 0.8f, "#475569");

        AddMonster(scene, "Zombie_Policeman_1", -3.2f, 0.0f, 9.0f, "Zombie", 120, 18, 3.2f, 4.0f, "#EF4444");
        AddMonster(scene, "Zombie_Policeman_2", 3.2f, 0.0f, 15.0f, "Zombie", 120, 18, 3.2f, 4.0f, "#EF4444");
        AddMonster(scene, "Mutant_Crawler_1", -3.6f, 0.0f, 19.0f, "Crawler", 75, 26, 5.5f, 5.0f, "#F97316");
        AddMonster(scene, "Abomination_TankBoss", 0.0f, 0.0f, 29.0f, "TankBoss", 320, 40, 2.1f, 5.0f, "#991B1B");

        var centerTarget = scene.CreateEntity("PolygonTarget_30m_SniperC");
        centerTarget.Tag = "PolygonTarget";
        centerTarget.Transform.PositionX = 0.0f; centerTarget.Transform.PositionY = 0.0f; centerTarget.Transform.PositionZ = 22.0f;
        centerTarget.Components.Add(new Mesh3DComponent { PrimitiveType = "Custom", MeshPath = "@assets://models/polygon_target.obj", TintColorHex = "#F59E0B" });
        centerTarget.Components.Add(new Material3DComponent { ShaderName = "PBR_Standard", AlbedoColorHex = "#F59E0B", Roughness = 0.5f });
        centerTarget.Components.Add(new EnemyComponent { EnemyType = "Target", MaxHealth = 100, Health = 100, Damage = 0, MoveSpeed = 0.0f, PatrolRange = 0.0f, GoldDrop = 25 });
        centerTarget.Components.Add(new InteractableComponent { PersistentId = 17u, Role = "TrainingTarget", ProfileId = "TrainingTarget", AssetId = "@assets://models/polygon_target.obj", ReachDistance = 2.5f, LocalBoundsX = 1.0f, LocalBoundsY = 2.0f, LocalBoundsZ = 1.0f, IsEnabled = true });

        AddArmoryRack(scene, "HospitalArmoryRack_West", -4.2f, 0.0f, -3.5f);
        AddArmoryRack(scene, "HospitalArmoryRack_East", 4.2f, 0.0f, -3.5f);

        AddWeaponPickup(scene, "Weapon_AK47_Rifle", "@assets://models/ak47.obj", -4.2f, 0.85f, -3.5f, 0.45f, "#38BDF8");
        AddWeaponPickup(scene, "Weapon_P90_SMG", "@assets://models/p90_smg.obj", 4.2f, 0.85f, -3.5f, 0.45f, "#818CF8");
        AddWeaponPickup(scene, "Weapon_Glock_Pistol", "@assets://models/glock_pistol.obj", -3.8f, 0.75f, 1.5f, 0.45f, "#34D399");
        AddWeaponPickup(scene, "Weapon_Combat_Knife", "@assets://models/combat_knife.obj", 3.8f, 0.75f, 1.5f, 0.45f, "#F43F5E");
        AddWeaponPickup(scene, "Weapon_SPAS12_Shotgun", "@assets://models/spas12_shotgun.obj", 5.2f, 0.85f, 14.0f, 0.45f, "#FBBF24");

        AddEquipmentPickup(scene, "Equip_TacticalHelmet", "PickupHelmet", "@assets://models/tactical_helmet.obj", -3.5f, 0.45f, 3.5f, 0.8f, "#10B981");
        AddEquipmentPickup(scene, "Equip_KevlarJacket", "PickupArmor", "@assets://models/equipment_jacket.obj", 3.5f, 0.45f, 3.5f, 0.6f, "#3B82F6");
        AddEquipmentPickup(scene, "Equip_Backpack", "PickupBackpack", "@assets://models/equipment_backpack.obj", -4.0f, 0.45f, 12.0f, 0.6f, "#A855F7");

        AddAmmoCrate(scene, "AmmoCrate_556mm_1", -4.5f, 0.25f, -4.5f);
        AddAmmoCrate(scene, "AmmoCrate_556mm_2", 4.5f, 0.25f, -4.5f);

        return scene;
    }

    private static void AddHospitalFloor(Scene scene, string name, float x, float z, float sx, float sy, float sz, string colorHex)
    {
        var floor = scene.CreateEntity(name);
        floor.Transform.PositionX = x; floor.Transform.PositionY = 0.0f; floor.Transform.PositionZ = z;
        floor.Transform.ScaleX = sx; floor.Transform.ScaleY = sy; floor.Transform.ScaleZ = sz;
        floor.Components.Add(new Mesh3DComponent { PrimitiveType = "Plane", MeshPath = "Plane", TintColorHex = colorHex });
        floor.Components.Add(new Material3DComponent { ShaderName = "PBR_Standard", AlbedoColorHex = colorHex, Roughness = 0.85f });
    }

    private static void AddHospitalDoor(Scene scene, string name, float x, float y, float z, float yaw, uint doorIndex, bool isLocked)
    {
        var door = scene.CreateEntity(name);
        door.Tag = "HospitalDoor";
        door.Transform.PositionX = x; door.Transform.PositionY = y; door.Transform.PositionZ = z;
        door.Transform.RotationY = yaw;
        door.Components.Add(new Mesh3DComponent { PrimitiveType = "Custom", MeshPath = "@assets://models/hospital_door.obj", TintColorHex = "#64748B" });
        door.Components.Add(new Material3DComponent { ShaderName = "PBR_Standard", AlbedoColorHex = "#64748B", Metallic = 0.5f, Roughness = 0.4f });
        door.Components.Add(new InteractableComponent { PersistentId = 100u + doorIndex, Role = "Door", ProfileId = isLocked ? "QuarantineDoor" : "HospitalDoor", AssetId = "@assets://models/hospital_door.obj", PrimarySocketId = "door_handle", ReachDistance = 2.5f, IsEnabled = true });
        door.Components.Add(new HingeComponent { DoorIndex = doorIndex, IsLocked = isLocked, IsOpen = false, OpenAngleDeg = 90.0f });
    }

    private static void AddMedicalDesk(Scene scene, string name, float x, float y, float z, float sx, float sy, float sz, string colorHex)
    {
        var desk = scene.CreateEntity(name);
        desk.Tag = "SolidCover";
        desk.Transform.PositionX = x; desk.Transform.PositionY = y; desk.Transform.PositionZ = z;
        desk.Transform.ScaleX = sx; desk.Transform.ScaleY = sy; desk.Transform.ScaleZ = sz;
        desk.Components.Add(new Mesh3DComponent { PrimitiveType = "Cube", MeshPath = "Cube", TintColorHex = colorHex });
        desk.Components.Add(new Material3DComponent { ShaderName = "PBR_Standard", AlbedoColorHex = colorHex, Roughness = 0.65f });
        desk.Components.Add(new ColliderComponent { ShapeType = "Box3D", SizeX = 1.0f, SizeY = 1.0f });
    }

    private static void AddMonster(Scene scene, string name, float x, float y, float z, string kind, int hp, int dmg, float speed, float patrol, string colorHex)
    {
        var monster = scene.CreateEntity(name);
        monster.Tag = "MonsterCreature";
        monster.Transform.PositionX = x; monster.Transform.PositionY = y; monster.Transform.PositionZ = z;
        if (kind == "TankBoss") { monster.Transform.ScaleX = 1.35f; monster.Transform.ScaleY = 1.35f; monster.Transform.ScaleZ = 1.35f; }
        else if (kind == "Crawler") { monster.Transform.ScaleX = 1.1f; monster.Transform.ScaleY = 0.75f; monster.Transform.ScaleZ = 1.1f; }
        else { monster.Transform.ScaleX = 1.0f; monster.Transform.ScaleY = 1.0f; monster.Transform.ScaleZ = 1.0f; }

        monster.Components.Add(new Mesh3DComponent { PrimitiveType = "Custom", MeshPath = "@assets://models/monster_zombie.obj", TintColorHex = colorHex });
        monster.Components.Add(new Material3DComponent { ShaderName = "PBR_Standard", AlbedoColorHex = colorHex, Metallic = 0.3f, Roughness = 0.6f });
        monster.Components.Add(new EnemyComponent { EnemyType = kind, MaxHealth = hp, Health = hp, Damage = dmg, MoveSpeed = speed, PatrolRange = patrol, DetectionRadius = 24.0f, AttackRange = 2.4f, GoldDrop = 45, XpReward = 75 });
    }

    private static void AddArmoryRack(Scene scene, string name, float x, float y, float z)
    {
        var rack = scene.CreateEntity(name);
        rack.Tag = "ArmoryRack";
        rack.Transform.PositionX = x; rack.Transform.PositionY = y; rack.Transform.PositionZ = z;
        rack.Components.Add(new Mesh3DComponent { PrimitiveType = "Custom", MeshPath = "@assets://models/hospital_ammorack.obj", TintColorHex = "#475569" });
        rack.Components.Add(new Material3DComponent { ShaderName = "PBR_Standard", AlbedoColorHex = "#475569", Metallic = 0.7f, Roughness = 0.3f });
    }

    private static void AddWeaponPickup(Scene scene, string name, string meshPath, float x, float y, float z, float scale, string colorHex)
    {
        var weapon = scene.CreateEntity(name);
        weapon.Tag = "PickupWeapon";
        weapon.Transform.PositionX = x; weapon.Transform.PositionY = y; weapon.Transform.PositionZ = z;
        weapon.Transform.ScaleX = scale; weapon.Transform.ScaleY = scale; weapon.Transform.ScaleZ = scale;
        weapon.Components.Add(new Mesh3DComponent { PrimitiveType = "Custom", MeshPath = meshPath, TintColorHex = colorHex });
        weapon.Components.Add(new Material3DComponent { ShaderName = "PBR_Standard", AlbedoColorHex = colorHex, Metallic = 0.8f, Roughness = 0.25f });
    }

    private static void AddEquipmentPickup(Scene scene, string name, string tag, string meshPath, float x, float y, float z, float scale, string colorHex)
    {
        var equip = scene.CreateEntity(name);
        equip.Tag = tag;
        equip.Transform.PositionX = x; equip.Transform.PositionY = y; equip.Transform.PositionZ = z;
        equip.Transform.ScaleX = scale; equip.Transform.ScaleY = scale; equip.Transform.ScaleZ = scale;
        equip.Components.Add(new Mesh3DComponent { PrimitiveType = "Custom", MeshPath = meshPath, TintColorHex = colorHex });
        equip.Components.Add(new Material3DComponent { ShaderName = "PBR_Standard", AlbedoColorHex = colorHex, Metallic = 0.4f, Roughness = 0.5f });
    }

    private static void AddAmmoCrate(Scene scene, string name, float x, float y, float z)
    {
        var crate = scene.CreateEntity(name);
        crate.Tag = "PickupAmmo";
        crate.Transform.PositionX = x; crate.Transform.PositionY = y; crate.Transform.PositionZ = z;
        crate.Transform.ScaleX = 0.8f; crate.Transform.ScaleY = 0.8f; crate.Transform.ScaleZ = 0.8f;
        crate.Components.Add(new Mesh3DComponent { PrimitiveType = "Custom", MeshPath = "@assets://models/ammo_crate.obj", TintColorHex = "#EAB308" });
        crate.Components.Add(new Material3DComponent { ShaderName = "PBR_Standard", AlbedoColorHex = "#EAB308", Metallic = 0.6f, Roughness = 0.35f });
    }
}
