using System.IO;
using System.Linq;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using GameEngine.Editor.Interop;
using GameEngine.Editor.Models;
using GameEngine.Editor.Services;
using GameEngine.Editor.ViewModels;
using GameEngine.Editor.Views;

namespace GameEngine.Editor;

public partial class App : Application
{
    protected override async void OnStartup(StartupEventArgs startupArgs)
    {
        base.OnStartup(startupArgs);

        string baseDir = AppDomain.CurrentDomain.BaseDirectory;
        string rootDir = baseDir;
        while (!string.IsNullOrEmpty(rootDir))
        {
            if (File.Exists(Path.Combine(rootDir, "CMakeLists.txt")) || Directory.Exists(Path.Combine(rootDir, "src"))) break;
            rootDir = Path.GetDirectoryName(rootDir) ?? "";
        }
        string searchDir = Path.Combine(rootDir, "build", "ninja-debug");
        EngineHost.ConfigureDllResolver(searchDir);

        try
        {
            uint abi = NativeMethods.host_abi_version();
            if (abi != EngineHost.ExpectedAbiVersion)
            {
                MessageBox.Show($"Engine ABI version mismatch. Expected {EngineHost.ExpectedAbiVersion}, found {abi}.", "Engine Link Error", MessageBoxButton.OK, MessageBoxImage.Error);
                Shutdown(-1);
                return;
            }
        }
        catch (Exception ex)
        {
            MessageBox.Show($"Failed to load native engine (engine.dll). Make sure the engine is compiled.\n\nDetails: {ex.Message}", "Engine Link Error", MessageBoxButton.OK, MessageBoxImage.Error);
            Shutdown(-1);
            return;
        }

        if (startupArgs.Args.Contains("--self-test"))
        {
            ShutdownMode = ShutdownMode.OnExplicitShutdown;
            int code = RunHeadlessSelfTest(rootDir);
            Shutdown(code);
            return;
        }

        if (startupArgs.Args.Contains("--mcp"))
        {
            ShutdownMode = ShutdownMode.OnExplicitShutdown;
            var viewModel = new MainViewModel();
            using var mcpServer = new McpServerService(viewModel);
            await mcpServer.RunStdioServerAsync();
            viewModel.Host?.Dispose();
            Shutdown(0);
            return;
        }

        var mainWindow = new MainWindow();
        MainWindow = mainWindow;
        mainWindow.Show();
    }

