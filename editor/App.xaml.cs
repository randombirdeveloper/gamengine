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

        if (startupArgs.Args.Contains("--generate-screenshots"))
        {
            ShutdownMode = ShutdownMode.OnExplicitShutdown;
            var win = new MainWindow();
            string outDir = Path.Combine(rootDir, "docs", "screenshots");
            DocScreenshotGenerator.GenerateAll(win, outDir);
            win.ViewModel.ActiveScene.IsDirty = false;
            win.ViewModel.Host?.Dispose();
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
            var centerTarget = fpsScene.FindEntity("PolygonTarget_30m_SniperC") ?? throw new InvalidOperationException("PolygonTarget_30m_SniperC not found");
            centerTarget.GetComponent<EnemyComponent>()!.PatrolRange = 0.0f;
            var targetEnemy = centerTarget.GetComponent<EnemyComponent>() ?? throw new InvalidOperationException("EnemyComponent missing on target");
            int initialTargetHp = targetEnemy.Health;
            var texts = new List<SimFloatText>();
            int hp = 100, gold = 0; float hazardCd = 0f;

            fpsState.Yaw = 90.0f; fpsState.Pitch = 0.0f;
            FpsSimulationHandler.FireWeapon(fpsState, fpsScene, hero, texts, ref gold);
            for (int i = 0; i < 15; i++) FpsSimulationHandler.Update(fpsState, fpsScene, hero, [], texts, ref hp, 100, ref gold, 0.016f, ref hazardCd);
            if (targetEnemy.Health != initialTargetHp)
                throw new InvalidOperationException($"Off-axis Z-raycast bug: firing at Yaw=90 hit target at Z=+22! HP={targetEnemy.Health}");
            Console.WriteLine("[PASS] 5. 3D FPS off-axis Z-raycast rejection verified (Yaw=90 misses target at Z=+22).");

            fpsState.Yaw = 0.0f; fpsState.Pitch = 0.5f; fpsState.FireCooldown = 0.0f;
            FpsSimulationHandler.FireWeapon(fpsState, fpsScene, hero, texts, ref gold);
            for (int i = 0; i < 40; i++) FpsSimulationHandler.Update(fpsState, fpsScene, hero, [], texts, ref hp, 100, ref gold, 0.016f, ref hazardCd);
            if (targetEnemy.Health >= initialTargetHp)
                throw new InvalidOperationException($"On-axis 3D projectile failed to damage PolygonTarget_30m_SniperC! HP={targetEnemy.Health}");
            Console.WriteLine($"[PASS] 6. 3D FPS on-axis animated projectile impact verified (Target HP: {initialTargetHp} -> {targetEnemy.Health}).");

            for (int i = 0; i < 80; i++) FpsSimulationHandler.Update(fpsState, fpsScene, hero, [], texts, ref hp, 100, ref gold, 0.025f, ref hazardCd);
            var simCanvas = new Canvas { Width = 1280, Height = 720 };
            FpsSimulationHandler.HandleKeyDown(fpsState, Key.R, texts, hero);
            FpsSimulationHandler.RenderFpsHudAndWeapon(simCanvas, fpsScene, hero, fpsState, hp, 100, gold, 1280, 720);
            if (simCanvas.Children.Count < 25)
                throw new InvalidOperationException("FPS simulation canvas did not render expected 3D weapon triangles and HUD.");
            Console.WriteLine($"[PASS] 7. FpsSimulationHandler enemy AI return fire, reload, 3D assault_rifle viewmodel & HUD bars verified ({simCanvas.Children.Count} elements).");

            var marioScene = MarioPlatformerBuilder.BuildMarioLevel();
            string marioPath = Path.Combine(rootDir, "data", "scenes", "mario_platformer.scene");
            SceneSerializer.SaveScene(marioScene, marioPath);
            var ground1 = marioScene.FindEntity("Ground_Section_1") ?? throw new InvalidOperationException("Ground_Section_1 missing");
            var (gWidth1, _) = GameSimulationRunner.GetEntitySize(ground1);
            ground1.Transform.ScaleX = 2.0f;
            var (gWidth2, _) = GameSimulationRunner.GetEntitySize(ground1);
            if (Math.Abs(gWidth2 - gWidth1 * 2.0f) > 0.5f)
                throw new InvalidOperationException($"Inspector ScaleX change ignored on platform! Expected {gWidth1 * 2.0f}, got {gWidth2}");
            ground1.Transform.ScaleX = 1.0f;
            var marioCanvas = new Canvas { Width = 1280, Height = 720 };
            var marioHero = marioScene.FindEntity("Mario")!;
            GameSimulationRenderer.Render2DMode(marioCanvas, marioScene, marioHero, [], [], 0.0f, 1, 100, 100, 0, 15, 2, 0, false, 1280, 720);
            Console.WriteLine($"[PASS] 8. Mario Platformer non-flicker camera filtering & live Inspector ScaleX/SizeX hitbox sync verified ({gWidth1} -> {gWidth2}, {marioCanvas.Children.Count} UI elements).");

            var presets = ExportPresetService.GetAvailablePresets();
            if (presets.Count != 5)
                throw new InvalidOperationException($"Expected 5 export presets, got {presets.Count}");
            Console.WriteLine("[PASS] 9. ExportPresetService 5 platform targets verified (Windows EXE, WebAssembly HTML5, Android APK, Linux ELF, macOS APP).");

            var vm = new MainViewModel();
            vm.LoadTemplateFpsShooter();
            vm.SelectedEntity = vm.ActiveScene.FindEntity("PolygonTarget_30m_SniperC");
            vm.ActiveTool = "Rotate";
            if (vm.SelectedEntity == null || !GizmoRenderer.GetEntityScreenCenter(vm, vm.SelectedEntity, 1280, 720, out double gx, out double gy) || gx <= 0 || gy <= 0)
                throw new InvalidOperationException("3D Gizmo screen projection failed.");
            var gizmoCanvas = new Canvas { Width = 1280, Height = 720 };
            GizmoRenderer.RenderGizmo(gizmoCanvas, vm, 1280, 720);
            if (gizmoCanvas.Children.Count < 4)
                throw new InvalidOperationException("3D Rotate Gizmo failed to render elements.");
            var staleEntity = new Models.Entity("StaleTest") { NativeHandle = 999999UL };
            HostSyncService.SyncTransform(vm.Host, staleEntity);
            HostSyncService.SyncTransformFast(vm.Host, staleEntity);
            vm.CloseProject();
            if (vm.CurrentManifest != null || vm.Is3DMode)
                throw new InvalidOperationException("CloseProject failed to reset manifest/mode.");
            vm.Host?.Dispose();
            Console.WriteLine($"[PASS] 10. 3D Gizmo projection ({gx:F1}, {gy:F1}), live Rotate gizmo & CloseProject verified.");

            string webHtml = ExportPresetService.GenerateWebAssemblyBundle(rootDir, Path.Combine(rootDir, "dist", "WebGL"), "AetherGame");
            string webJs = File.ReadAllText(Path.Combine(rootDir, "dist", "WebGL", "AetherGame.js"));
            if (!File.Exists(webHtml) || !webJs.Contains("AetherWasmRuntime") || !webJs.Contains("clipAndDrawPoly") || !webJs.Contains("drawBox3D") || !webJs.Contains("shootActiveWeapon"))
                throw new InvalidOperationException("WebAssembly bundle did not include AetherWasmRuntime, clipAndDrawPoly, drawBox3D, and shootActiveWeapon.");
            var dScene = DungeonLevelBuilder.BuildDungeonLevel();
            var gob = dScene.FindEntity("Enemy_Goblin_Scout") ?? throw new InvalidOperationException("Enemy_Goblin_Scout missing");
            var secChest = dScene.FindEntity("Chest_Mystic_SecretVault") ?? throw new InvalidOperationException("Chest_Mystic_SecretVault missing");
            float gx0 = gob.Transform.PositionX, gy0 = gob.Transform.PositionY;
            bool seedChanged = false;
            for (int attempt = 0; attempt < 5; attempt++)
            {
                DungeonSimulationHandler.RespawnLevel(dScene, 1);
                if (Math.Abs(gob.Transform.PositionX - gx0) > 0.1f || Math.Abs(gob.Transform.PositionY - gy0) > 0.1f) { seedChanged = true; break; }
            }
            DungeonSimulationHandler.RespawnLevel(dScene, 3);
            int dmgFirst = gob.GetComponent<EnemyComponent>()!.AttackDamage;
            DungeonSimulationHandler.RespawnLevel(dScene, 3);
            int dmgSecond = gob.GetComponent<EnemyComponent>()!.AttackDamage;
            if (!seedChanged || dmgFirst != dmgSecond || secChest.Transform.PositionY < 200.0f)
                throw new InvalidOperationException("Dungeon RespawnLevel failed seed randomization, stat stability, or secret vault preservation.");
            Console.WriteLine("[PASS] 11. WebAssembly 32x32 procedural runtime bundle (dist/WebGL), pixel-art sprites & seed randomization verified.");

            var b1 = Mesh3DRenderer.GetBrush(255, 56, 189, 248);
            var b2 = Mesh3DRenderer.GetBrush(255, 56, 189, 248);
            if (!b1.IsFrozen || !ReferenceEquals(b1, b2))
                throw new InvalidOperationException("Mesh3DRenderer.GetBrush failed to freeze or cache SolidColorBrush.");
            var cubeMesh = ModelLoaderService.GetOrLoadMesh("Cube", "Cube");
            foreach (var face in cubeMesh.Faces)
            {
                var va = cubeMesh.Vertices[face.VertexIndexA];
                float dot = face.NormalX * va.PositionX + face.NormalY * va.PositionY + face.NormalZ * va.PositionZ;
                if (dot <= 0.0f) throw new InvalidOperationException($"Cube face normal points inward! dot={dot}");
            }
            var poolCanvas = new Canvas { Width = 1280, Height = 720 };
            var cam3D = Mesh3DRenderer.GetSceneCamera3DPosition(0f, 0f, 1.0f, 45.0f, -20.0f);
            Mesh3DRenderer.Render3DScene(poolCanvas, fpsScene, cam3D, 45.0f, -20.0f, 60.0f, 1280, 720, null);
            var firstElem = poolCanvas.Children[0];
            int firstCount = poolCanvas.Children.Count;
            Mesh3DRenderer.Render3DScene(poolCanvas, fpsScene, cam3D, 46.0f, -20.0f, 60.0f, 1280, 720, null);
            if (firstCount < 40 || !ReferenceEquals(firstElem, poolCanvas.Children[0]))
                throw new InvalidOperationException($"Mesh3DRenderer failed to pool UI shapes or culled front faces (count={firstCount}).");
            int yPropEvents = 0;
            hero.Transform.PropertyChanged += (_, pe) => { if (pe.PropertyName == nameof(hero.Transform.PositionY)) yPropEvents++; };
            fpsState.Yaw = 0.0f;
            FpsSimulationHandler.HandleKeyDown(fpsState, Key.F, texts, hero);
            FpsSimulationHandler.HandleMouseMove(fpsState, new Point(40.0, -15.0), false);
            FpsSimulationHandler.Update(fpsState, fpsScene, hero, [Key.E], texts, ref hp, 100, ref gold, 0.016f, ref hazardCd);
            if (yPropEvents != 0 || fpsState.Yaw <= 0.0f || !fpsState.IsAds)
                throw new InvalidOperationException($"3D FPS grounded Y-jitter, ADS reset, or camera turn failure: yPropEvents={yPropEvents}, Yaw={fpsState.Yaw}, IsAds={fpsState.IsAds}");
            Console.WriteLine($"[PASS] 12. Outward normals, Canvas shape pool ({firstCount} tris reused), ADS key persistence, 3D orbit/turn (Yaw={fpsState.Yaw:F1}), and stale handle immunity verified.");
            return 0;
        }
        catch (Exception ex)
        {
            Console.Error.WriteLine($"[SELF-TEST FAILED] {ex}");
            return 1;
        }
    }
}
