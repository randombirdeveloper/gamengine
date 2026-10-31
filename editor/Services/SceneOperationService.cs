using System.IO;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public sealed class SceneOperationService
{
    public static Entity SpawnFromDrop(Scene scene, string itemType, float worldX, float worldY, HistoryService history, string workspaceRoot = "")
    {
        if (itemType.EndsWith(".prefab", StringComparison.OrdinalIgnoreCase))
        {
            string fileName = Path.GetFileName(itemType);
            string p1 = Path.IsPathRooted(itemType) ? itemType : Path.Combine(workspaceRoot, "data", "assets", itemType);
            string p2 = Path.Combine(workspaceRoot, "data", "assets", "prefabs", fileName);
            string p3 = Path.Combine(workspaceRoot, "data", "prefabs", fileName);
            string prefabPath = File.Exists(p1) ? p1 : (File.Exists(p2) ? p2 : (File.Exists(p3) ? p3 : itemType));
            if (File.Exists(prefabPath) && PrefabService.InstantiatePrefab(prefabPath, scene, worldX, worldY, history) is { } prefabEnt)
                return prefabEnt;
        }

        var ent = scene.CreateEntity(itemType);
        ent.Transform.PositionX = worldX;
        ent.Transform.PositionY = worldY;

        if (itemType.Contains("Floor", StringComparison.OrdinalIgnoreCase) ||
            itemType.Contains("Platform", StringComparison.OrdinalIgnoreCase) ||
            itemType.Contains("Ground", StringComparison.OrdinalIgnoreCase))
        {
            ent.Name = itemType.Contains("Platform", StringComparison.OrdinalIgnoreCase) ? "Platform" : "Floor";
            ent.Transform.ScaleX = 10.0f;
            ent.Transform.ScaleY = 1.0f;
            ent.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/floor.png", ColorHex = "#2D3748" });
            ent.Components.Add(new ColliderComponent { SizeX = 320.0f, SizeY = 32.0f, ShapeType = "Box2D" });
            ent.Components.Add(new RigidbodyComponent { BodyType = "Static" });
        }
        else if (itemType.Contains("Sprite", StringComparison.OrdinalIgnoreCase) ||
                 itemType.EndsWith(".png", StringComparison.OrdinalIgnoreCase))
        {
            ent.Name = Path.GetFileNameWithoutExtension(itemType);
            ent.Components.Add(new SpriteRendererComponent { TexturePath = itemType.EndsWith(".png", StringComparison.OrdinalIgnoreCase) ? itemType : "@assets://textures/hero.png" });
            ent.Components.Add(new ColliderComponent { SizeX = 32.0f, SizeY = 32.0f });
        }
        else if (itemType.Contains("Light", StringComparison.OrdinalIgnoreCase))
        {
            ent.Name = "PointLight";
            ent.Components.Add(new LightComponent { LightType = "Point", Intensity = 1.5f, Range = 120.0f, ColorHex = "#F59E0B" });
        }
        else if (itemType.Contains("Camera", StringComparison.OrdinalIgnoreCase))
        {
            ent.Name = "MainCamera";
            ent.Components.Add(new CameraComponent());
        }
        else if (itemType.Contains("Physics", StringComparison.OrdinalIgnoreCase) ||
                 itemType.Contains("Body", StringComparison.OrdinalIgnoreCase))
        {
            ent.Name = "PhysicsObject";
            ent.Components.Add(new RigidbodyComponent { BodyType = "Dynamic", Mass = 1.0f });
            ent.Components.Add(new ColliderComponent { SizeX = 32.0f, SizeY = 32.0f, ShapeType = "Box2D" });
        }
        else if (itemType.EndsWith(".wav", StringComparison.OrdinalIgnoreCase) ||
                 itemType.EndsWith(".ogg", StringComparison.OrdinalIgnoreCase))
        {
            ent.Name = Path.GetFileNameWithoutExtension(itemType);
            ent.Components.Add(new AudioSourceComponent { ClipPath = itemType, Volume = 1.0f });
        }
        else if (itemType.EndsWith(".c", StringComparison.OrdinalIgnoreCase) ||
                 itemType.EndsWith(".bp", StringComparison.OrdinalIgnoreCase))
        {
            ent.Name = Path.GetFileNameWithoutExtension(itemType);
            ent.Components.Add(new ScriptComponent { ScriptFile = $"@scripts://{Path.GetFileName(itemType)}" });
        }
        else if (itemType.EndsWith(".prefab", StringComparison.OrdinalIgnoreCase))
        {
            ent.Name = Path.GetFileNameWithoutExtension(itemType);
            ent.Components.Add(new SpriteRendererComponent());
            ent.Components.Add(new ColliderComponent());
        }
        else if (itemType.Equals("BrickBlock", StringComparison.OrdinalIgnoreCase) || itemType.Equals("QuestionBlock", StringComparison.OrdinalIgnoreCase))
        {
            bool isQ = itemType.StartsWith("Q", StringComparison.OrdinalIgnoreCase);
            ent.Name = isQ ? "QuestionBlock" : "BrickBlock";
            ent.Components.Add(new SpriteRendererComponent { TexturePath = isQ ? "@assets://textures/block_question.png" : "@assets://textures/block_brick.png", ColorHex = isQ ? "#F59E0B" : "#B45309" });
            ent.Components.Add(new ColliderComponent { SizeX = 32.0f, SizeY = 32.0f, ShapeType = "Box2D" });
        }
        else if (itemType.Equals("WarpPipe", StringComparison.OrdinalIgnoreCase))
        {
            ent.Name = "WarpPipe";
            ent.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/pipe.png", ColorHex = "#16A34A" });
            ent.Components.Add(new ColliderComponent { SizeX = 48.0f, SizeY = 64.0f, ShapeType = "Box2D" });
        }
        else if (itemType.Equals("Goomba", StringComparison.OrdinalIgnoreCase))
        {
            ent.Name = "Enemy_Goomba";
            ent.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/goomba.png", ColorHex = "#EF4444" });
            ent.Components.Add(new ColliderComponent { SizeX = 26.0f, SizeY = 26.0f, ShapeType = "Box2D" });
            ent.Components.Add(new EnemyComponent { EnemyType = "Goomba", Health = 25, MaxHealth = 25, Damage = 15, MoveSpeed = 48.0f, PatrolRange = 64.0f, GoldDrop = 40 });
        }
        else if (itemType.Equals("Coin", StringComparison.OrdinalIgnoreCase))
        {
            ent.Name = "Coin";
            ent.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/coin.png", ColorHex = "#FBBF24" });
            ent.Components.Add(new ColliderComponent { SizeX = 18.0f, SizeY = 18.0f, ShapeType = "Circle2D", IsTrigger = true });
            ent.Components.Add(new GoldPickupComponent { Amount = 25 });
        }
        else if (itemType.Equals("Checkpoint", StringComparison.OrdinalIgnoreCase))
        {
            ent.Name = "Checkpoint";
            ent.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/checkpoint.png", ColorHex = "#22C55E" });
            ent.Components.Add(new ColliderComponent { SizeX = 20.0f, SizeY = 44.0f, ShapeType = "Box2D", IsTrigger = true });
        }
        else if (itemType.Equals("PolygonTarget", StringComparison.OrdinalIgnoreCase) || itemType.Equals("FpsEnemyBot", StringComparison.OrdinalIgnoreCase))
        {
            bool isBot = itemType.Contains("Bot", StringComparison.OrdinalIgnoreCase);
            ent.Name = isBot ? "TacticalBot" : "PolygonTarget";
            ent.Tag = isBot ? "EnemyBot" : "PolygonTarget";
            ent.Transform.PositionY = 0.0f; ent.Transform.PositionZ = worldY * 0.1f; ent.Transform.PositionX = worldX * 0.1f;
            ent.Components.Add(new Mesh3DComponent { PrimitiveType = "Custom", MeshPath = isBot ? "@assets://models/enemy_bot.obj" : "@assets://models/polygon_target.obj", TintColorHex = isBot ? "#EF4444" : "#F59E0B" });
            ent.Components.Add(new Material3DComponent { AlbedoColorHex = isBot ? "#EF4444" : "#F59E0B" });
            ent.Components.Add(new EnemyComponent { EnemyType = ent.Name, Health = isBot ? 100 : 60, MaxHealth = isBot ? 100 : 60, Damage = isBot ? 12 : 0, MoveSpeed = 3.0f, PatrolRange = 4.5f, GoldDrop = 25 });
        }
        else if (itemType is "TacticalHelmet" or "KevlarArmor" or "AmmoCrate")
        {
            ent.Name = itemType;
            ent.Tag = itemType == "TacticalHelmet" ? "PickupHelmet" : (itemType == "KevlarArmor" ? "PickupArmor" : "PickupAmmo");
            string model = itemType == "TacticalHelmet" ? "tactical_helmet.obj" : (itemType == "KevlarArmor" ? "kevlar_armor.obj" : "ammo_crate.obj");
            string color = itemType == "TacticalHelmet" ? "#10B981" : (itemType == "KevlarArmor" ? "#3B82F6" : "#EAB308");
            ent.Transform.PositionY = 0.35f; ent.Transform.PositionZ = worldY * 0.1f; ent.Transform.PositionX = worldX * 0.1f;
            ent.Components.Add(new Mesh3DComponent { PrimitiveType = "Custom", MeshPath = $"@assets://models/{model}", TintColorHex = color });
            ent.Components.Add(new Material3DComponent { AlbedoColorHex = color });
        }
        else if (itemType.Equals("Cube", StringComparison.OrdinalIgnoreCase) ||
                 itemType.Equals("Sphere", StringComparison.OrdinalIgnoreCase) ||
                 itemType.Equals("Plane", StringComparison.OrdinalIgnoreCase) ||
                 itemType.Equals("Cylinder", StringComparison.OrdinalIgnoreCase))
        {
            ent.Name = itemType;
            ent.Components.Add(new Mesh3DComponent { PrimitiveType = itemType, MeshPath = itemType });
            ent.Components.Add(new Material3DComponent());
            ent.Components.Add(new ColliderComponent { ShapeType = "Box3D", SizeX = 1.0f, SizeY = 1.0f });
        }
        else if (itemType.Equals("Player", StringComparison.OrdinalIgnoreCase))
        {
            ent.Name = "Player"; ent.Tag = "Player";
            ent.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/hero.png", ColorHex = "#3B82F6" });
            ent.Components.Add(new RigidbodyComponent { BodyType = "Dynamic", Mass = 1.0f });
            ent.Components.Add(new ColliderComponent { SizeX = 28.0f, SizeY = 32.0f, ShapeType = "Box2D" });
        }
        else if (itemType.EndsWith(".obj", StringComparison.OrdinalIgnoreCase) ||
                 itemType.EndsWith(".gltf", StringComparison.OrdinalIgnoreCase) ||
                 itemType.EndsWith(".glb", StringComparison.OrdinalIgnoreCase) ||
                 itemType.EndsWith(".blend", StringComparison.OrdinalIgnoreCase) ||
                 itemType.EndsWith(".fbx", StringComparison.OrdinalIgnoreCase) ||
                 itemType.Contains("Mesh3D", StringComparison.OrdinalIgnoreCase) ||
                 itemType.Contains("Model", StringComparison.OrdinalIgnoreCase))
        {
            ent.Name = Path.GetFileNameWithoutExtension(itemType);
            string meshAssetPath = itemType;
            if (itemType.EndsWith(".blend", StringComparison.OrdinalIgnoreCase))
            {
                string? convertedPath = BlenderImportService.ConvertBlendToGltf(itemType, Path.GetDirectoryName(itemType) ?? "");
                if (!string.IsNullOrEmpty(convertedPath)) meshAssetPath = convertedPath;
            }
            ent.Components.Add(new Mesh3DComponent { MeshPath = meshAssetPath });
            ent.Components.Add(new Material3DComponent());
            ent.Components.Add(new ColliderComponent { ShapeType = "Box3D", SizeX = 1.0f, SizeY = 1.0f });
        }

        history.Execute(new CreateEntityCommand(scene, ent));
        return ent;
    }

    public static Component? CloneComponent(Component src)
    {
        return src switch
        {
            SpriteRendererComponent s => new SpriteRendererComponent { TexturePath = s.TexturePath, ColorHex = s.ColorHex, SortingOrder = s.SortingOrder },
            ColliderComponent c => new ColliderComponent { SizeX = c.SizeX, SizeY = c.SizeY, ShapeType = c.ShapeType, IsTrigger = c.IsTrigger },
            RigidbodyComponent r => new RigidbodyComponent { BodyType = r.BodyType, Mass = r.Mass, GravityScale = r.GravityScale, UseGravity = r.UseGravity },
            LightComponent l => new LightComponent { LightType = l.LightType, ColorHex = l.ColorHex, Intensity = l.Intensity, Range = l.Range },
            CameraComponent cm => new CameraComponent { Projection = cm.Projection, FovOrSize = cm.FovOrSize, NearPlane = cm.NearPlane, FarPlane = cm.FarPlane },
            AudioSourceComponent a => new AudioSourceComponent { ClipPath = a.ClipPath, Volume = a.Volume, Loop = a.Loop },
            ScriptComponent sc => new ScriptComponent { ScriptFile = sc.ScriptFile },
            DestructibleWallComponent dw => new DestructibleWallComponent { Health = dw.Health, MaxHealth = dw.MaxHealth, IsSecret = dw.IsSecret, PulseSpeed = dw.PulseSpeed, RevealRoomName = dw.RevealRoomName },
            ChestComponent ch => new ChestComponent { ChestType = ch.ChestType, GoldReward = ch.GoldReward, RequiresKey = ch.RequiresKey, ItemReward = ch.ItemReward, IsOpened = ch.IsOpened },
            EnemyComponent en => new EnemyComponent { EnemyType = en.EnemyType, Health = en.Health, MaxHealth = en.MaxHealth, AttackDamage = en.AttackDamage, MoveSpeed = en.MoveSpeed, GoldDrop = en.GoldDrop, AggroRadius = en.AggroRadius, AiState = en.AiState },
            GoldPickupComponent gp => new GoldPickupComponent { Amount = gp.Amount, IsCollected = gp.IsCollected },
            BowComponent bw => new BowComponent { Ammo = bw.Ammo, Damage = bw.Damage, ArrowSpeed = bw.ArrowSpeed, FireRate = bw.FireRate },
            ArmorComponent ar => new ArmorComponent { ArmorType = ar.ArmorType, Defense = ar.Defense, Durability = ar.Durability },
            Mesh3DComponent m => new Mesh3DComponent { MeshPath = m.MeshPath, PrimitiveType = m.PrimitiveType, IsWireframe = m.IsWireframe, CastShadows = m.CastShadows, ReceiveShadows = m.ReceiveShadows, TintColorHex = m.TintColorHex },
            Material3DComponent mat => new Material3DComponent { AlbedoColorHex = mat.AlbedoColorHex, Roughness = mat.Roughness, Metallic = mat.Metallic, NormalMapPath = mat.NormalMapPath, EmissiveColorHex = mat.EmissiveColorHex, EmissiveIntensity = mat.EmissiveIntensity },
            InverseKinematicsComponent ik => new InverseKinematicsComponent { SolverType = ik.SolverType, TargetEntityName = ik.TargetEntityName, TargetPositionX = ik.TargetPositionX, TargetPositionY = ik.TargetPositionY, TargetPositionZ = ik.TargetPositionZ, PoleVectorEntityName = ik.PoleVectorEntityName, PoleVectorX = ik.PoleVectorX, PoleVectorY = ik.PoleVectorY, PoleVectorZ = ik.PoleVectorZ, Weight = ik.Weight, ChainLength = ik.ChainLength, MaxIterations = ik.MaxIterations, Tolerance = ik.Tolerance, EnableGroundAlignment = ik.EnableGroundAlignment, GroundOffset = ik.GroundOffset },
            AnimationComponent an => CloneAnimation(an),
            ParticleComponent pt => new ParticleComponent { EmissionRate = pt.EmissionRate, Lifetime = pt.Lifetime, InitialSpeed = pt.InitialSpeed, GravityModifier = pt.GravityModifier, StartSize = pt.StartSize, EndSize = pt.EndSize, StartColorHex = pt.StartColorHex, EndColorHex = pt.EndColorHex, IsEmitting = pt.IsEmitting, MaxParticles = pt.MaxParticles },
            MaterialComponent m2 => new MaterialComponent { AlbedoColorHex = m2.AlbedoColorHex, AlbedoTexturePath = m2.AlbedoTexturePath, NormalMapPath = m2.NormalMapPath, AoMapPath = m2.AoMapPath, Metallic = m2.Metallic, Roughness = m2.Roughness, EmissiveColorHex = m2.EmissiveColorHex, EmissiveIntensity = m2.EmissiveIntensity, EnableAlphaBlend = m2.EnableAlphaBlend },
            TilemapComponent tm => CloneTilemap(tm),
            NavGridComponent nv => CloneNavGrid(nv),
            CameraFollowComponent cf => new CameraFollowComponent { TargetEntityName = cf.TargetEntityName, SmoothSpeed = cf.SmoothSpeed, OffsetX = cf.OffsetX, OffsetY = cf.OffsetY },
            _ => null
        };
    }

    private static AnimationComponent CloneAnimation(AnimationComponent src)
    {
        var copy = new AnimationComponent { ClipName = src.ClipName, Duration = src.Duration, CurrentTime = src.CurrentTime, PlaybackSpeed = src.PlaybackSpeed, IsPlaying = src.IsPlaying, Loop = src.Loop };
        foreach (var tr in src.Tracks)
        {
            var trCopy = new AnimationTrack { PropertyName = tr.PropertyName };
            foreach (var kf in tr.Keyframes) trCopy.Keyframes.Add(new AnimationKeyframe(kf.Time, kf.Value));
            copy.Tracks.Add(trCopy);
        }
        return copy;
    }

    private static TilemapComponent CloneTilemap(TilemapComponent src)
    {
        var copy = new TilemapComponent { TileAtlasPath = src.TileAtlasPath, GridWidth = src.GridWidth, GridHeight = src.GridHeight, TileSize = src.TileSize };
        foreach (var kv in src.Tiles) copy.Tiles[kv.Key] = kv.Value;
        return copy;
    }

    private static NavGridComponent CloneNavGrid(NavGridComponent src)
    {
        var copy = new NavGridComponent { Width = src.Width, Height = src.Height, CellSize = src.CellSize, TargetX = src.TargetX, TargetY = src.TargetY };
        foreach (var cell in src.BlockedCells) copy.BlockedCells.Add(cell);
        return copy;
    }

    public static Entity CloneEntity(Scene scene, Entity source)
    {
        var clone = scene.CreateEntity(source.Name);
        clone.Id = source.Id;
        clone.Tag = source.Tag;
        clone.Layer = source.Layer;
        clone.IsActive = source.IsActive;
        clone.IsVisible = source.IsVisible;
        clone.IsLocked = source.IsLocked;
        clone.Transform.PositionX = source.Transform.PositionX;
        clone.Transform.PositionY = source.Transform.PositionY;
        clone.Transform.PositionZ = source.Transform.PositionZ;
        clone.Transform.RotationX = source.Transform.RotationX;
        clone.Transform.RotationY = source.Transform.RotationY;
        clone.Transform.RotationZ = source.Transform.RotationZ;
        clone.Transform.ScaleX = source.Transform.ScaleX;
        clone.Transform.ScaleY = source.Transform.ScaleY;
        clone.Transform.ScaleZ = source.Transform.ScaleZ;
        foreach (var comp in source.Components)
        {
            if (comp is TransformComponent) continue;
            var clonedComp = CloneComponent(comp);
            if (clonedComp != null) clone.Components.Add(clonedComp);
        }
        foreach (var child in source.Children)
        {
            var childClone = CloneEntity(scene, child);
            scene.RootEntities.Remove(childClone);
            clone.AddChild(childClone);
        }
        return clone;
    }

    public static Entity DuplicateEntity(Scene scene, Entity source)
    {
        uint nextId = (uint)(scene.RootEntities.Count > 0 ? scene.RootEntities.Max(e => e.Id) + 1 : 1);
        var clone = CloneEntity(scene, source);
        clone.Id = nextId;
        clone.Name = $"{source.Name}_Copy";
        clone.Transform.PositionX += 20.0f;
        clone.Transform.PositionY += 20.0f;
        return clone;
    }

    public static string SaveScene(Scene scene, string workspaceRoot)
    {
        string path = string.IsNullOrEmpty(scene.FilePath) ?
            Path.Combine(workspaceRoot, "data", "scenes", $"{scene.Name}.scene") :
            scene.FilePath;
        Directory.CreateDirectory(Path.GetDirectoryName(path)!);
        SceneSerializer.SaveScene(scene, path);
        return path;
    }

    public static Scene? LoadScene(string path)
    {
        return File.Exists(path) ? SceneSerializer.LoadScene(path) : null;
    }
}
