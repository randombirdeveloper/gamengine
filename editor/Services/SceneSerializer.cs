using System.IO;
using System.Text.Json;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public static class SceneSerializer
{
    private static readonly JsonSerializerOptions JsonOptions = new()
    {
        WriteIndented = false,
        PropertyNameCaseInsensitive = true
    };

    public static void SaveScene(Scene scene, string filePath)
    {
        var dto = SceneDto.FromScene(scene);
        string json = JsonSerializer.Serialize(dto, JsonOptions);
        File.WriteAllText(filePath, json);
        scene.FilePath = filePath;
        scene.IsDirty = false;
    }

    public static Scene LoadScene(string filePath)
    {
        if (!File.Exists(filePath)) return Scene.CreateDefault2D();
        string json = File.ReadAllText(filePath);
        var dto = JsonSerializer.Deserialize<SceneDto>(json, JsonOptions);
        if (dto == null) return Scene.CreateDefault2D();
        var scene = dto.ToScene();
        scene.FilePath = filePath;
        scene.IsDirty = false;
        return scene;
    }
}

public sealed class SceneDto
{
    public string Name { get; set; } = "Scene";
    public string GameModule { get; set; } = "generic";
    public List<EntityDto> Entities { get; set; } = new();

    public static SceneDto FromScene(Scene scene)
    {
        var dto = new SceneDto { Name = scene.Name, GameModule = scene.GameModule };
        foreach (var ent in scene.RootEntities) dto.Entities.Add(EntityDto.FromEntity(ent));
        return dto;
    }

    public Scene ToScene()
    {
        var scene = new Scene { Name = Name, GameModule = string.IsNullOrEmpty(GameModule) ? "generic" : GameModule };
        foreach (var eDto in Entities) scene.RootEntities.Add(eDto.ToEntity());
        return scene;
    }
}

