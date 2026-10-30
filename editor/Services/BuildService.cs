using System.Diagnostics;
using System.IO;

namespace GameEngine.Editor.Services;

public sealed class BuildService
{
    public event Action<string>? LogReceived;
    public event Action<string>? StepChanged;

    public async Task<bool> BuildGameExecutableAsync(string workspaceRoot, string outputDir, string gameName = "MyGame")
    {
        LogReceived?.Invoke($"[BUILD] Starting compilation for {gameName}...");
        StepChanged?.Invoke("Ninja derleme ortamı taranıyor...");

        string engineRoot = ResolveEngineRoot(workspaceRoot);
        string ninjaPath = FindNinjaExecutable();
        string buildDir = Path.Combine(engineRoot, "build", "ninja-debug");

        if (!Directory.Exists(buildDir))
        {
            LogReceived?.Invoke($"[ERROR] Build directory not found: {buildDir}");
            return false;
        }

        StepChanged?.Invoke("C17 ISO kaynak kodları ve SDL3 derleniyor...");

        var startInfo = new ProcessStartInfo
        {
            FileName = ninjaPath,
            Arguments = $"-C \"{buildDir}\" engine_app",
            WorkingDirectory = engineRoot,
            RedirectStandardOutput = true,
            RedirectStandardError = true,
            UseShellExecute = false,
            CreateNoWindow = true
        };

        AppendEnvironmentPath(startInfo);

        try
        {
            using var process = new Process { StartInfo = startInfo };
            process.OutputDataReceived += (_, eventArgs) => { if (eventArgs.Data != null) LogReceived?.Invoke(eventArgs.Data); };
            process.ErrorDataReceived += (_, eventArgs) => { if (eventArgs.Data != null) LogReceived?.Invoke($"[STDERR] {eventArgs.Data}"); };

            process.Start();
            process.BeginOutputReadLine();
            process.BeginErrorReadLine();
            await process.WaitForExitAsync();

            if (process.ExitCode != 0)
            {
                LogReceived?.Invoke($"[BUILD FAILED] Ninja exited with code {process.ExitCode}");
                return false;
            }

            LogReceived?.Invoke("[BUILD SUCCESS] Compilation finished successfully.");
            return PackageGame(workspaceRoot, buildDir, outputDir, gameName);
        }
        catch (Exception exception)
        {
            LogReceived?.Invoke($"[BUILD EXCEPTION] {exception.Message}");
            return false;
        }
    }

    private bool PackageGame(string workspaceRoot, string buildDir, string outputDir, string gameName)
    {
        LogReceived?.Invoke($"[PACKAGE] Packaging game files into {outputDir}...");
        StepChanged?.Invoke("Oyun dosyaları ve VFS varlıkları paketleniyor...");
        Directory.CreateDirectory(outputDir);

        string srcExe = Path.Combine(buildDir, "engine_app.exe");
        if (!File.Exists(srcExe))
        {
            LogReceived?.Invoke($"[ERROR] Engine executable not found at {srcExe}");
            return false;
        }

        string destExe = Path.Combine(outputDir, $"{gameName}.exe");
        File.Copy(srcExe, destExe, true);
        LogReceived?.Invoke($"[COPIED] {destExe}");

        string sdlDll = Path.Combine(buildDir, "SDL3.dll");
        if (File.Exists(sdlDll))
        {
            File.Copy(sdlDll, Path.Combine(outputDir, "SDL3.dll"), true);
        }

        string engineRoot = ResolveEngineRoot(workspaceRoot);
        string dataDest = Path.Combine(outputDir, "data");
        string engineData = Path.Combine(engineRoot, "data");
        if (Directory.Exists(engineData))
        {
            CopyDirectory(engineData, dataDest);
        }
        string projectData = Path.Combine(workspaceRoot, "data");
        if (Directory.Exists(projectData) && !string.Equals(projectData, engineData, StringComparison.OrdinalIgnoreCase))
        {
            CopyDirectory(projectData, dataDest);
        }
        LogReceived?.Invoke($"[PACKAGED] Copied asset data tree to {dataDest}");

        string manifestSrc = Path.Combine(workspaceRoot, "project.manifest");
        if (File.Exists(manifestSrc))
        {
            File.Copy(manifestSrc, Path.Combine(outputDir, "project.manifest"), true);
        }
        else
        {
            string defaultManifest = "{\n  \"ProjectName\": \"" + gameName + "\",\n  \"Author\": \"Developer\",\n  \"EngineVersion\": \"2.0.0\",\n  \"TargetFps\": 60,\n  \"WindowWidth\": 1280,\n  \"WindowHeight\": 720,\n  \"StartScene\": \"@scenes://main.scene\",\n  \"Is3DMode\": false,\n  \"VfsRoot\": \"data\"\n}\n";
            File.WriteAllText(Path.Combine(outputDir, "project.manifest"), defaultManifest);
        }

        LogReceived?.Invoke($"[READY] Standalone executable created: {destExe}");
        return true;
    }

    private static void CopyDirectory(string sourceDir, string targetDir)
    {
        Directory.CreateDirectory(targetDir);
        foreach (var filePath in Directory.GetFiles(sourceDir))
        {
            File.Copy(filePath, Path.Combine(targetDir, Path.GetFileName(filePath)), true);
        }
        foreach (var subDir in Directory.GetDirectories(sourceDir))
        {
            CopyDirectory(subDir, Path.Combine(targetDir, Path.GetFileName(subDir)));
        }
    }

    private static string ResolveEngineRoot(string startDir)
    {
        string? current = startDir;
        while (!string.IsNullOrEmpty(current))
        {
            if (Directory.Exists(Path.Combine(current, "build", "ninja-debug")) || File.Exists(Path.Combine(current, "CMakeLists.txt")))
            {
                return current;
            }
            current = Path.GetDirectoryName(current);
        }
        string? baseDir = AppDomain.CurrentDomain.BaseDirectory;
        while (!string.IsNullOrEmpty(baseDir))
        {
            if (Directory.Exists(Path.Combine(baseDir, "build", "ninja-debug")) || File.Exists(Path.Combine(baseDir, "CMakeLists.txt")))
            {
                return baseDir;
            }
            baseDir = Path.GetDirectoryName(baseDir);
        }
        return startDir;
    }

    private static string FindNinjaExecutable()
    {
        string localWinget = Path.Combine(
            Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
            "Microsoft", "WinGet", "Packages");
        if (Directory.Exists(localWinget))
        {
            string? match = Directory.GetFiles(localWinget, "ninja.exe", SearchOption.AllDirectories).FirstOrDefault();
            if (!string.IsNullOrEmpty(match)) return match;
        }
        return "ninja";
    }

    private static void AppendEnvironmentPath(ProcessStartInfo info)
    {
        string machinePath = Environment.GetEnvironmentVariable("Path", EnvironmentVariableTarget.Machine) ?? "";
        string userPath = Environment.GetEnvironmentVariable("Path", EnvironmentVariableTarget.User) ?? "";
        string current = info.EnvironmentVariables["Path"] ?? "";
        info.EnvironmentVariables["Path"] = $"{current};{machinePath};{userPath}";
    }
}
