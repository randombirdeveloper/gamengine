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

        string stagingDirectory = Path.Combine(Path.GetFullPath(outputDirectory), Path.GetFileNameWithoutExtension(blendFilePath) + "_" + Guid.NewGuid().ToString("N"));
        Directory.CreateDirectory(stagingDirectory);
        string outputPath = Path.Combine(stagingDirectory, Path.GetFileNameWithoutExtension(blendFilePath) + ".gltf");
        string encodedPath = System.Text.Json.JsonSerializer.Serialize(outputPath);
        string expression = "import bpy; bpy.ops.export_scene.gltf(filepath=" + encodedPath + ", export_format='GLTF_SEPARATE')";
        var start = new ProcessStartInfo(blenderExecutable)
        {
            CreateNoWindow = true, UseShellExecute = false,
            RedirectStandardOutput = true, RedirectStandardError = true
        };
        foreach (string argument in new[] { "--background", "--factory-startup", "--disable-autoexec", blendFilePath, "--python-expr", expression }) start.ArgumentList.Add(argument);
        bool completed = false;
        try
        {
            using var process = Process.Start(start);
            if (process == null) return null;
            Task<string> output = process.StandardOutput.ReadToEndAsync();
            Task<string> errors = process.StandardError.ReadToEndAsync();
            if (!process.WaitForExit(30000))
            {
                process.Kill(true);
                process.WaitForExit();
                return null;
            }
            Task.WhenAll(output, errors).GetAwaiter().GetResult();
            if (process.ExitCode != 0 || !File.Exists(outputPath) || new FileInfo(outputPath).Length == 0) return null;
            using var document = System.Text.Json.JsonDocument.Parse(File.ReadAllText(outputPath));
            if (!document.RootElement.TryGetProperty("asset", out var asset) ||
                !asset.TryGetProperty("version", out var version) || version.GetString() != "2.0") return null;
            completed = true;
            return outputPath;
        }
        catch (Exception exception) when (exception is IOException or InvalidOperationException or System.ComponentModel.Win32Exception or System.Text.Json.JsonException)
        {
            return null;
        }
        finally
        {
            if (!completed && Directory.Exists(stagingDirectory)) Directory.Delete(stagingDirectory, true);
        }
    }
}
