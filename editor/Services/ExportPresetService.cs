using System.IO;
using System.Text;

namespace GameEngine.Editor.Services;

public sealed class ExportPreset
{
    public string Name { get; set; } = "Windows (x64 Native)";
    public string TargetPlatform { get; set; } = "windows-x64";
    public string BinaryExtension { get; set; } = ".exe";
    public bool BundleAssetsIntoPkg { get; set; } = true;
    public string OptimizationLevel { get; set; } = "-O3";
}

public static class ExportPresetService
{
    private static readonly uint PackageMagic = 0x474B5041;

    public static List<ExportPreset> GetAvailablePresets()
    {
        return
        [
            new ExportPreset { Name = "Windows (x64 Standalone EXE)", TargetPlatform = "windows-x64", BinaryExtension = ".exe", BundleAssetsIntoPkg = true },
            new ExportPreset { Name = "Linux (POSIX x64 Executable)", TargetPlatform = "linux-x64", BinaryExtension = "", BundleAssetsIntoPkg = true },
            new ExportPreset { Name = "WebAssembly (HTML5 / Emscripten)", TargetPlatform = "wasm-web", BinaryExtension = ".html", BundleAssetsIntoPkg = true }
        ];
    }

    public static int PackageAssetBundle(string workspaceRoot, string outputPkgPath)
    {
        string assetsDir = Path.Combine(workspaceRoot, "data", "assets");
        if (!Directory.Exists(assetsDir)) return 0;

        var files = Directory.GetFiles(assetsDir, "*.*", SearchOption.AllDirectories);
        if (files.Length == 0) return 0;

        Directory.CreateDirectory(Path.GetDirectoryName(outputPkgPath)!);
        using var fs = new FileStream(outputPkgPath, FileMode.Create, FileAccess.Write);
        using var writer = new BinaryWriter(fs);

        writer.Write(PackageMagic);
        writer.Write((uint)files.Length);

        long headerPos = fs.Position;
        long dataOffset = headerPos + (files.Length * (64 + 8 + 8));

        List<(string relPath, long offset, long size, string fullPath)> entries = [];
        long curOffset = dataOffset;

        foreach (var file in files)
        {
            string rel = Path.GetRelativePath(assetsDir, file).Replace('\\', '/');
            long size = new FileInfo(file).Length;
            entries.Add((rel, curOffset, size, file));
            curOffset += size;
        }

        foreach (var entry in entries)
        {
            byte[] nameBytes = new byte[64];
            byte[] strBytes = Encoding.UTF8.GetBytes(entry.relPath);
            Array.Copy(strBytes, nameBytes, Math.Min(strBytes.Length, 63));
            writer.Write(nameBytes);
            writer.Write((ulong)entry.offset);
            writer.Write((ulong)entry.size);
        }

        foreach (var entry in entries)
        {
            byte[] data = File.ReadAllBytes(entry.fullPath);
            writer.Write(data);
        }

        return files.Length;
    }
}
