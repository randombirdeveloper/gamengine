using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using GameEngine.Editor.Models;
using GameEngine.Editor.Services;
using GameEngine.Editor.ViewModels;
using GameEngine.Editor.Views;

namespace GameEngine.Editor.Tests;

public static class EditorExportAndGizmoTests
{
    public static void RunAll(string rootDir, string tempWorkspace)
    {
        TestExportPresets();
        TestGizmoAndHostSync();
        TestWebAssemblyBundleAndDungeon(rootDir, tempWorkspace);
        TestNormalsAndShapePool();
    }

    private static void TestExportPresets()
    {
        var presets = ExportPresetService.GetAvailablePresets();
        if (presets.Count != 5)
        {
            throw new InvalidOperationException($"Expected 5 export presets, got {presets.Count}");
        }
        Console.WriteLine("[PASS] 9. ExportPresetService 5 platform targets verified.");
    }

    private static void TestGizmoAndHostSync()
    {
        var vm = new MainViewModel();
        vm.LoadTemplateFpsShooter();
        vm.SelectedEntity = vm.ActiveScene.FindEntity("PolygonTarget_30m_SniperC");
        vm.ActiveTool = "Rotate";
        double gx = 0, gy = 0;
        if (vm.SelectedEntity == null || !GizmoRenderer.GetEntityScreenCenter(vm, vm.SelectedEntity, 1280, 720, out gx, out gy) || gx <= 0 || gy <= 0)
        {
            throw new InvalidOperationException("3D Gizmo screen projection failed.");
        }
        var gizmoCanvas = new Canvas { Width = 1280, Height = 720 };
        GizmoRenderer.RenderGizmo(gizmoCanvas, vm, 1280, 720);
        if (gizmoCanvas.Children.Count < 4)
        {
            throw new InvalidOperationException("3D Rotate Gizmo failed to render elements.");
        }
        var staleEntity = new Entity("StaleTest") { NativeHandle = 999999UL };
        HostSyncService.SyncTransform(vm.Host, staleEntity);
        HostSyncService.SyncTransformFast(vm.Host, staleEntity);
        vm.CloseProject();
        if (vm.CurrentManifest != null || vm.Is3DMode)
        {
            throw new InvalidOperationException("CloseProject failed to reset manifest/mode.");
        }
        vm.Host?.Dispose();
        Console.WriteLine($"[PASS] 10. 3D Gizmo projection ({gx:F1}, {gy:F1}), live Rotate gizmo & CloseProject verified.");
    }

    private static void TestWebAssemblyBundleAndDungeon(string rootDir, string tempWorkspace)
    {
        string outWebDir = Path.Combine(tempWorkspace, "dist", "WebGL");
        string webHtml = ExportPresetService.GenerateWebAssemblyBundle(rootDir, outWebDir, "AetherGame");
        string webJs = File.ReadAllText(Path.Combine(outWebDir, "AetherGame.js"));
        if (!File.Exists(webHtml) || !webJs.Contains("AetherWasmRuntime") || !webJs.Contains("clipAndDrawPoly") || !webJs.Contains("drawBox3D") || !webJs.Contains("shootActiveWeapon"))
        {
            throw new InvalidOperationException("WebAssembly bundle did not include expected runtime functions.");
        }
        var dScene = DungeonLevelBuilder.BuildDungeonLevel();
        var gob = dScene.FindEntity("Enemy_Goblin_Scout") ?? throw new InvalidOperationException("Enemy_Goblin_Scout missing");
        var secChest = dScene.FindEntity("Chest_Mystic_SecretVault") ?? throw new InvalidOperationException("Chest_Mystic_SecretVault missing");
        float gx0 = gob.Transform.PositionX, gy0 = gob.Transform.PositionY;
        bool seedChanged = false;
        for (int attempt = 0; attempt < 5; attempt++)
        {
            DungeonSimulationHandler.RespawnLevel(dScene, 1);
            if (Math.Abs(gob.Transform.PositionX - gx0) > 0.1f || Math.Abs(gob.Transform.PositionY - gy0) > 0.1f)
            {
                seedChanged = true;
                break;
            }
        }
        DungeonSimulationHandler.RespawnLevel(dScene, 3);
        int dmgFirst = gob.GetComponent<EnemyComponent>()!.AttackDamage;
        DungeonSimulationHandler.RespawnLevel(dScene, 3);
        int dmgSecond = gob.GetComponent<EnemyComponent>()!.AttackDamage;
        if (!seedChanged || dmgFirst != dmgSecond || secChest.Transform.PositionY < 200.0f)
        {
            throw new InvalidOperationException("Dungeon RespawnLevel failed seed randomization, stat stability, or secret vault preservation.");
        }
        Console.WriteLine("[PASS] 11. WebAssembly 32x32 procedural runtime bundle in temp workspace verified.");
    }

