using System.IO;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public sealed class SceneOperationService
{
    public static Entity SpawnFromDrop(Scene scene, string itemType, float worldX, float worldY, HistoryService history)
    {
        var ent = scene.CreateEntity(itemType);
        ent.Transform.PositionX = worldX;
        ent.Transform.PositionY = worldY;

        if (itemType.Contains("Sprite") || itemType.EndsWith(".png"))
        {
            ent.Components.Add(new SpriteRendererComponent { TexturePath = itemType.EndsWith(".png") ? itemType : "@assets://textures/hero.png" });
            ent.Components.Add(new ColliderComponent { SizeX = 32.0f, SizeY = 32.0f });
        }
        else if (itemType.Contains("Light"))
        {
            ent.Components.Add(new LightComponent { LightType = "Point" });
        }
        else if (itemType.Contains("Camera"))
        {
            ent.Components.Add(new CameraComponent());
        }
        else if (itemType.Contains("Physics") || itemType.Contains("Body"))
        {
            ent.Components.Add(new RigidbodyComponent());
            ent.Components.Add(new ColliderComponent());
        }

        history.Execute(new CreateEntityCommand(scene, ent));
        return ent;
    }

    public static Entity DuplicateEntity(Scene scene, Entity source)
    {
        var clone = scene.CreateEntity($"{source.Name}_Copy");
        clone.Transform.PositionX = source.Transform.PositionX + 20.0f;
        clone.Transform.PositionY = source.Transform.PositionY + 20.0f;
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