public sealed class EntityDto
{
    public uint Id { get; set; }
    public string Name { get; set; } = "GameObject";
    public string Tag { get; set; } = "Untagged";
    public string Layer { get; set; } = "Default";
    public bool IsActive { get; set; } = true;
    public float PosX { get; set; }
    public float PosY { get; set; }
    public float PosZ { get; set; }
    public float RotX { get; set; }
    public float RotY { get; set; }
    public float RotZ { get; set; }
    public float ScaleX { get; set; } = 1.0f;
    public float ScaleY { get; set; } = 1.0f;
    public float ScaleZ { get; set; } = 1.0f;
    public string? TexturePath { get; set; }
    public string? SpriteColor { get; set; }
    public int SortingOrder { get; set; }
    public string? ColliderShape { get; set; }
    public float ColliderW { get; set; }
    public float ColliderH { get; set; }
    public bool IsTrigger { get; set; }
    public string? RigidbodyType { get; set; }
    public float Mass { get; set; } = 1.0f;
    public float GravityScale { get; set; } = 1.0f;
    public bool UseGravity { get; set; } = true;
    public string? LightType { get; set; }
    public string? LightColor { get; set; }
    public float LightIntensity { get; set; } = 1.0f;
    public float LightRange { get; set; } = 150.0f;
    public string? CameraProj { get; set; }
    public float CameraFov { get; set; } = 5.0f;
    public string? AudioClip { get; set; }
    public float AudioVol { get; set; } = 1.0f;
    public bool AudioLoop { get; set; }
    public string? ScriptPath { get; set; }
    public int? WallHp { get; set; }
    public string? WallSecretRoom { get; set; }
    public string? ChestType { get; set; }
    public int? ChestGold { get; set; }
    public string? ChestItem { get; set; }
    public string? EnemyType { get; set; }
    public int? EnemyHp { get; set; }
    public int? EnemyDamage { get; set; }
    public float? EnemySpeed { get; set; }
    public string? EnemyAiState { get; set; }
    public int? GoldVal { get; set; }
    public int? BowAmmo { get; set; }
    public int? BowDamage { get; set; }
    public float? BowSpeed { get; set; }
    public float? BowFireRate { get; set; }
    public string? ArmorType { get; set; }
    public int? ArmorDefense { get; set; }
    public string? MeshPath { get; set; }
    public string? MeshPrimitive { get; set; }
    public string? MaterialColor { get; set; }
    public float? MaterialRoughness { get; set; }
    public float? MaterialMetallic { get; set; }
    public string? IkType { get; set; }
    public string? IkTarget { get; set; }
    public string? AnimClip { get; set; }
    public float? AnimDuration { get; set; }
    public float? AnimSpeed { get; set; }
    public bool? AnimLoop { get; set; }
    public List<AnimationTrack>? AnimTracks { get; set; }
    public float? ParticleRate { get; set; }
    public float? ParticleLifetime { get; set; }
    public float? ParticleSpeed { get; set; }
    public string? ParticleStartColor { get; set; }
    public string? ParticleEndColor { get; set; }
    public string? Mat2DAlbedo { get; set; }
    public string? Mat2DTexture { get; set; }
    public float? Mat2DRoughness { get; set; }
    public float? Mat2DMetallic { get; set; }
    public string? TileAtlas { get; set; }
    public int? TileGridW { get; set; }
    public int? TileGridH { get; set; }
    public int? TileSize { get; set; }
    public Dictionary<long, int>? TileCells { get; set; }
    public int? NavWidth { get; set; }
    public int? NavHeight { get; set; }
    public float? NavCellSize { get; set; }
    public float? NavTargetX { get; set; }
    public float? NavTargetY { get; set; }
    public List<long>? NavBlocked { get; set; }
    public string? CamFollowTarget { get; set; }
    public float? CamFollowSpeed { get; set; }
    public float? CamFollowOffsetX { get; set; }
    public float? CamFollowOffsetY { get; set; }
    public List<EntityDto>? Children { get; set; }
    [System.Text.Json.Serialization.JsonIgnore]
    public List<object> Components { get; set; } = new();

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
        if (ent.Children.Count > 0) { dto.Children = ent.Children.Select(FromEntity).ToList(); }
        return dto;
    }

    public Entity ToEntity()
    {
        var ent = new Entity(Name) { Id = Id, Tag = Tag, Layer = Layer, IsActive = IsActive };
        ent.Transform.PositionX = PosX; ent.Transform.PositionY = PosY; ent.Transform.PositionZ = PosZ;
        ent.Transform.RotationX = RotX; ent.Transform.RotationY = RotY; ent.Transform.RotationZ = RotZ;
        ent.Transform.ScaleX = ScaleX; ent.Transform.ScaleY = ScaleY; ent.Transform.ScaleZ = ScaleZ;

        if (!string.IsNullOrEmpty(TexturePath) || !string.IsNullOrEmpty(SpriteColor)) ent.Components.Add(new SpriteRendererComponent { TexturePath = TexturePath ?? "@assets://sprites/white.png", ColorHex = SpriteColor ?? "#FFFFFF", SortingOrder = SortingOrder });
        if (!string.IsNullOrEmpty(ColliderShape)) ent.Components.Add(new ColliderComponent { ShapeType = ColliderShape, SizeX = ColliderW, SizeY = ColliderH, IsTrigger = IsTrigger });
        if (!string.IsNullOrEmpty(RigidbodyType)) ent.Components.Add(new RigidbodyComponent { BodyType = RigidbodyType, Mass = Mass, GravityScale = GravityScale, UseGravity = UseGravity });
        if (!string.IsNullOrEmpty(LightType)) ent.Components.Add(new LightComponent { LightType = LightType, ColorHex = LightColor ?? "#FFDD88", Intensity = LightIntensity, Range = LightRange });
        if (!string.IsNullOrEmpty(CameraProj)) ent.Components.Add(new CameraComponent { Projection = CameraProj, FovOrSize = CameraFov });
        if (!string.IsNullOrEmpty(AudioClip)) ent.Components.Add(new AudioSourceComponent { ClipPath = AudioClip, Volume = AudioVol, Loop = AudioLoop });
        if (!string.IsNullOrEmpty(ScriptPath)) ent.Components.Add(new ScriptComponent { ScriptFile = ScriptPath });
        if (WallHp.HasValue) ent.Components.Add(new DestructibleWallComponent { Health = WallHp.Value, RevealRoomName = WallSecretRoom ?? "Secret Vault" });
        if (!string.IsNullOrEmpty(ChestType)) ent.Components.Add(new ChestComponent { ChestType = ChestType, GoldReward = ChestGold ?? 100, ItemReward = ChestItem ?? "Health Potion" });
        if (!string.IsNullOrEmpty(EnemyType)) ent.Components.Add(new EnemyComponent { EnemyType = EnemyType, Health = EnemyHp ?? 45, MaxHealth = Math.Max(45, EnemyHp ?? 45), AttackDamage = EnemyDamage ?? 12, MoveSpeed = EnemySpeed ?? 80.0f, AiState = EnemyAiState ?? "Idle" });
        if (GoldVal.HasValue) ent.Components.Add(new GoldPickupComponent { Amount = GoldVal.Value });
        if (BowAmmo.HasValue) ent.Components.Add(new BowComponent { Ammo = BowAmmo.Value, Damage = BowDamage ?? 20, ArrowSpeed = BowSpeed ?? 450.0f, FireRate = BowFireRate ?? 0.25f });
        if (!string.IsNullOrEmpty(ArmorType)) ent.Components.Add(new ArmorComponent { ArmorType = ArmorType, Defense = ArmorDefense ?? 22 });
        if (!string.IsNullOrEmpty(MeshPath) || !string.IsNullOrEmpty(MeshPrimitive)) ent.Components.Add(new Mesh3DComponent { MeshPath = MeshPath ?? "", PrimitiveType = MeshPrimitive ?? "Cube" });
        if (!string.IsNullOrEmpty(MaterialColor)) ent.Components.Add(new Material3DComponent { AlbedoColorHex = MaterialColor, Roughness = MaterialRoughness ?? 0.5f, Metallic = MaterialMetallic ?? 0.0f });
        if (!string.IsNullOrEmpty(IkType)) ent.Components.Add(new InverseKinematicsComponent { SolverType = IkType, TargetEntityName = IkTarget ?? "IK_Target" });
        if (!string.IsNullOrEmpty(AnimClip))
        {
            var anim = new AnimationComponent { ClipName = AnimClip, Duration = AnimDuration ?? 1.0f, PlaybackSpeed = AnimSpeed ?? 1.0f, Loop = AnimLoop ?? true };
            if (AnimTracks != null) { anim.Tracks.Clear(); foreach (var tr in AnimTracks) anim.Tracks.Add(tr); }
            ent.Components.Add(anim);
        }
        if (ParticleRate.HasValue) ent.Components.Add(new ParticleComponent { EmissionRate = ParticleRate.Value, Lifetime = ParticleLifetime ?? 1.5f, InitialSpeed = ParticleSpeed ?? 60.0f, StartColorHex = ParticleStartColor ?? "#FF8C00", EndColorHex = ParticleEndColor ?? "#DC2626" });
        if (!string.IsNullOrEmpty(Mat2DAlbedo)) ent.Components.Add(new MaterialComponent { AlbedoColorHex = Mat2DAlbedo, AlbedoTexturePath = Mat2DTexture ?? "", Roughness = Mat2DRoughness ?? 0.5f, Metallic = Mat2DMetallic ?? 0.0f });
        if (!string.IsNullOrEmpty(TileAtlas) || TileGridW.HasValue || (TileCells != null && TileCells.Count > 0))
        {
            var tm = new TilemapComponent { TileAtlasPath = TileAtlas ?? "@assets://textures/tileset_dungeon.png", GridWidth = TileGridW ?? 32, GridHeight = TileGridH ?? 32, TileSize = TileSize ?? 16 };
            if (TileCells != null) { foreach (var kv in TileCells) tm.Tiles[kv.Key] = kv.Value; }
            ent.Components.Add(tm);
        }
        if (NavWidth.HasValue)
        {
            var nv = new NavGridComponent { Width = NavWidth.Value, Height = NavHeight ?? 32, CellSize = NavCellSize ?? 32.0f, TargetX = NavTargetX ?? 200.0f, TargetY = NavTargetY ?? 100.0f };
            if (NavBlocked != null) { foreach (var b in NavBlocked) nv.BlockedCells.Add(b); }
            ent.Components.Add(nv);
        }
        if (!string.IsNullOrEmpty(CamFollowTarget)) ent.Components.Add(new CameraFollowComponent { TargetEntityName = CamFollowTarget, SmoothSpeed = CamFollowSpeed ?? 5.0f, OffsetX = CamFollowOffsetX ?? 0.0f, OffsetY = CamFollowOffsetY ?? 50.0f });
        if (Children != null) { foreach (var childDto in Children) ent.AddChild(childDto.ToEntity()); }
        return ent;
    }
}
