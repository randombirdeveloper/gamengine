using System.Diagnostics;
using System.IO;
using System.Text.Json;

namespace GameEngine.Editor.Services;

public sealed class BuildService
{
    public event Action<string>? LogReceived;
    public event Action<string>? StepChanged;

    public async Task<bool> BuildGameExecutableAsync(string workspaceRoot, string outputDir, string gameName = "HospitalFPS", string targetPlatform = "windows-x64")
    {
        LogReceived?.Invoke($"[BUILD] Starting compilation for {gameName} (Target: {targetPlatform})...");
        StepChanged?.Invoke($"Ninja C17 derleyicisi ({targetPlatform}) başlatılıyor...");

        string engineRoot = ResolveEngineRoot(workspaceRoot);
        string ninjaPath = FindNinjaExecutable();
        string buildDir = Path.Combine(engineRoot, "build", "ninja-release");

        if (!Directory.Exists(buildDir))
        {
            if (!await ConfigureReleaseAsync(engineRoot)) return false;
        }

        StepChanged?.Invoke("C17 ISO kaynak kodları ve SDL3 derleniyor...");

        var startInfo = new ProcessStartInfo
        {
            FileName = ninjaPath,
            Arguments = $"-C \"{buildDir}\"",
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

            LogReceived?.Invoke("[BUILD SUCCESS] C17 compilation finished successfully.");
            return PackageGameForPlatform(workspaceRoot, buildDir, outputDir, gameName, targetPlatform);
        }
        catch (Exception exception)
        {
            LogReceived?.Invoke($"[BUILD EXCEPTION] {exception.Message}");
            return false;
        }
    }

    private bool PackageGameForPlatform(string workspaceRoot, string buildDir, string outputDir, string gameName, string targetPlatform)
    {
        LogReceived?.Invoke($"[PACKAGE] Packaging {gameName} for platform '{targetPlatform}' into {outputDir}...");
        StepChanged?.Invoke($"Hedef platform ({targetPlatform}) paketi oluşturuluyor...");

        if (targetPlatform == "wasm-web")
        {
            LogReceived?.Invoke("[EXPERIMENTAL] WebAssembly target is experimental.");
            string htmlPath = ExportPresetService.GenerateWebAssemblyBundle(workspaceRoot, outputDir, gameName);
            LogReceived?.Invoke($"[WASM-WEB] Generated HTML5 bundle: {htmlPath}");
            return true;
        }
        if (targetPlatform == "android-apk")
        {
            LogReceived?.Invoke("[EXPERIMENTAL] Android APK target is experimental.");
            string srcExeTmp = Path.Combine(buildDir, "engine_app.exe");
            string apkPath = ExportPresetService.GenerateAndroidApkBundle(workspaceRoot, outputDir, gameName, srcExeTmp);
            LogReceived?.Invoke($"[ANDROID-APK] Packaged Android APK: {apkPath}");
            return true;
        }
        if (targetPlatform is "linux-x64" or "macos-universal")
        {
            LogReceived?.Invoke($"[EXPERIMENTAL] Platform '{targetPlatform}' is experimental.");
            string srcExeTmp = Path.Combine(buildDir, "engine_app.exe");
            string outBin = ExportPresetService.GeneratePosixOrMacBundle(outputDir, gameName, targetPlatform, srcExeTmp);
            LogReceived?.Invoke($"[POSIX/MAC] Packaged bundle: {outBin}");
            return true;
        }

        string stagingDir = Path.Combine(buildDir, $"staging_{gameName}");
        if (Directory.Exists(stagingDir)) Directory.Delete(stagingDir, true);
        Directory.CreateDirectory(stagingDir);

        string srcExe = Path.Combine(buildDir, "engine_app.exe");
        if (!File.Exists(srcExe))
        {
            LogReceived?.Invoke($"[ERROR] Engine executable not found at {srcExe}");
            return false;
        }

        string destExe = Path.Combine(stagingDir, $"{gameName}.exe");
        File.Copy(srcExe, destExe, true);

        string manifestPath = Path.Combine(workspaceRoot, "project.manifest");
        string moduleName = "example_fps";
        if (File.Exists(manifestPath))
        {
            File.Copy(manifestPath, Path.Combine(stagingDir, "project.manifest"), true);
            try
            {
                using var doc = JsonDocument.Parse(File.ReadAllText(manifestPath));
                if (doc.RootElement.TryGetProperty("GameModule", out var modProp))
                    moduleName = modProp.GetString() ?? "example_fps";
            }
            catch {}
        }

        foreach (string dllName in new[] { "engine.dll", $"{moduleName}.dll", "SDL3.dll" })
        {
            string dllPath = Path.Combine(buildDir, dllName);
            if (!File.Exists(dllPath))
            {
                LogReceived?.Invoke($"[ERROR] Runtime dependency not found at {dllPath}");
                return false;
            }
            File.Copy(dllPath, Path.Combine(stagingDir, dllName), true);
        }

        string engineRoot = ResolveEngineRoot(workspaceRoot);
        string stagingData = Path.Combine(stagingDir, "data");
        Directory.CreateDirectory(stagingData);

        string projectData = Path.Combine(workspaceRoot, "data");
        if (Directory.Exists(projectData)) CopyDirectory(projectData, stagingData);

        string engineData = Path.Combine(engineRoot, "data");
        if (Directory.Exists(engineData))
        {
            foreach (string sub in new[] { "shaders", "locales", "configs" })
            {
                string srcSub = Path.Combine(engineData, sub);
                string dstSub = Path.Combine(stagingData, sub);
                if (Directory.Exists(srcSub)) CopyDirectory(srcSub, dstSub);
            }
        }
        Directory.CreateDirectory(Path.Combine(stagingData, "user"));

        if (Directory.Exists(outputDir)) Directory.Delete(outputDir, true);
        string? parent = Path.GetDirectoryName(outputDir);
        if (!string.IsNullOrEmpty(parent)) Directory.CreateDirectory(parent);
        Directory.Move(stagingDir, outputDir);

        LogReceived?.Invoke($"[READY] Standalone Windows x64 executable created: {Path.Combine(outputDir, $"{gameName}.exe")}");
        return true;
    }