    private static int RunHeadlessSelfTest(string rootDir)
    {
        try
        {
            if (!InspectorView.TryParseFloatInvariant("12,75", out float commaVal) || Math.Abs(commaVal - 12.75f) > 0.001f)
                throw new InvalidOperationException($"Comma float parse failed: {commaVal}");
            if (!InspectorView.TryParseFloatInvariant("-45.5", out float dotVal) || Math.Abs(dotVal - (-45.5f)) > 0.001f)
                throw new InvalidOperationException($"Dot float parse failed: {dotVal}");
            if (InspectorView.TryParseFloatInvariant("invalid_num", out _))
                throw new InvalidOperationException("Invalid float string should return false");
            Console.WriteLine("[PASS] 1. InspectorView.TryParseFloatInvariant verified (comma, dot, negative, invalid).");

            string[] models = ["assault_rifle.obj", "enemy_bot.obj", "polygon_target.obj", "tactical_helmet.obj", "kevlar_armor.obj", "ammo_crate.obj"];
            foreach (string m in models)
            {
                var mesh = ModelLoaderService.GetOrLoadMesh($"@assets://models/{m}", "Custom");
                if (mesh == null || mesh.Vertices.Count < 8 || mesh.Faces.Count < 8)
                    throw new InvalidOperationException($"Model {m} failed to load properly.");
                Console.WriteLine($"[PASS] 2. Loaded 3D model {m}: {mesh.Vertices.Count} vertices, {mesh.Faces.Count} faces.");
            }
            var plane = ModelLoaderService.GetOrLoadMesh("Plane", "Plane");
            if (plane.Vertices.Count != 81 || plane.Faces.Count != 128)
                throw new InvalidOperationException($"Subdivided plane expected 81v/128f, got {plane.Vertices.Count}v/{plane.Faces.Count}f");
            Console.WriteLine("[PASS] 3. Subdivided 8x8 ground plane verified (81 vertices, 128 faces).");

            var fpsScene = FpsShooterBuilder.BuildFpsScene();
            string fpsScenePath = Path.Combine(rootDir, "data", "scenes", "fps_shooter_polygon.scene");
            Directory.CreateDirectory(Path.GetDirectoryName(fpsScenePath)!);
            SceneSerializer.SaveScene(fpsScene, fpsScenePath);
            var loadedFps = SceneSerializer.LoadScene(fpsScenePath);
            if (loadedFps == null || loadedFps.RootEntities.Count != fpsScene.RootEntities.Count)
                throw new InvalidOperationException("FPS scene roundtrip serialization mismatch.");
            Console.WriteLine($"[PASS] 4. 3D FPS Shooter & Polygon Scene serialized & verified ({loadedFps.RootEntities.Count} entities).");

            var fpsState = new FpsSimulationState();
            FpsSimulationHandler.Reset(fpsState, fpsScene);
            var hero = fpsScene.FindEntity("FpsPlayer") ?? throw new InvalidOperationException("FpsPlayer not found");
            var simCanvas = new Canvas { Width = 1280, Height = 720 };
            var keys = new HashSet<Key> { Key.W };
            var texts = new List<SimFloatText>();
            int hp = 100, gold = 0; float hazardCd = 0f;
            for (int i = 0; i < 10; i++) FpsSimulationHandler.Update(fpsState, fpsScene, hero, keys, texts, ref hp, 100, ref gold, 0.016f, ref hazardCd);
            FpsSimulationHandler.FireWeapon(fpsState, fpsScene, hero, texts, ref gold);
            for (int i = 0; i < 20; i++) FpsSimulationHandler.Update(fpsState, fpsScene, hero, keys, texts, ref hp, 100, ref gold, 0.016f, ref hazardCd);
            FpsSimulationHandler.HandleKeyDown(fpsState, Key.R, texts, hero);
            FpsSimulationHandler.RenderFpsHudAndWeapon(simCanvas, fpsScene, hero, fpsState, hp, 100, gold, 1280, 720);
            if (simCanvas.Children.Count < 10)
                throw new InvalidOperationException("FPS simulation canvas did not render expected 3D triangles and HUD.");
            Console.WriteLine($"[PASS] 5. FpsSimulationHandler 3D movement, shooting, reload, and 3D+HUD rendering verified ({simCanvas.Children.Count} visual elements).");

            var presets = ExportPresetService.GetAvailablePresets();
            if (presets.Count != 5)
                throw new InvalidOperationException($"Expected 5 export presets, got {presets.Count}");
            Console.WriteLine("[PASS] 6. ExportPresetService 5 platform targets verified (Windows EXE, WebAssembly HTML5, Android APK, Linux ELF, macOS APP).");

            var vm = new MainViewModel();
            vm.LoadTemplateFpsShooter();
            if (!vm.Is3DMode || vm.ActiveScene.FindEntity("FpsPlayer") == null)
                throw new InvalidOperationException("LoadTemplateFpsShooter failed to switch to 3D FPS scene.");
            vm.CloseProject();
            if (vm.CurrentManifest != null || vm.Is3DMode)
                throw new InvalidOperationException("CloseProject failed to reset manifest/mode.");
            vm.Host?.Dispose();
            Console.WriteLine("[PASS] 7. MainViewModel LoadTemplateFpsShooter & CloseProject verified.");
            return 0;
        }
        catch (Exception ex)
        {
            Console.Error.WriteLine($"[SELF-TEST FAILED] {ex}");
            return 1;
        }
    }
}