    private static void TestNormalsAndShapePool()
    {
        var b1 = Mesh3DRenderer.GetBrush(255, 56, 189, 248);
        var b2 = Mesh3DRenderer.GetBrush(255, 56, 189, 248);
        if (!b1.IsFrozen || !ReferenceEquals(b1, b2))
        {
            throw new InvalidOperationException("Mesh3DRenderer.GetBrush failed to freeze or cache SolidColorBrush.");
        }
        var cubeMesh = ModelLoaderService.GetOrLoadMesh("Cube", "Cube");
        foreach (var face in cubeMesh.Faces)
        {
            var va = cubeMesh.Vertices[face.VertexIndexA];
            float dot = face.NormalX * va.PositionX + face.NormalY * va.PositionY + face.NormalZ * va.PositionZ;
            if (dot <= 0.0f)
            {
                throw new InvalidOperationException($"Cube face normal points inward! dot={dot}");
            }
        }
        var fpsScene = FpsShooterBuilder.BuildFpsScene();
        var poolCanvas = new Canvas { Width = 1280, Height = 720 };
        var cam3D = Mesh3DRenderer.GetSceneCamera3DPosition(0f, 0f, 1.0f, 45.0f, -20.0f);
        Mesh3DRenderer.Render3DScene(poolCanvas, fpsScene, cam3D, 45.0f, -20.0f, 60.0f, 1280, 720, null);
        var firstElem = poolCanvas.Children[0];
        int firstCount = poolCanvas.Children.Count;
        Mesh3DRenderer.Render3DScene(poolCanvas, fpsScene, cam3D, 46.0f, -20.0f, 60.0f, 1280, 720, null);
        if (firstCount < 40 || !ReferenceEquals(firstElem, poolCanvas.Children[0]))
        {
            throw new InvalidOperationException($"Mesh3DRenderer failed to pool UI shapes or culled front faces (count={firstCount}).");
        }
        var hero = fpsScene.FindEntity("FpsPlayer") ?? throw new InvalidOperationException("FpsPlayer not found");
        int yPropEvents = 0;
        hero.Transform.PropertyChanged += (_, pe) => { if (pe.PropertyName == nameof(hero.Transform.PositionY)) yPropEvents++; };
        var fpsState = new FpsSimulationState { Yaw = 0.0f };
        FpsSimulationHandler.Reset(fpsState, fpsScene);
        var texts = new List<SimFloatText>();
        int hp = 100, gold = 0;
        float hazardCd = 0f;
        FpsSimulationHandler.HandleKeyDown(fpsState, Key.F, texts, hero);
        FpsSimulationHandler.HandleMouseMove(fpsState, new Point(40.0, -15.0), false);
        FpsSimulationHandler.Update(fpsState, fpsScene, hero, [Key.E], texts, ref hp, 100, ref gold, 0.016f, ref hazardCd);
        if (yPropEvents != 0 || fpsState.Yaw <= 0.0f || !fpsState.IsAds)
        {
            throw new InvalidOperationException($"3D FPS grounded Y-jitter, ADS reset, or camera turn failure: yPropEvents={yPropEvents}, Yaw={fpsState.Yaw}, IsAds={fpsState.IsAds}");
        }
        Console.WriteLine($"[PASS] 12. Outward normals, Canvas shape pool ({firstCount} tris reused), ADS key persistence, 3D orbit/turn verified.");
    }
}
