using System.IO;
using System.Text.Json;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public static class ProjectService
{
    private static readonly JsonSerializerOptions JsonOpts = new() { WriteIndented = true };

    public static ProjectManifest CreateProject(
        string parentDir,
        string projectName,
        string templateType,
        out string fullProjectPath,
        string author = "Studio Developer",
        uint windowWidth = 1280,
        uint windowHeight = 720,
        uint targetFps = 60,
        string defaultLocale = "tr-TR")
    {
        fullProjectPath = Path.Combine(parentDir, projectName);
        string[] subDirs =
        [
            "data/scenes", "data/assets", "data/assets/textures", "data/assets/models",
            "data/assets/meshes", "data/assets/audio", "data/assets/atlases", "data/assets/fonts",
            "data/shaders", "data/scripts", "data/configs", "data/locales", "data/prefabs", "user"
        ];
        foreach (string sub in subDirs)
            Directory.CreateDirectory(Path.Combine(fullProjectPath, sub.Replace('/', Path.DirectorySeparatorChar)));

        string gameModule = templateType switch
        {
            "3D Sandbox" => "3d",
            "Top-Down Dungeon" => "dungeon",
            "2D Platformer" or "Super Mario World 1-1" => "platformer",
            _ => "2d"
        };

        var manifest = new ProjectManifest
        {
            ProjectName = projectName,
            Author = string.IsNullOrWhiteSpace(author) ? "Studio Developer" : author,
            EngineVersion = "2.0.0",
            TemplateType = templateType,
            GameModule = gameModule,
            DefaultLocale = defaultLocale,
            TargetFps = targetFps,
            WindowWidth = windowWidth,
            WindowHeight = windowHeight,
            StartScene = "@scenes://main.scene",
            Is3DMode = (gameModule == "3d"),
            AutoSaveEnabled = true,
            LastSavedTimestamp = DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss"),
            Scenes = ["@scenes://main.scene"]
        };

        SaveProject(fullProjectPath, manifest);
        ScaffoldProjectConfigsAndLocales(fullProjectPath, manifest);
        ScaffoldDefaultScriptsAndPrefabs(fullProjectPath);

        Scene initialScene = templateType switch
        {
            "3D Sandbox" => SceneTemplateService.Create3DSandboxScene(),
            "2D Platformer" => SceneTemplateService.Create2DPlatformerScene(),
            "Super Mario World 1-1" => SceneTemplateService.CreateMarioPlatformerScene(),
            "Top-Down Dungeon" => SceneTemplateService.CreateDungeonScene(),
            _ => SceneTemplateService.CreateEmptyScene()
        };
        initialScene.Name = "main";
        initialScene.GameModule = gameModule;
        string scenePath = Path.Combine(fullProjectPath, "data", "scenes", "main.scene");
        SceneSerializer.SaveScene(initialScene, scenePath);
        initialScene.FilePath = scenePath;
        initialScene.IsDirty = false;

        AddRecentProject(fullProjectPath);
        return manifest;
    }

    public static void SaveProject(string projectRoot, ProjectManifest manifest)
    {
        Directory.CreateDirectory(projectRoot);
        manifest.LastSavedTimestamp = DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss");
        string manifestJson = JsonSerializer.Serialize(manifest, JsonOpts);
        File.WriteAllText(Path.Combine(projectRoot, "project.manifest"), manifestJson);
    }

    public static string SaveSceneAs(Scene scene, string targetFilePath)
    {
        Directory.CreateDirectory(Path.GetDirectoryName(targetFilePath)!);
        scene.Name = Path.GetFileNameWithoutExtension(targetFilePath);
        scene.FilePath = targetFilePath;
        SceneSerializer.SaveScene(scene, targetFilePath);
        scene.IsDirty = false;
        return targetFilePath;
    }

    public static string SaveAll(Scene activeScene, string workspaceRoot, ProjectManifest? manifest)
    {
        string scenePath = SceneOperationService.SaveScene(activeScene, workspaceRoot);
        activeScene.FilePath = scenePath;
        activeScene.IsDirty = false;

        ProjectManifest proj = manifest ?? LoadProject(Path.Combine(workspaceRoot, "project.manifest")) ?? new ProjectManifest
        {
            ProjectName = Path.GetFileName(workspaceRoot.TrimEnd(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar)),
            GameModule = string.IsNullOrEmpty(activeScene.GameModule) ? "platformer" : activeScene.GameModule,
            StartScene = $"@scenes://{Path.GetFileName(scenePath)}"
        };
        string relativeScene = $"@scenes://{Path.GetFileName(scenePath)}";
        if (!proj.Scenes.Contains(relativeScene)) proj.Scenes.Add(relativeScene);
        SaveProject(workspaceRoot, proj);
        ScaffoldProjectConfigsAndLocales(workspaceRoot, proj);
        AddRecentProject(workspaceRoot);
        return scenePath;
    }

    public static ProjectManifest? LoadProject(string manifestPath)
    {
        if (!File.Exists(manifestPath)) return null;
        try
        {
            string json = File.ReadAllText(manifestPath);
            var proj = JsonSerializer.Deserialize<ProjectManifest>(json);
            if (proj != null && Path.GetDirectoryName(manifestPath) is { } dir) AddRecentProject(dir);
            return proj;
        }
        catch
        {
            return null;
        }
    }

    public static List<string> GetRecentProjects()
    {
        string recentFile = GetRecentProjectsFilePath();
        if (!File.Exists(recentFile)) return [];
        try
        {
            var list = JsonSerializer.Deserialize<List<string>>(File.ReadAllText(recentFile)) ?? [];
            return list.Where(Directory.Exists).Distinct(StringComparer.OrdinalIgnoreCase).Take(10).ToList();
        }
        catch
        {
            return [];
        }
    }

    public static void AddRecentProject(string projectDir)
    {
        if (string.IsNullOrWhiteSpace(projectDir) || !Directory.Exists(projectDir)) return;
        try
        {
            var list = GetRecentProjects();
            list.RemoveAll(p => string.Equals(p, projectDir, StringComparison.OrdinalIgnoreCase));
            list.Insert(0, projectDir);
            if (list.Count > 10) list.RemoveRange(10, list.Count - 10);
            string recentFile = GetRecentProjectsFilePath();
            Directory.CreateDirectory(Path.GetDirectoryName(recentFile)!);
            File.WriteAllText(recentFile, JsonSerializer.Serialize(list, JsonOpts));
        }
        catch
        {
        }
    }

    private static string GetRecentProjectsFilePath()
    {
        string appData = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
        return Path.Combine(appData, "AetherEngineStudio", "recent_projects.json");
    }

    private static void ScaffoldProjectConfigsAndLocales(string projectRoot, ProjectManifest manifest)
    {
        string cfgDir = Path.Combine(projectRoot, "data", "configs");
        Directory.CreateDirectory(cfgDir);

        File.WriteAllText(Path.Combine(cfgDir, "engine.cfg"),
            $"window_title = {manifest.ProjectName}\nwindow_width = {manifest.WindowWidth}\nwindow_height = {manifest.WindowHeight}\ntarget_fps = {manifest.TargetFps}\nfixed_dt_ms = 16\nfullscreen = false\nvsync = true\ndefault_locale = {manifest.DefaultLocale}\ngame_module = {manifest.GameModule}\nstart_scene = {manifest.StartScene}\n");

        WriteIfMissing(Path.Combine(cfgDir, "memory.cfg"),
            "permanent_arena_bytes = 67108864\nframe_arena_bytes = 16777216\nasset_pool_bytes = 134217728\n");
        WriteIfMissing(Path.Combine(cfgDir, "physics.cfg"),
            "gravity_x = 0.0\ngravity_y = -980.0\ngravity_z = 0.0\nvelocity_iterations = 8\nposition_iterations = 3\n");
        WriteIfMissing(Path.Combine(cfgDir, "audio.cfg"),
            "sample_rate = 48000\nchannels = 2\nmaster_volume = 0.85\nmusic_volume = 0.75\nsfx_volume = 0.90\n");
        WriteIfMissing(Path.Combine(cfgDir, "renderer.cfg"),
            "clear_r = 0.08\nclear_g = 0.09\nclear_b = 0.12\nclear_a = 1.0\nmax_sprites_per_batch = 4096\n");
        WriteIfMissing(Path.Combine(cfgDir, "input_bindings.cfg"),
            "move_left = A\nmove_right = D\nmove_up = W\nmove_down = S\njump = Space\nattack = MouseLeft\ninteract = E\n");

        string locDir = Path.Combine(projectRoot, "data", "locales");
        Directory.CreateDirectory(locDir);
        WriteIfMissing(Path.Combine(locDir, "locale_manifest.cfg"), "default_locale = tr-TR\navailable_locales = tr-TR,en-US\n");
        WriteIfMissing(Path.Combine(locDir, "tr-TR.loc"), $"1 = {manifest.ProjectName}\n2 = Oyna\n3 = Ayarlar\n4 = Cikis\n");
        WriteIfMissing(Path.Combine(locDir, "en-US.loc"), $"1 = {manifest.ProjectName}\n2 = Play\n3 = Settings\n4 = Exit\n");
    }

    private static void ScaffoldDefaultScriptsAndPrefabs(string projectRoot)
    {
        string scriptsDir = Path.Combine(projectRoot, "data", "scripts");
        Directory.CreateDirectory(scriptsDir);
        WriteIfMissing(Path.Combine(scriptsDir, "player_movement.c"),
            "void on_update(float dt) {\n    float speed = 220.0f;\n}\n");
        WriteIfMissing(Path.Combine(scriptsDir, "platformer_controller.c"),
            "void on_platformer_step(float dt) {\n    float jump_impulse = 420.0f;\n}\n");

        string prefabsDir = Path.Combine(projectRoot, "data", "prefabs");
        Directory.CreateDirectory(prefabsDir);
        WriteIfMissing(Path.Combine(prefabsDir, "Hero.prefab"), "{\"Name\":\"Hero\",\"Tag\":\"Player\"}");
        WriteIfMissing(Path.Combine(prefabsDir, "Coin.prefab"), "{\"Name\":\"Coin\",\"Tag\":\"Pickup\"}");
        WriteIfMissing(Path.Combine(prefabsDir, "Goomba.prefab"), "{\"Name\":\"Goomba\",\"Tag\":\"Enemy\"}");
    }

    private static void WriteIfMissing(string path, string content)
    {
        if (!File.Exists(path)) File.WriteAllText(path, content);
    }
}
