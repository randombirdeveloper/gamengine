using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public static class EntityDtoConverter
{
    public static EntityDto FromEntity(Entity ent)
    {
        var dto = new EntityDto
        {
            Id = ent.Id, Name = ent.Name, Tag = ent.Tag, Layer = ent.Layer, IsActive = ent.IsActive,
            PosX = ent.Transform.PositionX, PosY = ent.Transform.PositionY, PosZ = ent.Transform.PositionZ,
            RotX = ent.Transform.RotationX, RotY = ent.Transform.RotationY, RotZ = ent.Transform.RotationZ,
            ScaleX = ent.Transform.ScaleX, ScaleY = ent.Transform.ScaleY, ScaleZ = ent.Transform.ScaleZ,
            Components = ent.Components.Select(c => (object)c).ToList()
        };

        if (ent.GetComponent<SpriteRendererComponent>() is SpriteRendererComponent s) { dto.TexturePath = s.TexturePath; dto.SpriteColor = s.ColorHex; dto.SortingOrder = s.SortingOrder; }
        if (ent.GetComponent<ColliderComponent>() is ColliderComponent c) { dto.ColliderShape = c.ShapeType; dto.ColliderW = c.SizeX; dto.ColliderH = c.SizeY; dto.IsTrigger = c.IsTrigger; }
        if (ent.GetComponent<RigidbodyComponent>() is RigidbodyComponent r) { dto.RigidbodyType = r.BodyType; dto.Mass = r.Mass; dto.GravityScale = r.GravityScale; dto.UseGravity = r.UseGravity; }
        if (ent.GetComponent<LightComponent>() is LightComponent l) { dto.LightType = l.LightType; dto.LightColor = l.ColorHex; dto.LightIntensity = l.Intensity; dto.LightRange = l.Range; }
        if (ent.GetComponent<CameraComponent>() is CameraComponent cam) { dto.CameraProj = cam.Projection; dto.CameraFov = cam.FovOrSize; }
        if (ent.GetComponent<AudioSourceComponent>() is AudioSourceComponent a) { dto.AudioClip = a.ClipPath; dto.AudioVol = a.Volume; dto.AudioLoop = a.Loop; }
        if (ent.GetComponent<ScriptComponent>() is ScriptComponent sc) { dto.ScriptPath = sc.ScriptFile; }
        if (ent.GetComponent<DestructibleWallComponent>() is DestructibleWallComponent w) { dto.WallHp = w.Health; dto.WallSecretRoom = w.RevealRoomName; }
        if (ent.GetComponent<ChestComponent>() is ChestComponent ch) { dto.ChestType = ch.ChestType; dto.ChestGold = ch.GoldReward; dto.ChestItem = ch.ItemReward; }
        if (ent.GetComponent<EnemyComponent>() is EnemyComponent en) { dto.EnemyType = en.EnemyType; dto.EnemyHp = en.Health; dto.EnemyDamage = en.AttackDamage; dto.EnemySpeed = en.MoveSpeed; dto.EnemyAiState = en.AiState; }
        if (ent.GetComponent<GoldPickupComponent>() is GoldPickupComponent gp) { dto.GoldVal = gp.Amount; }
        if (ent.GetComponent<BowComponent>() is BowComponent bw) { dto.BowAmmo = bw.Ammo; dto.BowDamage = bw.Damage; dto.BowSpeed = bw.ArrowSpeed; dto.BowFireRate = bw.FireRate; }
        if (ent.GetComponent<ArmorComponent>() is ArmorComponent ar) { dto.ArmorType = ar.ArmorType; dto.ArmorDefense = ar.Defense; }
        if (ent.GetComponent<Mesh3DComponent>() is Mesh3DComponent m) { dto.MeshPath = m.MeshPath; dto.MeshPrimitive = m.PrimitiveType; }
        if (ent.GetComponent<Material3DComponent>() is Material3DComponent mat) { dto.MaterialColor = mat.AlbedoColorHex; dto.MaterialRoughness = mat.Roughness; dto.MaterialMetallic = mat.Metallic; }
        if (ent.GetComponent<InverseKinematicsComponent>() is InverseKinematicsComponent ik) { dto.IkType = ik.SolverType; dto.IkTarget = ik.TargetEntityName; }
        if (ent.GetComponent<AnimationComponent>() is AnimationComponent an) { dto.AnimClip = an.ClipName; dto.AnimDuration = an.Duration; dto.AnimSpeed = an.PlaybackSpeed; dto.AnimLoop = an.Loop; dto.AnimTracks = an.Tracks.ToList(); }
        if (ent.GetComponent<ParticleComponent>() is ParticleComponent pt) { dto.ParticleRate = pt.EmissionRate; dto.ParticleLifetime = pt.Lifetime; dto.ParticleSpeed = pt.InitialSpeed; dto.ParticleStartColor = pt.StartColorHex; dto.ParticleEndColor = pt.EndColorHex; }
        if (ent.GetComponent<MaterialComponent>() is MaterialComponent m2) { dto.Mat2DAlbedo = m2.AlbedoColorHex; dto.Mat2DTexture = m2.AlbedoTexturePath; dto.Mat2DRoughness = m2.Roughness; dto.Mat2DMetallic = m2.Metallic; }
        if (ent.GetComponent<TilemapComponent>() is TilemapComponent tm) { dto.TileAtlas = tm.TileAtlasPath; dto.TileGridW = tm.GridWidth; dto.TileGridH = tm.GridHeight; dto.TileSize = tm.TileSize; dto.TileCells = new Dictionary<long, int>(tm.Tiles); }
        if (ent.GetComponent<NavGridComponent>() is NavGridComponent nv) { dto.NavWidth = nv.Width; dto.NavHeight = nv.Height; dto.NavCellSize = nv.CellSize; dto.NavTargetX = nv.TargetX; dto.NavTargetY = nv.TargetY; dto.NavBlocked = nv.BlockedCells.ToList(); }
        if (ent.GetComponent<CameraFollowComponent>() is CameraFollowComponent cf) { dto.CamFollowTarget = cf.TargetEntityName; dto.CamFollowSpeed = cf.SmoothSpeed; dto.CamFollowOffsetX = cf.OffsetX; dto.CamFollowOffsetY = cf.OffsetY; }
        if (ent.GetComponent<InteractableComponent>() is InteractableComponent ic) { dto.InteractPersistentId = ic.PersistentId; dto.InteractRole = ic.Role; dto.InteractProfile = ic.ProfileId; dto.InteractAsset = ic.AssetId; dto.InteractSocket = ic.PrimarySocketId; dto.InteractSecondarySocket = ic.SecondarySocketId; dto.InteractRoom = ic.RoomIndex; dto.InteractReach = ic.ReachDistance; dto.InteractBoundsX = ic.LocalBoundsX; dto.InteractBoundsY = ic.LocalBoundsY; dto.InteractBoundsZ = ic.LocalBoundsZ; dto.InteractEnabled = ic.IsEnabled; }
        if (ent.GetComponent<HingeComponent>() is HingeComponent hc) { dto.HingeDoorIndex = hc.DoorIndex; dto.HingeOffsetX = hc.HingeOffsetX; dto.HingeClosedAngle = hc.ClosedAngleDeg; dto.HingeOpenAngle = hc.OpenAngleDeg; dto.HingeCurrentAngle = hc.CurrentAngleDeg; dto.HingeDirection = hc.OpenDirection; dto.HingeLocked = hc.IsLocked; dto.HingeOpen = hc.IsOpen; }
        if (ent.GetComponent<GurneyComponent>() is GurneyComponent gc) { dto.GurneyLyingY = gc.LyingOffsetY; dto.GurneyExitPrimaryX = gc.ExitPrimaryX; dto.GurneyExitSecondaryX = gc.ExitSecondaryX; dto.GurneyMaxYaw = gc.MaxYawDeltaDeg; dto.GurneyMaxPitch = gc.MaxPitchDeltaDeg; dto.GurneyOccupied = gc.IsOccupied; }
        if (ent.Children.Count > 0) { dto.Children = ent.Children.Select(FromEntity).ToList(); }
        return dto;
    }

    public static Entity ToEntity(EntityDto dto)
    {
        var ent = new Entity(dto.Name) { Id = dto.Id, Tag = dto.Tag, Layer = dto.Layer, IsActive = dto.IsActive };
        ent.Transform.PositionX = dto.PosX; ent.Transform.PositionY = dto.PosY; ent.Transform.PositionZ = dto.PosZ;
        ent.Transform.RotationX = dto.RotX; ent.Transform.RotationY = dto.RotY; ent.Transform.RotationZ = dto.RotZ;
        ent.Transform.ScaleX = dto.ScaleX; ent.Transform.ScaleY = dto.ScaleY; ent.Transform.ScaleZ = dto.ScaleZ;

        if (!string.IsNullOrEmpty(dto.TexturePath) || !string.IsNullOrEmpty(dto.SpriteColor)) ent.Components.Add(new SpriteRendererComponent { TexturePath = dto.TexturePath ?? "@assets://sprites/white.png", ColorHex = dto.SpriteColor ?? "#FFFFFF", SortingOrder = dto.SortingOrder });
        if (!string.IsNullOrEmpty(dto.ColliderShape)) ent.Components.Add(new ColliderComponent { ShapeType = dto.ColliderShape, SizeX = dto.ColliderW, SizeY = dto.ColliderH, IsTrigger = dto.IsTrigger });
        if (!string.IsNullOrEmpty(dto.RigidbodyType)) ent.Components.Add(new RigidbodyComponent { BodyType = dto.RigidbodyType, Mass = dto.Mass, GravityScale = dto.GravityScale, UseGravity = dto.UseGravity });
        if (!string.IsNullOrEmpty(dto.LightType)) ent.Components.Add(new LightComponent { LightType = dto.LightType, ColorHex = dto.LightColor ?? "#FFDD88", Intensity = dto.LightIntensity, Range = dto.LightRange });
        if (!string.IsNullOrEmpty(dto.CameraProj)) ent.Components.Add(new CameraComponent { Projection = dto.CameraProj, FovOrSize = dto.CameraFov });
        if (!string.IsNullOrEmpty(dto.AudioClip)) ent.Components.Add(new AudioSourceComponent { ClipPath = dto.AudioClip, Volume = dto.AudioVol, Loop = dto.AudioLoop });
        if (!string.IsNullOrEmpty(dto.ScriptPath)) ent.Components.Add(new ScriptComponent { ScriptFile = dto.ScriptPath });
        if (dto.WallHp.HasValue) ent.Components.Add(new DestructibleWallComponent { Health = dto.WallHp.Value, RevealRoomName = dto.WallSecretRoom ?? "Secret Vault" });
        if (!string.IsNullOrEmpty(dto.ChestType)) ent.Components.Add(new ChestComponent { ChestType = dto.ChestType, GoldReward = dto.ChestGold ?? 100, ItemReward = dto.ChestItem ?? "Health Potion" });
        if (!string.IsNullOrEmpty(dto.EnemyType)) ent.Components.Add(new EnemyComponent { EnemyType = dto.EnemyType, Health = dto.EnemyHp ?? 45, MaxHealth = Math.Max(45, dto.EnemyHp ?? 45), AttackDamage = dto.EnemyDamage ?? 12, MoveSpeed = dto.EnemySpeed ?? 80.0f, AiState = dto.EnemyAiState ?? "Idle" });
        if (dto.GoldVal.HasValue) ent.Components.Add(new GoldPickupComponent { Amount = dto.GoldVal.Value });
        if (dto.BowAmmo.HasValue) ent.Components.Add(new BowComponent { Ammo = dto.BowAmmo.Value, Damage = dto.BowDamage ?? 20, ArrowSpeed = dto.BowSpeed ?? 450.0f, FireRate = dto.BowFireRate ?? 0.25f });
        if (!string.IsNullOrEmpty(dto.ArmorType)) ent.Components.Add(new ArmorComponent { ArmorType = dto.ArmorType, Defense = dto.ArmorDefense ?? 22 });
        if (!string.IsNullOrEmpty(dto.MeshPath) || !string.IsNullOrEmpty(dto.MeshPrimitive)) ent.Components.Add(new Mesh3DComponent { MeshPath = dto.MeshPath ?? "", PrimitiveType = dto.MeshPrimitive ?? "Cube" });
        if (!string.IsNullOrEmpty(dto.MaterialColor)) ent.Components.Add(new Material3DComponent { AlbedoColorHex = dto.MaterialColor, Roughness = dto.MaterialRoughness ?? 0.5f, Metallic = dto.MaterialMetallic ?? 0.0f });
        if (!string.IsNullOrEmpty(dto.IkType)) ent.Components.Add(new InverseKinematicsComponent { SolverType = dto.IkType, TargetEntityName = dto.IkTarget ?? "IK_Target" });
        if (!string.IsNullOrEmpty(dto.AnimClip))
        {
            var anim = new AnimationComponent { ClipName = dto.AnimClip, Duration = dto.AnimDuration ?? 1.0f, PlaybackSpeed = dto.AnimSpeed ?? 1.0f, Loop = dto.AnimLoop ?? true };
            if (dto.AnimTracks != null) { anim.Tracks.Clear(); foreach (var tr in dto.AnimTracks) anim.Tracks.Add(tr); }
            ent.Components.Add(anim);
        }
        if (dto.ParticleRate.HasValue) ent.Components.Add(new ParticleComponent { EmissionRate = dto.ParticleRate.Value, Lifetime = dto.ParticleLifetime ?? 1.5f, InitialSpeed = dto.ParticleSpeed ?? 60.0f, StartColorHex = dto.ParticleStartColor ?? "#FF8C00", EndColorHex = dto.ParticleEndColor ?? "#DC2626" });
        if (!string.IsNullOrEmpty(dto.Mat2DAlbedo)) ent.Components.Add(new MaterialComponent { AlbedoColorHex = dto.Mat2DAlbedo, AlbedoTexturePath = dto.Mat2DTexture ?? "", Roughness = dto.Mat2DRoughness ?? 0.5f, Metallic = dto.Mat2DMetallic ?? 0.0f });
        if (!string.IsNullOrEmpty(dto.TileAtlas) || dto.TileGridW.HasValue || (dto.TileCells != null && dto.TileCells.Count > 0))
        {
            var tm = new TilemapComponent { TileAtlasPath = dto.TileAtlas ?? "@assets://textures/tileset_dungeon.png", GridWidth = dto.TileGridW ?? 32, GridHeight = dto.TileGridH ?? 32, TileSize = dto.TileSize ?? 16 };
            if (dto.TileCells != null) { foreach (var kv in dto.TileCells) tm.Tiles[kv.Key] = kv.Value; }
            ent.Components.Add(tm);
        }
        if (dto.NavWidth.HasValue)
        {
            var nv = new NavGridComponent { Width = dto.NavWidth.Value, Height = dto.NavHeight ?? 32, CellSize = dto.NavCellSize ?? 32.0f, TargetX = dto.NavTargetX ?? 200.0f, TargetY = dto.NavTargetY ?? 100.0f };
            if (dto.NavBlocked != null) { foreach (var b in dto.NavBlocked) nv.BlockedCells.Add(b); }
            ent.Components.Add(nv);
        }
        if (!string.IsNullOrEmpty(dto.CamFollowTarget)) ent.Components.Add(new CameraFollowComponent { TargetEntityName = dto.CamFollowTarget, SmoothSpeed = dto.CamFollowSpeed ?? 5.0f, OffsetX = dto.CamFollowOffsetX ?? 0.0f, OffsetY = dto.CamFollowOffsetY ?? 50.0f });
        if (!string.IsNullOrEmpty(dto.InteractRole)) ent.Components.Add(new InteractableComponent { PersistentId = dto.InteractPersistentId ?? 0u, Role = dto.InteractRole, ProfileId = dto.InteractProfile ?? "HospitalDoor", AssetId = dto.InteractAsset ?? "", PrimarySocketId = dto.InteractSocket ?? "", SecondarySocketId = dto.InteractSecondarySocket ?? "", RoomIndex = dto.InteractRoom ?? 0u, ReachDistance = dto.InteractReach ?? 2.5f, LocalBoundsX = dto.InteractBoundsX ?? 1.0f, LocalBoundsY = dto.InteractBoundsY ?? 1.0f, LocalBoundsZ = dto.InteractBoundsZ ?? 1.0f, IsEnabled = dto.InteractEnabled ?? true });
        if (dto.HingeDoorIndex.HasValue || dto.HingeOpenAngle.HasValue) ent.Components.Add(new HingeComponent { DoorIndex = dto.HingeDoorIndex ?? 0u, HingeOffsetX = dto.HingeOffsetX ?? -0.75f, ClosedAngleDeg = dto.HingeClosedAngle ?? 0.0f, OpenAngleDeg = dto.HingeOpenAngle ?? 90.0f, CurrentAngleDeg = dto.HingeCurrentAngle ?? 0.0f, OpenDirection = dto.HingeDirection ?? 1, IsLocked = dto.HingeLocked ?? false, IsOpen = dto.HingeOpen ?? false });
        if (dto.GurneyLyingY.HasValue || dto.GurneyExitPrimaryX.HasValue) ent.Components.Add(new GurneyComponent { LyingOffsetY = dto.GurneyLyingY ?? 1.05f, ExitPrimaryX = dto.GurneyExitPrimaryX ?? -1.2f, ExitSecondaryX = dto.GurneyExitSecondaryX ?? 1.2f, MaxYawDeltaDeg = dto.GurneyMaxYaw ?? 70.0f, MaxPitchDeltaDeg = dto.GurneyMaxPitch ?? 45.0f, IsOccupied = dto.GurneyOccupied ?? false });
        if (dto.Children != null) { foreach (var childDto in dto.Children) ent.AddChild(ToEntity(childDto)); }
        return ent;
    }
}
