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
    public ObservableCollection<AssetItem> Children { get; } = new();
}

public sealed class AssetDatabaseService
{
    public ObservableCollection<AssetItem> RootItems { get; } = new();

    public void ScanWorkspace(string workspaceRoot)
    {
        RootItems.Clear();
        string dataDir = Path.Combine(workspaceRoot, "data");
        if (!Directory.Exists(dataDir)) { return; }

        var root = ScanDirectory(dataDir, dataDir);
        foreach (var item in root.Children)
        {
            RootItems.Add(item);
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
            IconText = "📁"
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

            dirItem.Children.Add(new AssetItem
            {
                Name = Path.GetFileName(file),
                FullPath = file,
                RelativePath = Path.GetRelativePath(baseDataPath, file),
                IsDirectory = false,
                Category = cat,
                IconText = icon
            });
        }

        return dirItem;
    }

    private static string GetCategory(string ext)
    {
        return ext switch
        {
            ".png" or ".jpg" or ".bmp" or ".tga" => "Texture",
            ".wav" or ".ogg" or ".mp3" => "Audio",
            ".scene" => "Scene",
            ".c" or ".h" or ".lua" or ".cs" => "Script",
            ".cfg" or ".json" or ".manifest" => "Config",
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
            "Config" => "⚙",
            "Shader" => "✨",
            _ => "📄"
        };
    }
}
