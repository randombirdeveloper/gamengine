using System.IO;
using GameEngine.Editor.Models;
using GameEngine.Editor.Services;
using GameEngine.Editor.Views;

namespace GameEngine.Editor.Tests;

public static class EditorModelAndSceneTests
{
    public static void RunAll(string tempWorkspace)
    {
        TestFloatParsing();
        TestModelLoading();
        TestGroundPlane();
        TestFpsSceneSerialization(tempWorkspace);
        TestTypedParityFixture(tempWorkspace);
    }

    private static void TestFloatParsing()
    {
        if (!InspectorView.TryParseFloatInvariant("12,75", out float commaVal) || Math.Abs(commaVal - 12.75f) > 0.001f)
            throw new InvalidOperationException($"Comma float parse failed: {commaVal}");
        if (!InspectorView.TryParseFloatInvariant("-45.5", out float dotVal) || Math.Abs(dotVal - (-45.5f)) > 0.001f)
            throw new InvalidOperationException($"Dot float parse failed: {dotVal}");
        if (InspectorView.TryParseFloatInvariant("invalid_num", out _))
            throw new InvalidOperationException("Invalid float string should return false");
        Console.WriteLine("[PASS] 1. InspectorView.TryParseFloatInvariant verified.");
    }

    private static void TestModelLoading()
    {
        string[] models = ["assault_rifle.obj", "enemy_bot.obj", "polygon_target.obj", "tactical_helmet.obj", "kevlar_armor.obj", "ammo_crate.obj"];
        foreach (string m in models)
        {
            var mesh = ModelLoaderService.GetOrLoadMesh($"@assets://models/{m}", "Custom");
            if (mesh == null || mesh.Vertices.Count < 8 || mesh.Faces.Count < 8)
                throw new InvalidOperationException($"Model {m} failed to load properly.");
            Console.WriteLine($"[PASS] 2. Loaded 3D model {m}: {mesh.Vertices.Count} vertices, {mesh.Faces.Count} faces.");
        }
    }

    private static void TestGroundPlane()
    {
        var plane = ModelLoaderService.GetOrLoadMesh("Plane", "Plane");
        if (plane.Vertices.Count != 81 || plane.Faces.Count != 128)
            throw new InvalidOperationException($"Subdivided plane expected 81v/128f, got {plane.Vertices.Count}v/{plane.Faces.Count}f");
        Console.WriteLine("[PASS] 3. Subdivided 8x8 ground plane verified (81 vertices, 128 faces).");
    }

