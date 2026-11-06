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

        string engineRoot = ResolveEngineRoot(parentDir);
        string srcAssets = Path.Combine(engineRoot, "data", "assets");
        if (Directory.Exists(srcAssets)) CopyDirectory(srcAssets, Path.Combine(fullProjectPath, "data", "assets"));
        string srcShaders = Path.Combine(engineRoot, "data", "shaders");
        if (Directory.Exists(srcShaders)) CopyDirectory(srcShaders, Path.Combine(fullProjectPath, "data", "shaders"));

        string gameModule = templateType switch
        {
            "3D FPS Shooter & Polygon" => "fps3d",
            "3D Sandbox" => "3d",
            "Top-Down Dungeon" => "dungeon",
            "2D Platformer" or "Super Mario World 1-1" => "platformer",
            _ => "2d"
        };

        var manifest = new ProjectManifest
        {
            SchemaVersion = 3, ProjectId = projectName.ToLowerInvariant().Replace(' ', '_'), ProjectName = projectName,
            GameVersion = "0.1.0", RequiredEngineVersion = "0.1.0",
            Author = string.IsNullOrWhiteSpace(author) ? "Studio Developer" : author,
            TemplateType = templateType, GameModule = gameModule, GameModuleAbi = 3,
            DefaultLocale = defaultLocale, FallbackLocale = "en-US", TargetFps = targetFps,
            Window = new ProjectWindowDesc { Width = windowWidth, Height = windowHeight, Fullscreen = false },
            StartScene = "@scenes://main.scene", VfsRoot = "data", SaveSchemaVersion = 1,
            Is3DMode = gameModule is "3d" or "fps3d", AutoSaveEnabled = true,
            LastSavedTimestamp = DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss"),
            Scenes = ["@scenes://main.scene"]
        };

        SaveProject(fullProjectPath, manifest);
        ScaffoldProjectConfigsAndLocales(fullProjectPath, manifest);
        ScaffoldDefaultScriptsAndPrefabs(fullProjectPath);

        Scene initialScene = templateType switch
        {
            "3D FPS Shooter & Polygon" => SceneTemplateService.CreateFpsShooterScene(),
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
        catch { return null; }
    }

    public static List<string> GetRecentProjects()
    {
        string recentFile = GetRecentProjectsFilePath();
        if (!File.Exists(recentFile)) return [];
        try
        {
            var list = JsonSerializer.Deserialize<List<string>>(File.ReadAllText(recentFile)) ?? [];
            return list.Where(Directory.Exists).Distinct(StringComparer.OrdinalIgnoreCase).Take(12).ToList();
        }
        catch { return []; }
    }

    public static List<string> DiscoverInstalledProjects(string workspaceRoot)
    {
        var results = new List<string>();
        void TryAddDir(string? d)
        {
            if (!string.IsNullOrWhiteSpace(d) && Directory.Exists(d) && File.Exists(Path.Combine(d, "project.manifest")) &&
                !results.Contains(d, StringComparer.OrdinalIgnoreCase))
                results.Add(d);
        }

        TryAddDir(workspaceRoot);
        foreach (string r in GetRecentProjects()) TryAddDir(r);

        string engineRoot = ResolveEngineRoot(workspaceRoot);
        string?[] searchRoots =
        [
            workspaceRoot,
            Path.Combine(engineRoot, "projects"),
            Path.GetDirectoryName(workspaceRoot),
            Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments), "AetherProjects")
        ];
        foreach (string? root in searchRoots)
        {
            if (string.IsNullOrWhiteSpace(root) || !Directory.Exists(root)) continue;
            TryAddDir(root);
            try { foreach (string sub in Directory.GetDirectories(root)) TryAddDir(sub); } catch { }
        }
        return results;
    }

    public static void AddRecentProject(string projectDir)
    {
        if (string.IsNullOrWhiteSpace(projectDir) || !Directory.Exists(projectDir)) return;
        try
        {
            var list = GetRecentProjects();
            list.RemoveAll(p => string.Equals(p, projectDir, StringComparison.OrdinalIgnoreCase));
            list.Insert(0, projectDir);
            if (list.Count > 12) list.RemoveRange(12, list.Count - 12);
            string recentFile = GetRecentProjectsFilePath();
            Directory.CreateDirectory(Path.GetDirectoryName(recentFile)!);
            File.WriteAllText(recentFile, JsonSerializer.Serialize(list, JsonOpts));
        }
        catch { }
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

        string startUri = (manifest.StartScene ?? "main.scene").StartsWith("@scenes://", StringComparison.OrdinalIgnoreCase)
            ? manifest.StartScene!
            : $"@scenes://{(manifest.StartScene ?? "main.scene").TrimStart('/', '\\')}";

        WriteIfMissing(Path.Combine(cfgDir, "engine.cfg"),
            $"[engine.loop]\nfixed_simulation_hz = {(manifest.TargetFps > 0 ? manifest.TargetFps : 60)}.0\nmax_frame_delta_clamp_seconds = 0.25\nmax_fixed_steps_per_frame = 8\ndefault_time_scale = 1.0\ninitial_scene_uri = \"{startUri}\"\n\n[engine.localization]\nstartup_locale = \"{manifest.DefaultLocale}\"\nfallback_locale = \"en-US\"\nlocale_manifest_uri = \"@locales://locale_manifest.cfg\"\n");

        WriteIfMissing(Path.Combine(cfgDir, "memory.cfg"),
            "[memory.arenas]\nframe_arena_capacity_bytes = 8388608\nsubsystem_pool_capacity_bytes = 33554432\n\n[memory.telemetry]\ntrack_allocations = true\nfail_on_shutdown_leak = true\n");
        WriteIfMissing(Path.Combine(cfgDir, "physics.cfg"),
            "[physics.world_2d]\ngravity_x = 0.0\ngravity_y = -9.81\ngravity_z = 0.0\nvelocity_iterations = 8\nposition_iterations = 3\nspatial_hash_cell_size = 2.0\n");
        WriteIfMissing(Path.Combine(cfgDir, "audio.cfg"),
            "[audio.device]\nsample_rate_hz = 48000\noutput_channels = 2\nmix_chunk_frames = 1024\nmax_active_voices = 64\n\n[audio.buses]\nmaster_gain = 1.0\nmusic_gain = 0.8\nsfx_gain = 0.9\nvoice_gain = 1.0\nui_gain = 0.85\n\n[audio.spatial_3d]\nmin_attenuation_distance = 1.5\nmax_attenuation_distance = 45.0\nrolloff_factor = 1.0\ndefault_2d_listener_z_offset = 5.0\n");
        WriteIfMissing(Path.Combine(cfgDir, "renderer.cfg"),
            $"[renderer.window]\ninitial_width_pixels = {manifest.WindowWidth}\ninitial_height_pixels = {manifest.WindowHeight}\nvsync_enabled = true\nresizable = true\ntitle_locale_key = \"app.window.title\"\n\n[renderer.camera_defaults]\ndefault_projection_mode = \"orthographic\"\northo_vertical_extent = 10.0\n");
        WriteIfMissing(Path.Combine(cfgDir, "input_bindings.cfg"),
            "[actions]\nmove_up = \"KEY_W\"\nmove_down = \"KEY_S\"\nmove_left = \"KEY_A\"\nmove_right = \"KEY_D\"\njump = \"KEY_SPACE\"\ninteract = \"KEY_E\"\npause = \"KEY_ESCAPE\"\n");

        string locDir = Path.Combine(projectRoot, "data", "locales");
        Directory.CreateDirectory(locDir);
        WriteIfMissing(Path.Combine(locDir, "locale_manifest.cfg"),
            "[locales.registry]\ndefault_locale = \"tr-TR\"\nfallback_locale = \"en-US\"\nsupported_count = 2\n\n[locales.tr_TR]\ncode = \"tr-TR\"\ndisplay_name = \"Türkçe\"\nplural_rule = \"ONE_OTHER\"\ncatalog_uri = \"@locales://tr-TR.loc\"\n\n[locales.en_US]\ncode = \"en-US\"\ndisplay_name = \"English (US)\"\nplural_rule = \"ONE_OTHER\"\ncatalog_uri = \"@locales://en-US.loc\"\n");
        WriteIfMissing(Path.Combine(locDir, "tr-TR.loc"),
            $"[app.window]\ntitle = \"{manifest.ProjectName}\"\n\n[ui.menu]\nstart_game = \"Oyunu Başlat\"\nsettings = \"Ayarlar\"\nquit = \"Çıkış\"\n");
        WriteIfMissing(Path.Combine(locDir, "en-US.loc"),
            $"[app.window]\ntitle = \"{manifest.ProjectName}\"\n\n[ui.menu]\nstart_game = \"Start Game\"\nsettings = \"Settings\"\nquit = \"Quit\"\n");
    }

    private static void ScaffoldDefaultScriptsAndPrefabs(string projectRoot)
    {
        string scriptsDir = Path.Combine(projectRoot, "data", "scripts");
        Directory.CreateDirectory(scriptsDir);
        WriteIfMissing(Path.Combine(scriptsDir, "player_movement.c"),
            "void on_update(float dt) {\n    float speed = 220.0f;\n}\n");
        WriteIfMissing(Path.Combine(scriptsDir, "platformer_controller.c"),
            "void on_platformer_step(float dt) {\n    float jump_impulse = 420.0f;\n}\n");

        string heroJson = "{\"Name\":\"Hero\",\"Tag\":\"Player\",\"Width\":36,\"Height\":48,\"SpriteColor\":\"#38BDF8\",\"ColliderShape\":\"Box\",\"ColliderW\":36,\"ColliderH\":48,\"RigidbodyType\":\"Dynamic\",\"Gravity\":1,\"HasPlayer\":true,\"PlayerSpeed\":220,\"JumpForce\":420,\"PlayerHp\":5,\"PlayerMaxHp\":5}";
        string coinJson = "{\"Name\":\"Coin\",\"Tag\":\"Pickup\",\"Width\":24,\"Height\":24,\"SpriteColor\":\"#FACC15\",\"ColliderShape\":\"Circle\",\"ColliderW\":24,\"ColliderH\":24,\"IsTrigger\":true,\"GoldVal\":10}";
        string goombaJson = "{\"Name\":\"Goomba\",\"Tag\":\"Enemy\",\"Width\":32,\"Height\":32,\"SpriteColor\":\"#F87171\",\"ColliderShape\":\"Box\",\"ColliderW\":32,\"ColliderH\":32,\"RigidbodyType\":\"Dynamic\",\"Gravity\":1,\"EnemyType\":\"Goomba\",\"EnemyHp\":2,\"EnemyDamage\":1,\"EnemySpeed\":90}";

        foreach (string sub in new[] { Path.Combine("data", "prefabs"), Path.Combine("data", "assets", "prefabs") })
        {
            string prefabsDir = Path.Combine(projectRoot, sub);
            Directory.CreateDirectory(prefabsDir);
            WriteIfMissing(Path.Combine(prefabsDir, "Hero.prefab"), heroJson);
            WriteIfMissing(Path.Combine(prefabsDir, "Coin.prefab"), coinJson);
            WriteIfMissing(Path.Combine(prefabsDir, "Goomba.prefab"), goombaJson);
        }
    }

    private static void WriteIfMissing(string path, string content)
    {
        if (!File.Exists(path)) File.WriteAllText(path, content);
    }

    public static string ResolveEngineRoot(string startDir)
    {
        string? current = string.IsNullOrWhiteSpace(startDir) ? Directory.GetCurrentDirectory() : startDir;
        while (!string.IsNullOrEmpty(current))
        {
            if (File.Exists(Path.Combine(current, "CMakeLists.txt")) && Directory.Exists(Path.Combine(current, "data")))
                return current;
            current = Path.GetDirectoryName(current);
        }
        return string.IsNullOrWhiteSpace(startDir) ? Directory.GetCurrentDirectory() : startDir;
    }

    public static string GetDefaultProjectsDirectory(string rootHint)
    {
        string engineRoot = ResolveEngineRoot(rootHint);
        string projectsDir = Path.Combine(engineRoot, "projects");
        if (!Directory.Exists(projectsDir)) { try { Directory.CreateDirectory(projectsDir); } catch { } }
        return projectsDir;
    }

    public static void CopyDirectory(string sourceDir, string targetDir)
    {
        if (!Directory.Exists(sourceDir)) return;
        Directory.CreateDirectory(targetDir);
        foreach (var f in Directory.GetFiles(sourceDir)) File.Copy(f, Path.Combine(targetDir, Path.GetFileName(f)), true);
        foreach (var d in Directory.GetDirectories(sourceDir)) CopyDirectory(d, Path.Combine(targetDir, Path.GetFileName(d)));
    }
}