    private static void CopyDirectory(string sourceDir, string targetDir)
    {
        Directory.CreateDirectory(targetDir);
        foreach (var filePath in Directory.GetFiles(sourceDir))
        {
            string name = Path.GetFileName(filePath);
            if (name != "editor_autosave.scene" && !name.Contains("dungeon", StringComparison.OrdinalIgnoreCase))
                File.Copy(filePath, Path.Combine(targetDir, name), true);
        }
        foreach (var subDir in Directory.GetDirectories(sourceDir))
        {
            string name = Path.GetFileName(subDir);
            if (name != "user" && !name.Contains("dungeon", StringComparison.OrdinalIgnoreCase))
                CopyDirectory(subDir, Path.Combine(targetDir, name));
        }
    }

    private async Task<bool> ConfigureReleaseAsync(string engineRoot)
    {
        var start = new ProcessStartInfo("cmake")
        {
            WorkingDirectory = engineRoot, UseShellExecute = false, CreateNoWindow = true,
            RedirectStandardOutput = true, RedirectStandardError = true
        };
        start.ArgumentList.Add("--preset");
        start.ArgumentList.Add("ninja-release");
        AppendEnvironmentPath(start);
        using var process = Process.Start(start);
        if (process == null) return false;
        Task<string> output = process.StandardOutput.ReadToEndAsync();
        Task<string> errors = process.StandardError.ReadToEndAsync();
        await process.WaitForExitAsync();
        LogReceived?.Invoke(await output);
        LogReceived?.Invoke(await errors);
        return process.ExitCode == 0;
    }

    private static string ResolveEngineRoot(string startDir)
    {
        string? current = startDir;
        while (!string.IsNullOrEmpty(current))
        {
            if (Directory.Exists(Path.Combine(current, "build", "ninja-debug")) || File.Exists(Path.Combine(current, "CMakeLists.txt")))
                return current;
            current = Path.GetDirectoryName(current);
        }
        string? baseDir = AppDomain.CurrentDomain.BaseDirectory;
        while (!string.IsNullOrEmpty(baseDir))
        {
            if (Directory.Exists(Path.Combine(baseDir, "build", "ninja-debug")) || File.Exists(Path.Combine(baseDir, "CMakeLists.txt")))
                return baseDir;
            baseDir = Path.GetDirectoryName(baseDir);
        }
        return startDir;
    }

    private static string FindNinjaExecutable()
    {
        string localWinget = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "Microsoft", "WinGet", "Packages");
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
