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

        string ninjaPath = FindNinjaExecutable();
        string buildDir = Path.Combine(workspaceRoot, "build", "ninja-debug");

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
            WorkingDirectory = workspaceRoot,
            RedirectStandardOutput = true,
            RedirectStandardError = true,
            UseShellExecute = false,
            CreateNoWindow = true
        };

        AppendEnvironmentPath(startInfo);

        try
        {
            using var process = new Process { StartInfo = startInfo };
            process.OutputDataReceived += (_, e) => { if (e.Data != null) LogReceived?.Invoke(e.Data); };
            process.ErrorDataReceived += (_, e) => { if (e.Data != null) LogReceived?.Invoke($"[STDERR] {e.Data}"); };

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
        catch (Exception ex)
        {
            LogReceived?.Invoke($"[BUILD EXCEPTION] {ex.Message}");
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

        string dataSrc = Path.Combine(workspaceRoot, "data");
        string dataDest = Path.Combine(outputDir, "data");
        if (Directory.Exists(dataSrc))
        {
            CopyDirectory(dataSrc, dataDest);
            LogReceived?.Invoke($"[PACKAGED] Copied asset data tree to {dataDest}");
        }

        LogReceived?.Invoke($"[READY] Standalone executable created: {destExe}");
        return true;
    }

    private static void CopyDirectory(string sourceDir, string targetDir)
    {
        Directory.CreateDirectory(targetDir);
        foreach (var file in Directory.GetFiles(sourceDir))
        {
            File.Copy(file, Path.Combine(targetDir, Path.GetFileName(file)), true);
        }
        foreach (var sub in Directory.GetDirectories(sourceDir))
        {
            CopyDirectory(sub, Path.Combine(targetDir, Path.GetFileName(sub)));
        }
    }

    private static string FindNinjaExecutable()
    {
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
