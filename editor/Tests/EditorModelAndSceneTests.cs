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
        string fpsScenePath = Path.Combine(tempWorkspace, "scenes", "fps_shooter_polygon.scene");
        Directory.CreateDirectory(Path.GetDirectoryName(fpsScenePath)!);
        SceneSerializer.SaveScene(fpsScene, fpsScenePath);
        var loadedFps = SceneSerializer.LoadScene(fpsScenePath);
        if (loadedFps == null || loadedFps.RootEntities.Count != fpsScene.RootEntities.Count)
            throw new InvalidOperationException("FPS scene roundtrip serialization mismatch.");
        Console.WriteLine($"[PASS] 4. 3D FPS Shooter & Polygon Scene serialized & verified ({loadedFps.RootEntities.Count} entities).");
    }
}
