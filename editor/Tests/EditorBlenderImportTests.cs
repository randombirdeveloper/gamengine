using System.IO;
using System.Text.Json;
using GameEngine.Editor.Services;

namespace GameEngine.Editor.Tests;

public static class EditorBlenderImportTests
{
    public static int Run()
    {
        string temporaryRoot = Path.Combine(Path.GetTempPath(), "aether_blender_" + Guid.NewGuid().ToString("N"));
        Directory.CreateDirectory(temporaryRoot);
        try
        {
            string source = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory), "blendswap_knife.blend");
            if (!File.Exists(source)) throw new FileNotFoundException("Knife source model is required for the Blender integration check.", source);
            string? exported = BlenderImportService.ConvertBlendToGltf(source, temporaryRoot);
            if (exported == null) throw new InvalidOperationException("Blender failed to export the source knife.");
            using var gltf = JsonDocument.Parse(File.ReadAllText(exported));
            if (gltf.RootElement.GetProperty("meshes").GetArrayLength() == 0) throw new InvalidOperationException("Export contains no mesh geometry.");
            string corrupt = Path.Combine(temporaryRoot, "corrupt.blend");
            File.WriteAllText(corrupt, "invalid Blender input");
            File.WriteAllText(Path.Combine(temporaryRoot, "corrupt.gltf"), File.ReadAllText(exported));
            if (BlenderImportService.ConvertBlendToGltf(corrupt, temporaryRoot) != null) throw new InvalidOperationException("Corrupt input was accepted through an old output file.");
            Console.WriteLine("[PASS] Desktop knife export, glTF validation, corrupt input, and stale output rejection.");
            return 0;
        }
        catch (Exception exception) { Console.Error.WriteLine(exception); return 1; }
        finally { Directory.Delete(temporaryRoot, true); }
    }
}
