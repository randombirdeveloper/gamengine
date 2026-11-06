using System.Diagnostics;
using System.IO;
using GameEngine.Editor.Services;

namespace GameEngine.Editor.Tests;

public static class EditorPackagingTests
{
    public static async Task<int> RunAsync(string engineRoot)
    {
        try
        {
            string destination = Path.Combine(engineRoot, "build", "fps-playable");
            var builder = new BuildService();
            builder.LogReceived += Console.WriteLine;
            if (!await builder.BuildGameExecutableAsync(engineRoot, destination, "HospitalFPS"))
                throw new InvalidOperationException("Windows package build failed.");
            foreach (string file in new[] { "HospitalFPS.exe", "SDL3.dll", "engine.dll", "example_fps.dll", "data/configs/fps_level.cfg",
                "data/configs/fps_renderer.cfg", "data/manifests/fps_assets.manifest", "data/assets/models/hospital_gurney.obj",
                "data/assets/models/fps_arms_ak47.obj", "data/assets/models/fps_p90.obj", "data/shaders/spirv/fps_mesh.vert.spv" })
                if (!File.Exists(Path.Combine(destination, file))) throw new FileNotFoundException("Packaged asset is missing.", file);
            if (File.Exists(Path.Combine(destination, "example_dungeon.dll")))
                throw new InvalidOperationException("HospitalFPS package contains the dungeon game module.");
            if (!Directory.Exists(Path.Combine(destination, "data", "user"))) throw new InvalidOperationException("Writable user directory is missing.");
            if (Directory.EnumerateFileSystemEntries(Path.Combine(destination, "data", "user")).Any())
                throw new InvalidOperationException("Package contains development user data.");
            if (File.Exists(Path.Combine(destination, "data", "scenes", "editor_autosave.scene")))
                throw new InvalidOperationException("Package contains the editor recovery scene.");
            var start = new ProcessStartInfo(Path.Combine(destination, "HospitalFPS.exe"))
            {
                WorkingDirectory = destination, UseShellExecute = false, CreateNoWindow = true
            };
            foreach (string argument in new[] { "--snapshot", "@user://packaged_validation.bmp", "--width", "1280", "--height", "720", "--variant", "5" })
                start.ArgumentList.Add(argument);
            using var process = Process.Start(start) ?? throw new InvalidOperationException("Packaged game did not start.");
            using var timeout = new CancellationTokenSource(TimeSpan.FromSeconds(45));
            try { await process.WaitForExitAsync(timeout.Token); }
            catch (OperationCanceledException) { process.Kill(true); throw new TimeoutException("Packaged game did not shut down."); }
            if (process.ExitCode != 0) throw new InvalidOperationException($"Packaged game exited with {process.ExitCode}.");
            string snapshot = Path.Combine(destination, "data", "user", "packaged_validation.bmp");
            if (!File.Exists(snapshot) || new FileInfo(snapshot).Length != 54 + 1280 * 720 * 4)
                throw new InvalidOperationException("Packaged GPU snapshot is missing or truncated.");
            File.Delete(snapshot);
            Console.WriteLine($"[PASS] Standalone Windows package, shader/model dependencies, writable user directory, and native GPU readback: {destination}");
            return 0;
        }
        catch (Exception exception) { Console.Error.WriteLine(exception); return 1; }
    }
}
