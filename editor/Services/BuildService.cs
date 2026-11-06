using System.Diagnostics;
using System.IO;

namespace GameEngine.Editor.Services;

public sealed class BuildService
{
    public event Action<string>? LogReceived;
    public event Action<string>? StepChanged;

    public async Task<bool> BuildGameExecutableAsync(string workspaceRoot, string outputDir, string gameName = "MyGame", string targetPlatform = "windows-x64")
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
        Directory.CreateDirectory(outputDir);

        string srcExe = Path.Combine(buildDir, "engine_app.exe");
        if (!File.Exists(srcExe))
        {
            LogReceived?.Invoke($"[ERROR] Engine executable not found at {srcExe}");
            return false;
        }

        string engineRoot = ResolveEngineRoot(workspaceRoot);
        string dataDest = Path.Combine(outputDir, "data");
        string engineData = Path.Combine(engineRoot, "data");
        if (Directory.Exists(engineData)) CopyDirectory(engineData, dataDest);
        string projectData = Path.Combine(workspaceRoot, "data");
        if (Directory.Exists(projectData) && !string.Equals(projectData, engineData, StringComparison.OrdinalIgnoreCase))
            CopyDirectory(projectData, dataDest);
        LogReceived?.Invoke($"[PACKAGED] Copied VFS asset tree to {dataDest}");
        string userDest = Path.Combine(dataDest, "user");
        if (Directory.Exists(userDest))
        {
            foreach (var userFile in Directory.GetFiles(userDest)) File.Delete(userFile);
            foreach (var userSubDir in Directory.GetDirectories(userDest)) Directory.Delete(userSubDir, true);
        }
        else Directory.CreateDirectory(userDest);

        string manifestSrc = Path.Combine(workspaceRoot, "project.manifest");
        if (File.Exists(manifestSrc))
            File.Copy(manifestSrc, Path.Combine(outputDir, "project.manifest"), true);
        else
        {
            string defaultManifest = "{\n  \"ProjectName\": \"" + gameName + "\",\n  \"Author\": \"Developer\",\n  \"EngineVersion\": \"2.0.0\",\n  \"TargetFps\": 60,\n  \"WindowWidth\": 1280,\n  \"WindowHeight\": 720,\n  \"StartScene\": \"@scenes://main.scene\",\n  \"Is3DMode\": false,\n  \"VfsRoot\": \"data\"\n}\n";
            File.WriteAllText(Path.Combine(outputDir, "project.manifest"), defaultManifest);
        }

        if (targetPlatform == "wasm-web")
        {
            string htmlPath = ExportPresetService.GenerateWebAssemblyBundle(workspaceRoot, outputDir, gameName);
            LogReceived?.Invoke($"[WASM-WEB] Generated HTML5 + WebGL2 + WebAssembly bundle: {htmlPath}");
            return true;
        }
        if (targetPlatform == "android-apk")
        {
            string apkPath = ExportPresetService.GenerateAndroidApkBundle(workspaceRoot, outputDir, gameName, srcExe);
            LogReceived?.Invoke($"[ANDROID-APK] Packaged Android ARM64 APK archive: {apkPath}");
            return true;
        }
        if (targetPlatform is "linux-x64" or "macos-universal")
        {
            string outBin = ExportPresetService.GeneratePosixOrMacBundle(outputDir, gameName, targetPlatform, srcExe);
            LogReceived?.Invoke($"[POSIX/MAC] Packaged desktop target bundle: {outBin}");
            return true;
        }

        string destExe = Path.Combine(outputDir, $"{gameName}.exe");
        File.Copy(srcExe, destExe, true);
        LogReceived?.Invoke($"[COPIED] {destExe}");

        foreach (string staleModule in Directory.GetFiles(outputDir, "example_*.dll"))
            File.Delete(staleModule);

        string gameModule = gameName.Contains("Dungeon", StringComparison.OrdinalIgnoreCase)
            ? "example_dungeon.dll" : "example_fps.dll";
        foreach (string dllName in new[] { "engine.dll", gameModule, "SDL3.dll" })
        {
            string dllPath = Path.Combine(buildDir, dllName);
            if (!File.Exists(dllPath))
            {
                LogReceived?.Invoke($"[ERROR] Runtime dependency not found at {dllPath}");
                return false;
            }
            string destDll = Path.Combine(outputDir, dllName);
            File.Copy(dllPath, destDll, true);
            LogReceived?.Invoke($"[COPIED] {destDll}");
        }

        LogReceived?.Invoke($"[READY] Standalone Windows x64 executable created: {destExe}");
        return true;
    }

    private static void CopyDirectory(string sourceDir, string targetDir)
    {
        Directory.CreateDirectory(targetDir);
        foreach (var filePath in Directory.GetFiles(sourceDir))
            if (Path.GetFileName(filePath) != "editor_autosave.scene") File.Copy(filePath, Path.Combine(targetDir, Path.GetFileName(filePath)), true);
        foreach (var subDir in Directory.GetDirectories(sourceDir))
            if (Path.GetFileName(subDir) != "user") CopyDirectory(subDir, Path.Combine(targetDir, Path.GetFileName(subDir)));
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