    private static void TestFpsSceneSerialization(string tempWorkspace)
    {
        var fpsScene = FpsShooterBuilder.BuildFpsScene();
        var gurney1 = fpsScene.CreateEntity("HospitalGurney_Room0_A");
        gurney1.Transform.PositionX = -3.0f; gurney1.Transform.PositionZ = -18.0f;
        gurney1.Components.Add(new InteractableComponent { PersistentId = 200u, Role = "Gurney", ProfileId = "HospitalGurney", AssetId = "@assets://models/hospital_gurney.obj", PrimarySocketId = "gurney_lying", SecondarySocketId = "gurney_exit", RoomIndex = 0u, ReachDistance = 2.5f, LocalBoundsX = 2.1f, LocalBoundsY = 0.9f, LocalBoundsZ = 0.9f });
        gurney1.Components.Add(new GurneyComponent { LyingOffsetY = 1.05f, ExitPrimaryX = -1.2f, ExitSecondaryX = 1.2f });
        var gurney2 = fpsScene.CreateEntity("HospitalGurney_Room0_B");
        gurney2.Transform.PositionX = 3.0f; gurney2.Transform.PositionZ = -18.0f;
        gurney2.Components.Add(new InteractableComponent { PersistentId = 201u, Role = "Gurney", ProfileId = "HospitalGurney", AssetId = "@assets://models/hospital_gurney.obj", PrimarySocketId = "gurney_lying", SecondarySocketId = "gurney_exit", RoomIndex = 0u, ReachDistance = 2.5f });
        gurney2.Components.Add(new GurneyComponent { LyingOffsetY = 1.05f, ExitPrimaryX = -1.2f, ExitSecondaryX = 1.2f });
        string fpsScenePath = Path.Combine(tempWorkspace, "scenes", "fps_shooter_polygon.scene");
        Directory.CreateDirectory(Path.GetDirectoryName(fpsScenePath)!);
        SceneSerializer.SaveScene(fpsScene, fpsScenePath);
        var loadedFps = SceneSerializer.LoadScene(fpsScenePath);
        if (loadedFps == null || loadedFps.RootEntities.Count != fpsScene.RootEntities.Count)
            throw new InvalidOperationException("FPS scene roundtrip serialization mismatch.");
        int gurneyCount = loadedFps.RootEntities.Count(e => e.GetComponent<InteractableComponent>()?.Role == "Gurney" && e.GetComponent<GurneyComponent>() != null);
        int doorCount = loadedFps.RootEntities.Count(e => e.GetComponent<InteractableComponent>()?.Role == "Door" && e.GetComponent<HingeComponent>() != null);
        if (gurneyCount != 2 || doorCount != 3)
            throw new InvalidOperationException($"Expected 2 gurneys and 3 doors after roundtrip, got {gurneyCount} gurneys and {doorCount} doors.");
        var loadedBounds = loadedFps.RootEntities.First(e => e.Name == "HospitalGurney_Room0_A").GetComponent<InteractableComponent>();
        if (loadedBounds == null || loadedBounds.PersistentId != 200u || Math.Abs(loadedBounds.LocalBoundsX - 2.1f) > 0.001f || Math.Abs(loadedBounds.LocalBoundsY - 0.9f) > 0.001f || Math.Abs(loadedBounds.LocalBoundsZ - 0.9f) > 0.001f)
            throw new InvalidOperationException("FPS interaction identity or bounds roundtrip mismatch.");
        string diskScenesDir = Path.Combine(Directory.GetCurrentDirectory(), "data", "scenes");
        if (Directory.Exists(diskScenesDir))
        {
            SceneSerializer.SaveScene(FpsShooterBuilder.BuildFpsScene(), Path.Combine(diskScenesDir, "fps_shooter_polygon.scene"));
            SceneSerializer.SaveScene(FpsShooterBuilder.BuildFpsScene(), Path.Combine(diskScenesDir, "editor_autosave.scene"));
        }
        Console.WriteLine($"[PASS] 4. 3D FPS Shooter & Polygon Scene serialized & verified ({loadedFps.RootEntities.Count} entities).");
    }

    private static void TestTypedParityFixture(string tempWorkspace)
    {
        string sourcePath = Path.Combine(Directory.GetCurrentDirectory(), "data", "scenes", "fps_typed_scene_parity.scene");
        var source = SceneSerializer.LoadScene(sourcePath);
        if (source.RootEntities.Count != 1 || source.RootEntities[0].Children.Count != 6)
            throw new InvalidOperationException("Typed parity hierarchy mismatch.");
        string roundtripPath = Path.Combine(tempWorkspace, "scenes", "fps_typed_scene_parity.scene");
        SceneSerializer.SaveScene(source, roundtripPath);
        var loaded = SceneSerializer.LoadScene(roundtripPath);
        var interactions = loaded.RootEntities[0].Children.Select(e => e.GetComponent<InteractableComponent>()).Where(c => c != null).Cast<InteractableComponent>().ToList();
        if (interactions.Count(c => c.Role == "Door") != 2 || interactions.Count(c => c.Role == "Fridge") != 2 || interactions.Count(c => c.Role == "Gurney") != 2)
            throw new InvalidOperationException("Typed parity role digest mismatch.");
        var disabled = interactions.Single(c => c.PersistentId == 16777218u);
        if (disabled.IsEnabled || Math.Abs(disabled.ReachDistance - 3.5f) > 0.001f || Math.Abs(disabled.LocalBoundsX - 1.1f) > 0.001f || disabled.PrimarySocketId != "fridge_handle")
            throw new InvalidOperationException("Typed parity field digest mismatch.");
        Console.WriteLine("[PASS] 5. Shared C# and native typed scene parity fixture verified.");
    }
}
