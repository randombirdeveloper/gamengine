using System.IO;
using System.Text.Json;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public static class SceneSerializer
{
    private static readonly JsonSerializerOptions JsonOptions = new()
    {
        WriteIndented = true,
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
        if (!File.Exists(filePath))
        {
            return Scene.CreateDefault2D();
        }

        string json = File.ReadAllText(filePath);
        var dto = JsonSerializer.Deserialize<SceneDto>(json, JsonOptions);
        if (dto == null)
        {
            return Scene.CreateDefault2D();
        }

        var scene = dto.ToScene();
        scene.FilePath = filePath;
        scene.IsDirty = false;
        return scene;
    }
}

public sealed class SceneDto
{
    public string Name { get; set; } = "Scene";
    public List<EntityDto> Entities { get; set; } = new();

    public static SceneDto FromScene(Scene scene)
    {
        var dto = new SceneDto { Name = scene.Name };
        foreach (var ent in scene.RootEntities)
        {
            dto.Entities.Add(EntityDto.FromEntity(ent));
        }
        return dto;
    }

    public Scene ToScene()
    {
        var scene = new Scene { Name = Name };
        foreach (var eDto in Entities)
        {
            scene.RootEntities.Add(eDto.ToEntity());
        }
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
    public float RotZ { get; set; }
    public float ScaleX { get; set; } = 1.0f;
    public float ScaleY { get; set; } = 1.0f;
    public string? TexturePath { get; set; }
    public string? ColliderShape { get; set; }
    public float ColliderW { get; set; }
    public float ColliderH { get; set; }
    public string? RigidbodyType { get; set; }
    public string? LightType { get; set; }
    public string? ScriptPath { get; set; }

    public static EntityDto FromEntity(Entity ent)
    {
        var dto = new EntityDto
        {
            Id = ent.Id,
            Name = ent.Name,
            Tag = ent.Tag,
            Layer = ent.Layer,
            IsActive = ent.IsActive,
            PosX = ent.Transform.PositionX,
            PosY = ent.Transform.PositionY,
            PosZ = ent.Transform.PositionZ,
            RotZ = ent.Transform.RotationZ,
            ScaleX = ent.Transform.ScaleX,
            ScaleY = ent.Transform.ScaleY
        };

        var sprite = ent.GetComponent<SpriteRendererComponent>();
        if (sprite != null) { dto.TexturePath = sprite.TexturePath; }

        var col = ent.GetComponent<ColliderComponent>();
        if (col != null)
        {
            dto.ColliderShape = col.ShapeType;
            dto.ColliderW = col.SizeX;
            dto.ColliderH = col.SizeY;
        }

        var rb = ent.GetComponent<RigidbodyComponent>();
        if (rb != null) { dto.RigidbodyType = rb.BodyType; }

        var light = ent.GetComponent<LightComponent>();
        if (light != null) { dto.LightType = light.LightType; }

        var script = ent.GetComponent<ScriptComponent>();
        if (script != null) { dto.ScriptPath = script.ScriptFile; }

        return dto;
    }

    public Entity ToEntity()
    {
        var ent = new Entity(Name)
        {
            Id = Id,
            Tag = Tag,
            Layer = Layer,
            IsActive = IsActive
        };
        ent.Transform.PositionX = PosX;
        ent.Transform.PositionY = PosY;
        ent.Transform.PositionZ = PosZ;
        ent.Transform.RotationZ = RotZ;
        ent.Transform.ScaleX = ScaleX;
        ent.Transform.ScaleY = ScaleY;

        if (!string.IsNullOrEmpty(TexturePath))
        {
            ent.Components.Add(new SpriteRendererComponent { TexturePath = TexturePath });
        }
        if (!string.IsNullOrEmpty(ColliderShape))
        {
            ent.Components.Add(new ColliderComponent { ShapeType = ColliderShape, SizeX = ColliderW, SizeY = ColliderH });
        }
        if (!string.IsNullOrEmpty(RigidbodyType))
        {
            ent.Components.Add(new RigidbodyComponent { BodyType = RigidbodyType });
        }
        if (!string.IsNullOrEmpty(LightType))
        {
            ent.Components.Add(new LightComponent { LightType = LightType });
        }
        if (!string.IsNullOrEmpty(ScriptPath))
        {
            ent.Components.Add(new ScriptComponent { ScriptFile = ScriptPath });
        }

        return ent;
    }
}
