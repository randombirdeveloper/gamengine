using System.Globalization;
using System.IO;
using System.Text;

namespace GameEngine.Editor.Services;

public static class WebAssetPacker
{
    private static readonly string[] RequiredModelNames =
    [
        "monster_zombie",
        "ak47",
        "hospital_door",
        "character_body",
        "ammo_crate",
        "combat_knife",
        "glock_pistol"
    ];

    public static string PackAudioBase64(string workspaceRoot)
    {
        var sb = new StringBuilder();
        sb.AppendLine("window.AetherAudio = {");
        string audioDir = Path.Combine(workspaceRoot, "data", "assets", "audio");
        if (!Directory.Exists(audioDir))
        {
            string fallback = Path.Combine(ResolveEngineRoot(workspaceRoot), "data", "assets", "audio");
            if (Directory.Exists(fallback)) audioDir = fallback;
        }

        if (Directory.Exists(audioDir))
        {
            var files = Directory.GetFiles(audioDir, "*.wav");
            for (int i = 0; i < files.Length; i++)
            {
                string file = files[i];
                string name = Path.GetFileNameWithoutExtension(file);
                byte[] bytes = File.ReadAllBytes(file);
                string b64 = Convert.ToBase64String(bytes);
                string comma = (i < files.Length - 1) ? "," : "";
                sb.AppendLine($"  \"{name}\": \"data:audio/wav;base64,{b64}\"{comma}");
            }
        }
        sb.AppendLine("};");
        return sb.ToString();
    }

    public static string PackModelsJson(string workspaceRoot)
    {
        var sb = new StringBuilder();
        sb.AppendLine("window.AetherModels = {");
        string modelsDir = Path.Combine(workspaceRoot, "data", "assets", "models");
        if (!Directory.Exists(modelsDir))
        {
            string fallback = Path.Combine(ResolveEngineRoot(workspaceRoot), "data", "assets", "models");
            if (Directory.Exists(fallback)) modelsDir = fallback;
        }

        for (int i = 0; i < RequiredModelNames.Length; i++)
        {
            string name = RequiredModelNames[i];
            string path = Path.Combine(modelsDir, name + ".obj");
            string comma = (i < RequiredModelNames.Length - 1) ? "," : "";
            if (File.Exists(path))
            {
                string json = ParseObjToJson(path);
                sb.AppendLine($"  \"{name}\": {json}{comma}");
            }
            else
            {
                sb.AppendLine($"  \"{name}\": {{ v: [], f: [] }}{comma}");
            }
        }
        sb.AppendLine("};");
        return sb.ToString();
    }

    private static string ParseObjToJson(string objFilePath)
    {
        var rawVerts = new List<(float X, float Y, float Z)>();
        var faces = new List<int>();

        float minX = float.MaxValue, maxX = float.MinValue;
        float minY = float.MaxValue, maxY = float.MinValue;
        float minZ = float.MaxValue, maxZ = float.MinValue;

        var lines = File.ReadAllLines(objFilePath);
        foreach (var line in lines)
        {
            if (line.StartsWith("v "))
            {
                var parts = line.Split(' ', StringSplitOptions.RemoveEmptyEntries);
                if (parts.Length >= 4 &&
                    float.TryParse(parts[1], NumberStyles.Float, CultureInfo.InvariantCulture, out float x) &&
                    float.TryParse(parts[2], NumberStyles.Float, CultureInfo.InvariantCulture, out float y) &&
                    float.TryParse(parts[3], NumberStyles.Float, CultureInfo.InvariantCulture, out float z))
                {
                    rawVerts.Add((x, y, z));
                    if (x < minX) minX = x; if (x > maxX) maxX = x;
                    if (y < minY) minY = y; if (y > maxY) maxY = y;
                    if (z < minZ) minZ = z; if (z > maxZ) maxZ = z;
                }
            }
            else if (line.StartsWith("f "))
            {
                var parts = line.Split(' ', StringSplitOptions.RemoveEmptyEntries);
                if (parts.Length >= 4)
                {
                    int i0 = ParseObjIndex(parts[1]);
                    int i1 = ParseObjIndex(parts[2]);
                    int i2 = ParseObjIndex(parts[3]);
                    if (i0 >= 0 && i1 >= 0 && i2 >= 0)
                    {
                        faces.Add(i0); faces.Add(i1); faces.Add(i2);
                        if (parts.Length >= 5)
                        {
                            int i3 = ParseObjIndex(parts[4]);
                            if (i3 >= 0)
                            {
                                faces.Add(i0); faces.Add(i2); faces.Add(i3);
                            }
                        }
                    }
                }
            }
        }

        float cx = (minX + maxX) * 0.5f;
        float cz = (minZ + maxZ) * 0.5f;
        float h = maxY - minY;
        float inv = (h > 0.0001f) ? (1.0f / h) : 1.0f;

        var sbV = new StringBuilder();
        sbV.Append("[");
        for (int i = 0; i < rawVerts.Count; i++)
        {
            var (vx, vy, vz) = rawVerts[i];
            float nx = (float)Math.Round((vx - cx) * inv, 4);
            float ny = (float)Math.Round((vy - minY) * inv, 4);
            float nz = (float)Math.Round((vz - cz) * inv, 4);
            sbV.Append(nx.ToString(CultureInfo.InvariantCulture)).Append(",")
               .Append(ny.ToString(CultureInfo.InvariantCulture)).Append(",")
               .Append(nz.ToString(CultureInfo.InvariantCulture));
            if (i < rawVerts.Count - 1) sbV.Append(",");
        }
        sbV.Append("]");

        var sbF = new StringBuilder();
        sbF.Append("[");
        for (int i = 0; i < faces.Count; i++)
        {
            sbF.Append(faces[i]);
            if (i < faces.Count - 1) sbF.Append(",");
        }
        sbF.Append("]");

        return $"{{\"v\":{sbV},\"f\":{sbF}}}";
    }

    private static int ParseObjIndex(string part)
    {
        int slash = part.IndexOf('/');
        string numStr = (slash >= 0) ? part.Substring(0, slash) : part;
        if (int.TryParse(numStr, NumberStyles.Integer, CultureInfo.InvariantCulture, out int idx))
        {
            return idx - 1;
        }
        return -1;
    }

    private static string ResolveEngineRoot(string startDir)
    {
        string? current = startDir;
        while (!string.IsNullOrEmpty(current))
        {
            if (Directory.Exists(Path.Combine(current, "data", "assets")) || File.Exists(Path.Combine(current, "CMakeLists.txt")))
                return current;
            current = Path.GetDirectoryName(current);
        }
        return startDir;
    }
}
