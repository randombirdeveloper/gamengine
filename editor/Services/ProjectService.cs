using System.IO;
using System.Text.Json;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public static class ProjectService
{
    public static ProjectManifest CreateProject(string parentDir, string projectName, string templateType, out string fullProjectPath)
    {
        fullProjectPath = Path.Combine(parentDir, projectName);
        Directory.CreateDirectory(fullProjectPath);
        Directory.CreateDirectory(Path.Combine(fullProjectPath, "data", "scenes"));
        Directory.CreateDirectory(Path.Combine(fullProjectPath, "data", "assets"));
        Directory.CreateDirectory(Path.Combine(fullProjectPath, "data", "assets", "textures"));
        Directory.CreateDirectory(Path.Combine(fullProjectPath, "data", "assets", "models"));
        Directory.CreateDirectory(Path.Combine(fullProjectPath, "data", "assets", "meshes"));
        Directory.CreateDirectory(Path.Combine(fullProjectPath, "data", "assets", "audio"));
        Directory.CreateDirectory(Path.Combine(fullProjectPath, "data", "assets", "atlases"));
        Directory.CreateDirectory(Path.Combine(fullProjectPath, "data", "assets", "fonts"));
        Directory.CreateDirectory(Path.Combine(fullProjectPath, "data", "shaders"));
        Directory.CreateDirectory(Path.Combine(fullProjectPath, "data", "scripts"));
        Directory.CreateDirectory(Path.Combine(fullProjectPath, "data", "configs"));
        Directory.CreateDirectory(Path.Combine(fullProjectPath, "data", "locales"));

        var manifest = new ProjectManifest
        {
            ProjectName = projectName,
            EngineVersion = "2.0.0",
            TargetFps = 60,
            WindowWidth = 1280,
            WindowHeight = 720,
            StartScene = "@scenes://main.scene",
            Is3DMode = (templateType == "3D Sandbox")
        };

        string manifestJson = JsonSerializer.Serialize(manifest, new JsonSerializerOptions { WriteIndented = true });
        File.WriteAllText(Path.Combine(fullProjectPath, "project.manifest"), manifestJson);

        Scene initialScene = templateType switch
        {
            "3D Sandbox" => SceneTemplateService.Create3DSandboxScene(),
            "2D Platformer" => SceneTemplateService.Create2DPlatformerScene(),
            "Top-Down Dungeon" => SceneTemplateService.CreateDungeonScene(),
            _ => SceneTemplateService.CreateEmptyScene()
        };
        initialScene.Name = "main";
        string scenePath = Path.Combine(fullProjectPath, "data", "scenes", "main.scene");
        SceneSerializer.SaveScene(initialScene, scenePath);

        return manifest;
    }

    public static ProjectManifest? LoadProject(string manifestPath)
    {
        if (!File.Exists(manifestPath)) return null;
        try
        {
            string json = File.ReadAllText(manifestPath);
            return JsonSerializer.Deserialize<ProjectManifest>(json);
        }
        catch
        {
            return null;
        }
    }
}
