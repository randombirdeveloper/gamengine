using System.IO;
using System.Text.Json;
using System.Windows.Media;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public static class BlueprintScriptRunner
{
    private sealed record CachedGraph(DateTime LastWriteUtc, List<string> Titles, List<(int From, int OutPin, int To, int InPin)> Wires);
    private static readonly Dictionary<string, CachedGraph> Cache = new(StringComparer.OrdinalIgnoreCase);

    public static void ExecuteSceneStep(string eventName, Scene scene, float deltaTime, string workspaceRoot, Interop.EngineHost? host)
    {
        int hp = 100, gold = 0;
        foreach (var ent in scene.RootEntities)
        {
            if (!ent.IsActive) continue;
            float prevX = ent.Transform.PositionX, prevY = ent.Transform.PositionY, prevRot = ent.Transform.RotationZ;
            ExecuteEvent(eventName, scene, ent, deltaTime, workspaceRoot, null, ref hp, 100, ref gold);
            if (eventName == "OnUpdate" && ent.GetComponent<CameraFollowComponent>() is { } cf)
            {
                var target = scene.FindEntity(cf.TargetEntityName);
                if (target != null && target != ent)
                {
                    float t = Math.Clamp(cf.SmoothSpeed * deltaTime, 0.01f, 1.0f);
                    ent.Transform.PositionX += ((target.Transform.PositionX + cf.OffsetX) - ent.Transform.PositionX) * t;
                    ent.Transform.PositionY += ((target.Transform.PositionY + cf.OffsetY) - ent.Transform.PositionY) * t;
                }
            }
            if (host != null && (ent.Transform.PositionX != prevX || ent.Transform.PositionY != prevY || ent.Transform.RotationZ != prevRot))
                HostSyncService.SyncTransform(host, ent);
        }
    }

    public static void ExecuteEvent(
        string eventName,
        Scene scene,
        Entity entity,
        float deltaTime,
        string workspaceRoot,
        List<SimFloatText>? texts,
        ref int heroHp,
        int heroMaxHp,
        ref int gold)
    {
        if (entity.GetComponent<ScriptComponent>() is not { } sc || string.IsNullOrWhiteSpace(sc.ScriptFile)) return;
        if (!sc.ScriptFile.EndsWith(".bp", StringComparison.OrdinalIgnoreCase)) return;

        string rel = sc.ScriptFile.Replace("@scripts://", "").Replace("@assets://scripts/", "").TrimStart('/', '\\');
        string root = ResolveWorkspaceRoot(workspaceRoot, scene);
        string p1 = Path.Combine(root, "data", "scripts", rel);
        string p2 = Path.Combine(root, "data", "assets", "scripts", rel);
        string path = File.Exists(p1) ? p1 : p2;
        if (!File.Exists(path)) return;

        try
        {
            var graph = LoadOrGetCached(path);
            if (graph == null) return;
            for (int i = 0; i < graph.Titles.Count; i++)
            {
                if (string.Equals(graph.Titles[i], eventName, StringComparison.OrdinalIgnoreCase))
                {
                    TraverseFromNode(i, graph.Titles, graph.Wires, scene, entity, deltaTime, root, texts, ref heroHp, heroMaxHp, ref gold);
                }
            }
        }
        catch
        {
        }
    }

    private static string ResolveWorkspaceRoot(string workspaceRoot, Scene scene)
    {
        if (!string.IsNullOrWhiteSpace(workspaceRoot) && Directory.Exists(workspaceRoot)) return workspaceRoot;
        if (!string.IsNullOrWhiteSpace(scene.FilePath))
        {
            var dir = Path.GetDirectoryName(scene.FilePath);
            while (!string.IsNullOrEmpty(dir))
            {
                if (Directory.Exists(Path.Combine(dir, "data"))) return dir;
                dir = Path.GetDirectoryName(dir);
            }
        }
        return Directory.GetCurrentDirectory();
    }

    private static CachedGraph? LoadOrGetCached(string path)
    {
        DateTime writeUtc = File.GetLastWriteTimeUtc(path);
        if (Cache.TryGetValue(path, out var cached) && cached.LastWriteUtc == writeUtc)
            return cached;

        using var doc = JsonDocument.Parse(File.ReadAllText(path));
        if (!doc.RootElement.TryGetProperty("nodes", out var nArr) || nArr.ValueKind != JsonValueKind.Array) return null;

        var titles = new List<string>();
        foreach (var n in nArr.EnumerateArray())
            titles.Add(n.TryGetProperty("title", out var tEl) ? (tEl.GetString() ?? "Node") : "Node");

        var wires = new List<(int From, int OutPin, int To, int InPin)>();
        if (doc.RootElement.TryGetProperty("wires", out var wArr) && wArr.ValueKind == JsonValueKind.Array)
        {
            foreach (var w in wArr.EnumerateArray())
            {
                int f = w.TryGetProperty("from", out var fEl) ? fEl.GetInt32() : -1;
                int op = w.TryGetProperty("outPin", out var oEl) ? oEl.GetInt32() : 0;
                int t = w.TryGetProperty("to", out var tEl) ? tEl.GetInt32() : -1;
                int ip = w.TryGetProperty("inPin", out var iEl) ? iEl.GetInt32() : 0;
                if (f >= 0 && f < titles.Count && t >= 0 && t < titles.Count)
                    wires.Add((f, op, t, ip));
            }
        }
        var result = new CachedGraph(writeUtc, titles, wires);
        Cache[path] = result;
        return result;
    }

    private static void TraverseFromNode(
        int startIdx,
        List<string> titles,
        List<(int From, int OutPin, int To, int InPin)> wires,
        Scene scene,
        Entity entity,
        float deltaTime,
        string workspaceRoot,
        List<SimFloatText>? texts,
        ref int heroHp,
        int heroMaxHp,
        ref int gold)
    {
        var visited = new HashSet<int> { startIdx };
        var queue = new Queue<int>();
        foreach (var w in wires)
        {
            if (w.From == startIdx && w.OutPin == 0) queue.Enqueue(w.To);
        }

        while (queue.Count > 0)
        {
            int cur = queue.Dequeue();
            if (!visited.Add(cur)) continue;

            int activeOutPin = ExecuteNodeAction(titles[cur], scene, entity, deltaTime, workspaceRoot, texts, ref heroHp, heroMaxHp, ref gold);
            if (activeOutPin < 0) continue;

            foreach (var w in wires)
            {
                if (w.From == cur && w.OutPin == activeOutPin && !visited.Contains(w.To))
                    queue.Enqueue(w.To);
            }
        }
    }

    private static int ExecuteNodeAction(
        string title,
        Scene scene,
        Entity entity,
        float deltaTime,
        string workspaceRoot,
        List<SimFloatText>? texts,
        ref int heroHp,
        int heroMaxHp,
        ref int gold)
    {
        if (title.StartsWith("MoveEntity", StringComparison.OrdinalIgnoreCase))
        {
            entity.Transform.PositionX += 30.0f * deltaTime;
            return 0;
        }
        if (title.StartsWith("RotateEntity", StringComparison.OrdinalIgnoreCase))
        {
            entity.Transform.RotationZ += 45.0f * deltaTime;
            return 0;
        }
        if (title.StartsWith("PlayAudio", StringComparison.OrdinalIgnoreCase))
        {
            if (entity.GetComponent<AudioSourceComponent>() is { } audio && !string.IsNullOrWhiteSpace(audio.ClipPath))
            {
                string rel = audio.ClipPath.Replace("@assets://", "").TrimStart('/', '\\');
                string full = Path.Combine(workspaceRoot, "data", "assets", rel);
                if (File.Exists(full)) AudioPlayerService.Instance.Play(full);
            }
            return 0;
        }
        if (title.StartsWith("HealEntity", StringComparison.OrdinalIgnoreCase))
        {
            heroHp = Math.Min(heroMaxHp, heroHp + 10);
            texts?.Add(new SimFloatText { X = entity.Transform.PositionX, Y = entity.Transform.PositionY + 20, Text = "+10 HP (BP)", Color = Brushes.LightGreen });
            return 0;
        }
        if (title.StartsWith("AddGold", StringComparison.OrdinalIgnoreCase))
        {
            gold += 25;
            texts?.Add(new SimFloatText { X = entity.Transform.PositionX, Y = entity.Transform.PositionY + 20, Text = "+25 GOLD (BP)", Color = Brushes.Gold });
            return 0;
        }
        if (title.StartsWith("DestroySelf", StringComparison.OrdinalIgnoreCase))
        {
            entity.IsActive = false;
            return -1;
        }
        if (title.StartsWith("Branch", StringComparison.OrdinalIgnoreCase))
        {
            return (entity.IsActive && heroHp > 0) ? 0 : 1;
        }
        return 0;
    }
}
