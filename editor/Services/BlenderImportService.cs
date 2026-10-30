using System.Diagnostics;
using System.IO;

namespace GameEngine.Editor.Services;

public static class BlenderImportService
{
    private static string? _cachedBlenderExecutable;

    public static bool IsBlenderInstalled => !string.IsNullOrEmpty(FindBlenderExecutable());

    public static string? FindBlenderExecutable()
    {
        if (!string.IsNullOrEmpty(_cachedBlenderExecutable) && File.Exists(_cachedBlenderExecutable))
        {
            return _cachedBlenderExecutable;
        }

        string? pathEnvironment = Environment.GetEnvironmentVariable("PATH");
        if (!string.IsNullOrEmpty(pathEnvironment))
        {
            foreach (string folder in pathEnvironment.Split(Path.PathSeparator))
            {
                string candidate = Path.Combine(folder, "blender.exe");
                if (File.Exists(candidate))
                {
                    _cachedBlenderExecutable = candidate;
                    return candidate;
                }
            }
        }

        string programFiles = Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles);
        string blenderFoundation = Path.Combine(programFiles, "Blender Foundation");
        if (Directory.Exists(blenderFoundation))
        {
            foreach (string versionFolder in Directory.GetDirectories(blenderFoundation))
            {
                string candidate = Path.Combine(versionFolder, "blender.exe");
                if (File.Exists(candidate))
                {
                    _cachedBlenderExecutable = candidate;
                    return candidate;
                }
            }
        }

        return null;
    }

    public static string? ConvertBlendToGltf(string blendFilePath, string outputDirectory)
    {
        string? blenderExecutable = FindBlenderExecutable();
        if (string.IsNullOrEmpty(blenderExecutable) || !File.Exists(blendFilePath))
        {
            return null;
        }

        Directory.CreateDirectory(outputDirectory);
        string baseFileName = Path.GetFileNameWithoutExtension(blendFilePath);
        string outputGltfPath = Path.Combine(outputDirectory, baseFileName + ".gltf");

        string pythonExpression = $"import bpy; bpy.ops.export_scene.gltf(filepath=r'{outputGltfPath}', export_format='GLTF_EMBEDDED')";

        var processStartInfo = new ProcessStartInfo
        {
            FileName = blenderExecutable,
            Arguments = $"-b \"{blendFilePath}\" --python-expr \"{pythonExpression}\"",
            CreateNoWindow = true,
            UseShellExecute = false,
            RedirectStandardOutput = true,
            RedirectStandardError = true
        };

        try
        {
            using var process = Process.Start(processStartInfo);
            if (process == null) return null;
            process.WaitForExit(30000);

            if (File.Exists(outputGltfPath))
            {
                return outputGltfPath;
            }
        }
        catch
        {
            return null;
        }

        return null;
    }
}
