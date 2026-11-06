namespace GameEngine.Editor.Plugins;

public sealed class DungeonGeneratorPlugin : IEditorPlugin
{
    private IPluginContext? _context;

    public string Id => "builtin.dungeon.generator";
    public string Name => "Dungeon World Generator";
    public string Version => "1.0.0";
    public string Author => "Aether Engine Team";
    public string Description => "Procedural 20-level dungeon creator with armor, chests, destructible walls, and mob spawners.";

    public void Initialize(IPluginContext context)
    {
        _context = context;
        _context.RegisterMenuItem("GameObject/Dungeon/Generate 20-Level Dungeon", () =>
        {
            _context.ViewModel.LoadTemplateDungeon();
            _context.LogInfo("[DUNGEON-PLUGIN] Generated full 20-level dungeon layout in active scene.");
        });
    }

    public void Shutdown()
    {
        _context = null;
    }
}

public sealed class GamePreviewPlugin : IEditorPlugin
{
    private IPluginContext? _context;

    public string Id => "builtin.game.preview";
    public string Name => "In-Editor Game Simulator";
    public string Version => "1.0.0";
    public string Author => "Aether Engine Team";
    public string Description => "Real-time in-viewport game simulation with WASD, bow, combat, and live mob AI.";

    public void Initialize(IPluginContext context)
    {
        _context = context;
        _context.RegisterMenuItem("Debug/Toggle In-Editor Simulation", () =>
        {
            _context.ViewModel.TogglePlayGame();
        }, "F5");
    }

    public void Shutdown()
    {
        _context = null;
    }
}

public sealed class FpsGamePlugin : IEditorPlugin
{
    private IPluginContext? _context;

    public string Id => "builtin.fps.game";
    public string Name => "FPS Outbreak Game Extension";
    public string Version => "1.0.0";
    public string Author => "Aether Engine Team";
    public string Description => "3D FPS Horror Outbreak simulation with weapons, monster AI, and responsive HUD.";

    public void Initialize(IPluginContext context)
    {
        _context = context;
        _context.RegisterMenuItem("GameObject/FPS/Load 3D FPS Shooter Scene", () =>
        {
            _context.ViewModel.LoadTemplateFpsShooter();
            _context.LogInfo("[FPS-PLUGIN] Loaded 3D FPS Tactical Polygon & Bot Arena template.");
        });
    }

    public void Shutdown()
    {
        _context = null;
    }
}
