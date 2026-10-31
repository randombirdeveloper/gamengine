using System.IO;
using System.Text.Json;
using System.Windows.Media;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public static class BlueprintScriptRunner
{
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
        string root = string.IsNullOrWhiteSpace(workspaceRoot) ? Directory.GetCurrentDirectory() : workspaceRoot;
        string path = Path.Combine(root, "data", "scripts", rel);
        if (!File.Exists(path)) return;

        try
        {
            using var doc = JsonDocument.Parse(File.ReadAllText(path));
            if (!doc.RootElement.TryGetProperty("nodes", out var nArr) || nArr.ValueKind != JsonValueKind.Array) return;

            var titles = new List<string>();
            foreach (var n in nArr.EnumerateArray())
            {
                titles.Add(n.TryGetProperty("title", out var tEl) ? (tEl.GetString() ?? "Node") : "Node");
            }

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

            for (int i = 0; i < titles.Count; i++)
            {
                if (string.Equals(titles[i], eventName, StringComparison.OrdinalIgnoreCase))
                {
                    TraverseFromNode(i, titles, wires, scene, entity, deltaTime, root, texts, ref heroHp, heroMaxHp, ref gold);
                }
            }
        }
        catch
        {
        }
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
            if (w.From == startIdx) queue.Enqueue(w.To);
        }

        while (queue.Count > 0)
        {
            int cur = queue.Dequeue();
            if (!visited.Add(cur)) continue;

            bool continueExec = ExecuteNodeAction(titles[cur], scene, entity, deltaTime, workspaceRoot, texts, ref heroHp, heroMaxHp, ref gold);
            if (!continueExec) continue;

            foreach (var w in wires)
            {
                if (w.From == cur && !visited.Contains(w.To))
                    queue.Enqueue(w.To);
            }
        }
    }

    private static bool ExecuteNodeAction(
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
            return true;
        }
        if (title.StartsWith("RotateEntity", StringComparison.OrdinalIgnoreCase))
        {
            entity.Transform.RotationZ += 45.0f * deltaTime;
            return true;
        }
        if (title.StartsWith("PlayAudio", StringComparison.OrdinalIgnoreCase))
        {
            if (entity.GetComponent<AudioSourceComponent>() is { } audio && !string.IsNullOrWhiteSpace(audio.ClipPath))
            {
                string rel = audio.ClipPath.Replace("@assets://", "").TrimStart('/', '\\');
                string full = Path.Combine(workspaceRoot, "data", "assets", rel);
                if (File.Exists(full)) AudioPlayerService.Instance.Play(full);
            }
            return true;
        }
        if (title.StartsWith("HealEntity", StringComparison.OrdinalIgnoreCase))
        {
            heroHp = Math.Min(heroMaxHp, heroHp + 10);
            texts?.Add(new SimFloatText { X = entity.Transform.PositionX, Y = entity.Transform.PositionY + 20, Text = "+10 HP (BP)", Color = Brushes.LightGreen });
            return true;
        }
        if (title.StartsWith("AddGold", StringComparison.OrdinalIgnoreCase))
        {
            gold += 25;
            texts?.Add(new SimFloatText { X = entity.Transform.PositionX, Y = entity.Transform.PositionY + 20, Text = "+25 GOLD (BP)", Color = Brushes.Gold });
            return true;
        }
        if (title.StartsWith("DestroySelf", StringComparison.OrdinalIgnoreCase))
        {
            entity.IsActive = false;
            return false;
        }
        if (title.StartsWith("Branch", StringComparison.OrdinalIgnoreCase))
        {
            return entity.IsActive && heroHp > 0;
        }
        return true;
    }
}
