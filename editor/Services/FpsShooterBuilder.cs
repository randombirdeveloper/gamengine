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
        sun.Transform.PositionX = 8.0f; sun.Transform.PositionY = 22.0f; sun.Transform.PositionZ = -12.0f;
        sun.Transform.RotationX = 50.0f; sun.Transform.RotationY = -25.0f;
        sun.Components.Add(new LightComponent { LightType = "Directional", ColorHex = "#E2E8F0", Intensity = 1.15f, Range = 180.0f });

        var player = scene.CreateEntity("FpsPlayer");
        player.Tag = "Player";
        player.Transform.PositionX = 0.0f; player.Transform.PositionY = 0.0f; player.Transform.PositionZ = -18.0f;
        player.Components.Add(new CameraComponent { Projection = "Perspective", FovOrSize = 65.0f, NearPlane = 0.1f, FarPlane = 600.0f });
        player.Components.Add(new BowComponent { Ammo = 30, MaxAmmo = 180, Damage = 38, ArrowSpeed = 90.0f, FireRate = 0.105f });
        player.Components.Add(new ColliderComponent { ShapeType = "Box3D", SizeX = 0.8f, SizeY = 1.8f });

        var hospitalFacility = scene.CreateEntity("Hospital_FacilityStructure");
        hospitalFacility.Tag = "HospitalStructure";
        hospitalFacility.Transform.PositionX = 0.0f; hospitalFacility.Transform.PositionY = 0.0f; hospitalFacility.Transform.PositionZ = 6.0f;
        hospitalFacility.Transform.ScaleX = 1.0f; hospitalFacility.Transform.ScaleY = 1.0f; hospitalFacility.Transform.ScaleZ = 1.0f;
        hospitalFacility.Components.Add(new Mesh3DComponent { PrimitiveType = "Custom", MeshPath = "@assets://models/hospital_structure.obj", TintColorHex = "#94A3B8" });
        hospitalFacility.Components.Add(new Material3DComponent { ShaderName = "PBR_Standard", AlbedoColorHex = "#94A3B8", Roughness = 0.8f });

        AddHospitalRoomFloor(scene, "HospitalFloor_Reception", 0.0f, -18.0f, 2.4f, 1.0f, 2.0f, "#1E293B");
        AddHospitalRoomFloor(scene, "HospitalFloor_Triage", -16.0f, -8.0f, 2.0f, 1.0f, 1.8f, "#0F172A");
        AddHospitalRoomFloor(scene, "HospitalFloor_Surgical", 16.0f, -8.0f, 2.0f, 1.0f, 1.8f, "#1E293B");
        AddHospitalRoomFloor(scene, "HospitalFloor_ICU", -16.0f, 12.0f, 2.0f, 1.0f, 1.8f, "#0F172A");
        AddHospitalRoomFloor(scene, "HospitalFloor_Morgue", 16.0f, 12.0f, 2.0f, 1.0f, 1.8f, "#331E2A");
        AddHospitalRoomFloor(scene, "HospitalFloor_Quarantine", 0.0f, 28.0f, 2.8f, 1.0f, 2.2f, "#3F1D1D");

        AddHospitalDoor(scene, "HospitalDoor_Reception_Triage", -8.0f, 0.0f, -12.0f);
        AddHospitalDoor(scene, "HospitalDoor_Reception_Surgical", 8.0f, 0.0f, -12.0f);
        AddHospitalDoor(scene, "HospitalDoor_Corridor_ICU", -8.0f, 0.0f, 4.0f);
        AddHospitalDoor(scene, "HospitalDoor_Corridor_Morgue", 8.0f, 0.0f, 4.0f);
        AddHospitalDoor(scene, "HospitalDoor_QuarantineGate", 0.0f, 0.0f, 18.0f);

        AddPerimeterWall(scene, "PerimeterWall_North", 0.0f, 2.2f, 36.0f, 72.0f, 4.5f, 0.8f, "#1E293B");
        AddPerimeterWall(scene, "PerimeterWall_South", 0.0f, 2.2f, -36.0f, 72.0f, 4.5f, 0.8f, "#1E293B");
        AddPerimeterWall(scene, "PerimeterWall_West", -36.0f, 2.2f, 0.0f, 0.8f, 4.5f, 72.0f, "#1E293B");
        AddPerimeterWall(scene, "PerimeterWall_East", 36.0f, 2.2f, 0.0f, 0.8f, 4.5f, 72.0f, "#1E293B");

        AddCoverDivider(scene, "HospitalDivider_HallwayL", -5.5f, 1.1f, -4.0f, 3.6f, 2.2f, 0.6f, "#475569");
        AddCoverDivider(scene, "HospitalDivider_HallwayR", 5.5f, 1.1f, -4.0f, 3.6f, 2.2f, 0.6f, "#475569");
        AddCoverDivider(scene, "MedicalDesk_Reception", -4.0f, 0.6f, -14.0f, 4.2f, 1.2f, 1.1f, "#64748B");
        AddCoverDivider(scene, "SurgicalBed_Center", 16.0f, 0.55f, -8.0f, 2.8f, 1.1f, 1.4f, "#CBD5E1");
        AddCoverDivider(scene, "MorgueFreezer_Wall", 24.0f, 1.2f, 14.0f, 2.2f, 2.4f, 5.0f, "#475569");

        AddMonster(scene, "Zombie_Policeman_1", -15.0f, 0.0f, -8.0f, "Zombie", 120, 18, 3.2f, 5.0f, "#EF4444");
        AddMonster(scene, "Zombie_Policeman_2", -17.0f, 0.0f, -6.0f, "Zombie", 120, 18, 3.2f, 5.0f, "#EF4444");
        AddMonster(scene, "Zombie_Policeman_3", -16.0f, 0.0f, 12.0f, "Zombie", 120, 18, 3.2f, 5.5f, "#EF4444");
        AddMonster(scene, "Zombie_Policeman_4", -4.0f, 0.0f, 4.0f, "Zombie", 120, 18, 3.2f, 6.0f, "#EF4444");

        AddMonster(scene, "Mutant_Crawler_1", 16.0f, 0.0f, -6.0f, "Crawler", 75, 26, 6.4f, 7.0f, "#F97316");
        AddMonster(scene, "Mutant_Crawler_2", 15.0f, 0.0f, 10.0f, "Crawler", 75, 26, 6.4f, 7.5f, "#F97316");
        AddMonster(scene, "Mutant_Crawler_3", 14.0f, 0.0f, 24.0f, "Crawler", 75, 26, 6.4f, 8.0f, "#F97316");

        AddMonster(scene, "Abomination_TankBoss", 0.0f, 0.0f, 30.0f, "TankBoss", 320, 40, 2.1f, 6.5f, "#991B1B");

        var centerTarget = scene.CreateEntity("PolygonTarget_30m_SniperC");
        centerTarget.Tag = "PolygonTarget";
        centerTarget.Transform.PositionX = 0.0f; centerTarget.Transform.PositionY = 0.0f; centerTarget.Transform.PositionZ = 22.0f;
        centerTarget.Components.Add(new Mesh3DComponent { PrimitiveType = "Custom", MeshPath = "@assets://models/polygon_target.obj", TintColorHex = "#F59E0B" });
        centerTarget.Components.Add(new Material3DComponent { ShaderName = "PBR_Standard", AlbedoColorHex = "#F59E0B", Roughness = 0.5f });
        centerTarget.Components.Add(new EnemyComponent { EnemyType = "Target", MaxHealth = 100, Health = 100, Damage = 0, MoveSpeed = 0.0f, PatrolRange = 0.0f, GoldDrop = 25 });

        AddArmoryRack(scene, "HospitalArmoryRack_West", -3.5f, 0.0f, -16.0f);
        AddArmoryRack(scene, "HospitalArmoryRack_East", 3.5f, 0.0f, -16.0f);

        AddWeaponPickup(scene, "Weapon_AK47_Rifle", "@assets://models/ak47.obj", -3.5f, 0.95f, -16.0f, 1.0f, "#38BDF8");
        AddWeaponPickup(scene, "Weapon_P90_SMG", "@assets://models/p90_smg.obj", 3.5f, 0.95f, -16.0f, 1.0f, "#818CF8");
        AddWeaponPickup(scene, "Weapon_Glock_Pistol", "@assets://models/glock_pistol.obj", -1.8f, 0.90f, -14.0f, 1.0f, "#34D399");
        AddWeaponPickup(scene, "Weapon_Combat_Knife", "@assets://models/combat_knife.obj", 1.8f, 0.90f, -14.0f, 1.0f, "#F43F5E");
        AddWeaponPickup(scene, "Weapon_SPAS12_Shotgun", "@assets://models/spas12_shotgun.obj", 0.0f, 0.95f, 14.0f, 1.0f, "#FBBF24");

        AddEquipmentPickup(scene, "Equip_TacticalHelmet", "PickupHelmet", "@assets://models/tactical_helmet.obj", -14.0f, 0.5f, -9.0f, 1.3f, "#10B981");
        AddEquipmentPickup(scene, "Equip_KevlarJacket", "PickupJacket", "@assets://models/equipment_jacket.obj", 14.0f, 0.5f, -9.0f, 1.0f, "#3B82F6");
        AddEquipmentPickup(scene, "Equip_Backpack", "PickupBackpack", "@assets://models/equipment_backpack.obj", -14.0f, 0.5f, 10.0f, 1.0f, "#A855F7");
        AddEquipmentPickup(scene, "Equip_CombatBoots", "PickupBoots", "@assets://models/equipment_shoes.obj", 14.0f, 0.4f, 10.0f, 1.0f, "#64748B");

        AddAmmoCrate(scene, "AmmoCrate_556mm_1", -5.0f, 0.3f, -17.0f);
        AddAmmoCrate(scene, "AmmoCrate_556mm_2", 5.0f, 0.3f, -17.0f);
        AddAmmoCrate(scene, "AmmoCrate_556mm_3", 0.0f, 0.3f, 8.0f);

        return scene;
    }

    private static void AddHospitalRoomFloor(Scene scene, string name, float x, float z, float sx, float sy, float sz, string colorHex)
    {
        var floor = scene.CreateEntity(name);
        floor.Transform.PositionX = x; floor.Transform.PositionY = 0.0f; floor.Transform.PositionZ = z;
        floor.Transform.ScaleX = sx; floor.Transform.ScaleY = sy; floor.Transform.ScaleZ = sz;
        floor.Components.Add(new Mesh3DComponent { PrimitiveType = "Plane", MeshPath = "Plane", TintColorHex = colorHex });
        floor.Components.Add(new Material3DComponent { ShaderName = "PBR_Standard", AlbedoColorHex = colorHex, Roughness = 0.85f });
    }

    private static void AddHospitalDoor(Scene scene, string name, float x, float y, float z)
    {
        var door = scene.CreateEntity(name);
        door.Tag = "HospitalDoor";
        door.Transform.PositionX = x; door.Transform.PositionY = y; door.Transform.PositionZ = z;
        door.Transform.ScaleX = 1.0f; door.Transform.ScaleY = 1.0f; door.Transform.ScaleZ = 1.0f;
        door.Components.Add(new Mesh3DComponent { PrimitiveType = "Custom", MeshPath = "@assets://models/hospital_door.obj", TintColorHex = "#64748B" });
        door.Components.Add(new Material3DComponent { ShaderName = "PBR_Standard", AlbedoColorHex = "#64748B", Metallic = 0.5f, Roughness = 0.4f });
        door.Components.Add(new ColliderComponent { ShapeType = "Box3D", SizeX = 1.2f, SizeY = 2.4f });
    }

    private static void AddPerimeterWall(Scene scene, string name, float x, float y, float z, float sx, float sy, float sz, string colorHex)
    {
        var wall = scene.CreateEntity(name);
        wall.Tag = "SolidCover";
        wall.Transform.PositionX = x; wall.Transform.PositionY = y; wall.Transform.PositionZ = z;
        wall.Transform.ScaleX = sx; wall.Transform.ScaleY = sy; wall.Transform.ScaleZ = sz;
        wall.Components.Add(new Mesh3DComponent { PrimitiveType = "Cube", MeshPath = "Cube", TintColorHex = colorHex });
        wall.Components.Add(new Material3DComponent { ShaderName = "PBR_Standard", AlbedoColorHex = colorHex, Roughness = 0.7f });
        wall.Components.Add(new ColliderComponent { ShapeType = "Box3D", SizeX = 1.0f, SizeY = 1.0f });
    }

    private static void AddCoverDivider(Scene scene, string name, float x, float y, float z, float sx, float sy, float sz, string colorHex)
    {
        var cover = scene.CreateEntity(name);
        cover.Tag = "SolidCover";
        cover.Transform.PositionX = x; cover.Transform.PositionY = y; cover.Transform.PositionZ = z;
        cover.Transform.ScaleX = sx; cover.Transform.ScaleY = sy; cover.Transform.ScaleZ = sz;
        cover.Components.Add(new Mesh3DComponent { PrimitiveType = "Cube", MeshPath = "Cube", TintColorHex = colorHex });
        cover.Components.Add(new Material3DComponent { ShaderName = "PBR_Standard", AlbedoColorHex = colorHex, Roughness = 0.65f });
        cover.Components.Add(new ColliderComponent { ShapeType = "Box3D", SizeX = 1.0f, SizeY = 1.0f });
    }

    private static void AddMonster(Scene scene, string name, float x, float y, float z, string kind, int hp, int dmg, float speed, float patrol, string colorHex)
    {
        var monster = scene.CreateEntity(name);
        monster.Tag = "MonsterCreature";
        monster.Transform.PositionX = x; monster.Transform.PositionY = y; monster.Transform.PositionZ = z;
        if (kind == "TankBoss") { monster.Transform.ScaleX = 1.45f; monster.Transform.ScaleY = 1.45f; monster.Transform.ScaleZ = 1.45f; }
        else if (kind == "Crawler") { monster.Transform.ScaleX = 1.15f; monster.Transform.ScaleY = 0.75f; monster.Transform.ScaleZ = 1.25f; }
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
        rack.Transform.ScaleX = 1.0f; rack.Transform.ScaleY = 1.0f; rack.Transform.ScaleZ = 1.0f;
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
        crate.Transform.ScaleX = 1.2f; crate.Transform.ScaleY = 1.2f; crate.Transform.ScaleZ = 1.2f;
        crate.Components.Add(new Mesh3DComponent { PrimitiveType = "Custom", MeshPath = "@assets://models/ammo_crate.obj", TintColorHex = "#EAB308" });
        crate.Components.Add(new Material3DComponent { ShaderName = "PBR_Standard", AlbedoColorHex = "#EAB308", Metallic = 0.6f, Roughness = 0.35f });
    }
}
