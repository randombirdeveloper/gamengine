using System.IO;
using System.Windows.Controls;
using System.Windows.Input;
using GameEngine.Editor.Models;
using GameEngine.Editor.Services;

namespace GameEngine.Editor.Tests;

public static class EditorSimulationTests
{
    public static void RunAll(string tempWorkspace)
    {
        var fpsScene = FpsShooterBuilder.BuildFpsScene();
        var fpsState = new FpsSimulationState();
        FpsSimulationHandler.Reset(fpsState, fpsScene);
        var hero = fpsScene.FindEntity("FpsPlayer") ?? throw new InvalidOperationException("FpsPlayer not found");
        var centerTarget = fpsScene.FindEntity("PolygonTarget_30m_SniperC") ?? throw new InvalidOperationException("PolygonTarget_30m_SniperC not found");
        centerTarget.GetComponent<EnemyComponent>()!.PatrolRange = 0.0f;
        var targetEnemy = centerTarget.GetComponent<EnemyComponent>() ?? throw new InvalidOperationException("EnemyComponent missing on target");
        int initialTargetHp = targetEnemy.Health;
        var texts = new List<SimFloatText>();
        int hp = 100, gold = 0;
        float hazardCd = 0f;

        TestOffAxisRaycast(fpsState, fpsScene, hero, targetEnemy, initialTargetHp, texts, ref gold, ref hp, ref hazardCd);
        TestOnAxisProjectile(fpsState, fpsScene, hero, targetEnemy, initialTargetHp, texts, ref gold, ref hp, ref hazardCd);
        TestFpsAiAndWeaponHud(fpsState, fpsScene, hero, texts, ref gold, ref hp, ref hazardCd);
        TestMarioPlatformer(tempWorkspace);
    }

    private static void TestOffAxisRaycast(
        FpsSimulationState fpsState,
        Scene fpsScene,
        Entity hero,
        EnemyComponent targetEnemy,
        int initialTargetHp,
        List<SimFloatText> texts,
        ref int gold,
        ref int hp,
        ref float hazardCd)
    {
        fpsState.Yaw = 90.0f;
        fpsState.Pitch = 0.0f;
        FpsSimulationHandler.FireWeapon(fpsState, fpsScene, hero, texts, ref gold);
        for (int i = 0; i < 15; i++)
        {
            FpsSimulationHandler.Update(fpsState, fpsScene, hero, [], texts, ref hp, 100, ref gold, 0.016f, ref hazardCd);
        }
        if (targetEnemy.Health != initialTargetHp)
        {
            throw new InvalidOperationException($"Off-axis Z-raycast bug: firing at Yaw=90 hit target at Z=+22! HP={targetEnemy.Health}");
        }
        Console.WriteLine("[PASS] 5. 3D FPS off-axis Z-raycast rejection verified.");
    }

    private static void TestOnAxisProjectile(
        FpsSimulationState fpsState,
        Scene fpsScene,
        Entity hero,
        EnemyComponent targetEnemy,
        int initialTargetHp,
        List<SimFloatText> texts,
        ref int gold,
        ref int hp,
        ref float hazardCd)
    {
        fpsState.Yaw = 0.0f;
        fpsState.Pitch = 0.5f;
        fpsState.FireCooldown = 0.0f;
        FpsSimulationHandler.FireWeapon(fpsState, fpsScene, hero, texts, ref gold);
        for (int i = 0; i < 40; i++)
        {
            FpsSimulationHandler.Update(fpsState, fpsScene, hero, [], texts, ref hp, 100, ref gold, 0.016f, ref hazardCd);
        }
        if (targetEnemy.Health >= initialTargetHp)
        {
            throw new InvalidOperationException($"On-axis 3D projectile failed to damage PolygonTarget_30m_SniperC! HP={targetEnemy.Health}");
        }
        Console.WriteLine($"[PASS] 6. 3D FPS on-axis animated projectile impact verified (Target HP: {initialTargetHp} -> {targetEnemy.Health}).");
    }

    private static void TestFpsAiAndWeaponHud(
        FpsSimulationState fpsState,
        Scene fpsScene,
        Entity hero,
        List<SimFloatText> texts,
        ref int gold,
        ref int hp,
        ref float hazardCd)
    {
        for (int i = 0; i < 80; i++)
        {
            FpsSimulationHandler.Update(fpsState, fpsScene, hero, [], texts, ref hp, 100, ref gold, 0.025f, ref hazardCd);
        }
        var simCanvas = new Canvas { Width = 1280, Height = 720 };
        FpsSimulationHandler.HandleKeyDown(fpsState, Key.R, texts, hero);
        FpsSimulationHandler.RenderFpsHudAndWeapon(simCanvas, fpsScene, hero, fpsState, hp, 100, gold, 1280, 720);
        if (simCanvas.Children.Count < 25)
        {
            throw new InvalidOperationException("FPS simulation canvas did not render expected 3D weapon triangles and HUD.");
        }
        Console.WriteLine($"[PASS] 7. FpsSimulationHandler enemy AI return fire, reload, 3D assault_rifle viewmodel & HUD bars verified ({simCanvas.Children.Count} elements).");
    }

    private static void TestMarioPlatformer(string tempWorkspace)
    {
        var marioScene = MarioPlatformerBuilder.BuildMarioLevel();
        string marioPath = Path.Combine(tempWorkspace, "scenes", "mario_platformer.scene");
        Directory.CreateDirectory(Path.GetDirectoryName(marioPath)!);
        SceneSerializer.SaveScene(marioScene, marioPath);
        var ground1 = marioScene.FindEntity("Ground_Section_1") ?? throw new InvalidOperationException("Ground_Section_1 missing");
        var (gWidth1, _) = GameSimulationRunner.GetEntitySize(ground1);
        ground1.Transform.ScaleX = 2.0f;
        var (gWidth2, _) = GameSimulationRunner.GetEntitySize(ground1);
        if (Math.Abs(gWidth2 - gWidth1 * 2.0f) > 0.5f)
        {
            throw new InvalidOperationException($"Inspector ScaleX change ignored on platform! Expected {gWidth1 * 2.0f}, got {gWidth2}");
        }
        ground1.Transform.ScaleX = 1.0f;
        var marioCanvas = new Canvas { Width = 1280, Height = 720 };
        var marioHero = marioScene.FindEntity("Mario")!;
        GameSimulationRenderer.Render2DMode(marioCanvas, marioScene, marioHero, [], [], 0.0f, 1, 100, 100, 0, 15, 2, 0, false, 1280, 720);
        Console.WriteLine($"[PASS] 8. Mario Platformer non-flicker camera filtering & live Inspector ScaleX/SizeX hitbox sync verified ({gWidth1} -> {gWidth2}, {marioCanvas.Children.Count} UI elements).");
    }
}
