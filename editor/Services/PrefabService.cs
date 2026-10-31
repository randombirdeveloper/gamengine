using System.IO;
using System.Text.Json;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public static class PrefabService
{
    private static readonly JsonSerializerOptions JsonOpts = new()
    {
        WriteIndented = false,
        PropertyNameCaseInsensitive = true
    };

    public static string SaveEntityAsPrefab(Entity entity, string folderPath)
    {
        if (!Directory.Exists(folderPath))
        {
            Directory.CreateDirectory(folderPath);
        }

        string safeName = string.Join("_", entity.Name.Split(Path.GetInvalidFileNameChars()));
        string filePath = Path.Combine(folderPath, $"{safeName}.prefab");

        var dto = EntityDto.FromEntity(entity);
        string json = JsonSerializer.Serialize(dto, JsonOpts);
        File.WriteAllText(filePath, json);

        return filePath;
    }

    public static Entity? InstantiatePrefab(string filePath, Scene targetScene, float posX = 0.0f, float posY = 0.0f, HistoryService? history = null)
    {
        if (!File.Exists(filePath))
        {
            return null;
        }

        string json = File.ReadAllText(filePath);
        var dto = JsonSerializer.Deserialize<EntityDto>(json, JsonOpts);
        if (dto == null)
        {
            return null;
        }

        var instance = dto.ToEntity();
        instance.Id = (uint)Random.Shared.Next(10000, 99999);
        instance.Name = $"{dto.Name}_Instance";
        instance.Transform.PositionX = posX;
        instance.Transform.PositionY = posY;

        if (history != null)
        {
            history.Execute(new CreateEntityCommand(targetScene, instance));
        }
        else
        {
            targetScene.RootEntities.Add(instance);
        }

        targetScene.IsDirty = true;
        return instance;
    }

    public static IReadOnlyList<string> GetAvailablePrefabs(string projectRoot)
    {
        var results = new List<string>();
        foreach (string sub in new[] { Path.Combine("data", "assets", "prefabs"), Path.Combine("data", "prefabs") })
        {
            string dir = Path.Combine(projectRoot, sub);
            if (Directory.Exists(dir))
                results.AddRange(Directory.GetFiles(dir, "*.prefab", SearchOption.AllDirectories));
        }
        return results;
    }
}
