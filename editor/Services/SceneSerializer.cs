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
    public uint SchemaVersion { get; set; } = 3;
    public string Name { get; set; } = "Scene";
    public string GameModule { get; set; } = "generic";
    public List<EntityDto> Entities { get; set; } = new();

    public static SceneDto FromScene(Scene scene)
    {
        var dto = new SceneDto { SchemaVersion = 3, Name = scene.Name, GameModule = scene.GameModule };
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
    public uint? ParentId { get; set; }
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
    public uint? InteractPersistentId { get; set; }
    public string? InteractRole { get; set; }
    public string? InteractProfile { get; set; }
    public string? InteractAsset { get; set; }
    public string? InteractSocket { get; set; }
    public string? InteractSecondarySocket { get; set; }
    public uint? InteractRoom { get; set; }
    public float? InteractReach { get; set; }
    public float? InteractBoundsX { get; set; }
    public float? InteractBoundsY { get; set; }
    public float? InteractBoundsZ { get; set; }
    public bool? InteractEnabled { get; set; }
    public uint? HingeDoorIndex { get; set; }
    public float? HingeOffsetX { get; set; }
    public float? HingeClosedAngle { get; set; }
    public float? HingeOpenAngle { get; set; }
    public float? HingeCurrentAngle { get; set; }
    public int? HingeDirection { get; set; }
    public bool? HingeLocked { get; set; }
    public bool? HingeOpen { get; set; }
    public float? GurneyLyingY { get; set; }
    public float? GurneyExitPrimaryX { get; set; }
    public float? GurneyExitSecondaryX { get; set; }
    public float? GurneyMaxYaw { get; set; }
    public float? GurneyMaxPitch { get; set; }
    public bool? GurneyOccupied { get; set; }
    public List<EntityDto>? Children { get; set; }
    [System.Text.Json.Serialization.JsonIgnore]
    public List<object> Components { get; set; } = new();

    public static EntityDto FromEntity(Entity ent) => EntityDtoConverter.FromEntity(ent);
    public Entity ToEntity() => EntityDtoConverter.ToEntity(this);
}
