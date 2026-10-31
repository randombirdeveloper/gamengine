using System.Collections.ObjectModel;
using System.IO;

namespace GameEngine.Editor.Services;

public sealed class AssetItem
{
    public string Name { get; set; } = "";
    public string RelativePath { get; set; } = "";
    public string FullPath { get; set; } = "";
    public bool IsDirectory { get; set; }
    public string Category { get; set; } = "File";
    public string IconText { get; set; } = "📄";
    public string BadgeColor { get; set; } = "#8C8C8C";
    public ObservableCollection<AssetItem> Children { get; } = new();
}

public sealed class AssetDatabaseService
{
    public ObservableCollection<AssetItem> RootItems { get; } = new();

    public void ScanWorkspace(string workspaceRoot)
    {
        RootItems.Clear();
        string dataDir = Path.Combine(workspaceRoot, "data");
        string assetsDir = Path.Combine(dataDir, "assets");
        EnsureStandardDirectories(assetsDir);

        var root = ScanDirectory(assetsDir, dataDir);
        root.Name = "Assets";
        root.IconText = "📁";
        root.BadgeColor = "#F59E0B";

        string[] extraDirs = ["scenes", "prefabs", "scripts", "configs"];
        foreach (string extra in extraDirs)
        {
            string fullExtra = Path.Combine(dataDir, extra);
            if (Directory.Exists(fullExtra))
            {
                root.Children.Add(ScanDirectory(fullExtra, dataDir));
            }
        }

        RootItems.Add(root);
    }

    public static List<AssetItem> FlattenAssets(IEnumerable<AssetItem> items)
    {
        var result = new List<AssetItem>();
        var seen = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        void Walk(IEnumerable<AssetItem> list)
        {
            foreach (var item in list)
            {
                if (!item.IsDirectory && !string.IsNullOrEmpty(item.FullPath) && seen.Add(item.FullPath))
                    result.Add(item);
                if (item.Children.Count > 0)
                    Walk(item.Children);
            }
        }
        Walk(items);
        return result;
    }

    public static string ImportFile(string sourceFilePath, string targetDirectory)
    {
        Directory.CreateDirectory(targetDirectory);
        string fileName = Path.GetFileName(sourceFilePath);
        string destPath = Path.Combine(targetDirectory, fileName);
        File.Copy(sourceFilePath, destPath, true);
        return destPath;
    }

    public static string ResolveTargetFolder(string workspaceRoot, string extension, string? preferredFolder = null)
    {
        if (!string.IsNullOrEmpty(preferredFolder) && Directory.Exists(preferredFolder))
        {
            return preferredFolder;
        }

        string assetsDir = Path.Combine(workspaceRoot, "data", "assets");
        return extension.ToLowerInvariant() switch
        {
            ".png" or ".jpg" or ".jpeg" or ".bmp" or ".tga" => Path.Combine(assetsDir, "textures"),
            ".wav" or ".ogg" or ".mp3" or ".flac" => Path.Combine(assetsDir, "audio"),
            ".scene" => Path.Combine(assetsDir, "scenes"),
            ".c" or ".h" or ".lua" or ".cs" or ".bp" => Path.Combine(assetsDir, "scripts"),
            ".mat" or ".material" => Path.Combine(assetsDir, "materials"),
            ".obj" or ".gltf" or ".glb" or ".blend" or ".fbx" => Path.Combine(assetsDir, "models"),
            ".prefab" => Path.Combine(assetsDir, "prefabs"),
            _ => assetsDir
        };
    }

    private static void EnsureStandardDirectories(string assetsDir)
    {
        Directory.CreateDirectory(assetsDir);
        string[] standard = ["materials", "models", "prefabs", "scenes", "scripts", "textures", "audio", "atlases", "animations"];
        foreach (string sub in standard)
        {
            Directory.CreateDirectory(Path.Combine(assetsDir, sub));
        }
    }

    private AssetItem ScanDirectory(string dirPath, string baseDataPath)
    {
        var dirItem = new AssetItem
        {
            Name = Path.GetFileName(dirPath),
            FullPath = dirPath,
            RelativePath = Path.GetRelativePath(baseDataPath, dirPath),
            IsDirectory = true,
            Category = "Folder",
            IconText = "📁",
            BadgeColor = "#F59E0B"
        };

        foreach (var subDir in Directory.GetDirectories(dirPath))
        {
            dirItem.Children.Add(ScanDirectory(subDir, baseDataPath));
        }

        foreach (var file in Directory.GetFiles(dirPath))
        {
            string ext = Path.GetExtension(file).ToLowerInvariant();
            string cat = GetCategory(ext);
            string icon = GetIcon(cat);
            string color = GetBadgeColor(cat);

            dirItem.Children.Add(new AssetItem
            {
                Name = Path.GetFileName(file),
                FullPath = file,
                RelativePath = Path.GetRelativePath(baseDataPath, file),
                IsDirectory = false,
                Category = cat,
                IconText = icon,
                BadgeColor = color
            });
        }

        return dirItem;
    }

    private static string GetCategory(string ext)
    {
        return ext switch
        {
            ".png" or ".jpg" or ".jpeg" or ".bmp" or ".tga" => "Texture",
            ".wav" or ".ogg" or ".mp3" or ".flac" => "Audio",
            ".scene" => "Scene",
            ".c" or ".h" or ".lua" or ".cs" or ".bp" => "Script",
            ".mat" or ".material" => "Material",
            ".obj" or ".gltf" or ".glb" or ".blend" or ".fbx" => "Model",
            ".prefab" => "Prefab",
            ".cfg" or ".json" or ".manifest" or ".atlas" or ".animgraph" => "Config",
            ".glsl" or ".hlsl" or ".vert" or ".frag" => "Shader",
            _ => "File"
        };
    }

    private static string GetIcon(string category)
    {
        return category switch
        {
            "Texture" => "🖼",
            "Audio" => "🎵",
            "Scene" => "🎬",
            "Script" => "📜",
            "Material" => "🎨",
            "Model" => "🧊",
            "Prefab" => "📦",
            "Config" => "⚙",
            "Shader" => "✨",
            _ => "📄"
        };
    }

    private static string GetBadgeColor(string category)
    {
        return category switch
        {
            "Texture" => "#A78BFA",
            "Audio" => "#34D399",
            "Scene" => "#60A5FA",
            "Script" => "#4ADE80",
            "Material" => "#F472B6",
            "Model" => "#38BDF8",
            "Prefab" => "#38BDF8",
            "Config" => "#FBBF24",
            "Shader" => "#C084FC",
            _ => "#94A3B8"
        };
    }
}
