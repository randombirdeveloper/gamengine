using System.Collections.ObjectModel;
using System.ComponentModel;
using System.IO;
using System.Runtime.CompilerServices;
using System.Windows;
using GameEngine.Editor.Interop;
using GameEngine.Editor.Models;
using GameEngine.Editor.Services;
using GameEngine.Editor.Views;

namespace GameEngine.Editor.ViewModels;

public sealed class MainViewModel : INotifyPropertyChanged
{
    private readonly BuildService _buildService = new();
    private readonly EngineRunner _engineRunner = new();
    private readonly AssetDatabaseService _assetDb = new();

    private Scene _activeScene = Scene.CreateDefault2D();
    private string _activeTool = "Move";
    private bool _is3DMode;
    private float _cameraX, _cameraY;
    private float _cameraZoom = 1.0f;
    private bool _isBuilding;
    private string _buildStatus = "Ready";
    private string _workspaceRoot = "";
    private int _infoCount, _warningCount, _errorCount;
    private bool _isPlayingInEditor;
    public event Action<bool>? InEditorPlayChanged;

    public event PropertyChangedEventHandler? PropertyChanged;

    public EngineHost? Host { get; }

    public Scene ActiveScene
    {
        get => _activeScene;
        set { _activeScene = value; HostSyncService.SyncFullScene(Host, _activeScene); OnPropertyChanged(); }
    }

    public SelectionService Selection { get; } = new();
    public LiveSyncService LiveSync { get; } = new();
    public HistoryService History { get; } = new();
    public McpServerService McpServer { get; }
    public Plugins.PluginManager Plugins { get; }

    public Entity? SelectedEntity { get => Selection.PrimarySelected; set { Selection.SelectSingle(value); OnPropertyChanged(); } }
    public string ActiveTool { get => _activeTool; set { _activeTool = value; OnPropertyChanged(); } }
    public bool Is3DMode { get => _is3DMode; set { _is3DMode = value; OnPropertyChanged(); } }
    public float CameraX { get => _cameraX; set { _cameraX = value; OnPropertyChanged(); } }
    public float CameraY { get => _cameraY; set { _cameraY = value; OnPropertyChanged(); } }
    public float CameraZoom { get => _cameraZoom; set { _cameraZoom = Math.Clamp(value, 0.25f, 4.0f); OnPropertyChanged(); } }
    public bool IsGameRunning => _engineRunner.IsRunning;
    public bool IsBuilding { get => _isBuilding; set { _isBuilding = value; OnPropertyChanged(); } }
    public string BuildStatus { get => _buildStatus; set { _buildStatus = value; OnPropertyChanged(); } }
    public int InfoCount { get => _infoCount; private set { _infoCount = value; OnPropertyChanged(); } }
    public int WarningCount { get => _warningCount; private set { _warningCount = value; OnPropertyChanged(); } }
    public int ErrorCount { get => _errorCount; private set { _errorCount = value; OnPropertyChanged(); } }
    public float GridSnap { get; set; }
    public bool IsPlayingInEditor { get => _isPlayingInEditor; set { if (_isPlayingInEditor != value) { _isPlayingInEditor = value; OnPropertyChanged(); } } }

    public ObservableCollection<string> ConsoleLogs { get; } = new();
    public ObservableCollection<ConsoleLogItem> LogEntries { get; } = new();
    public ObservableCollection<AssetItem> AssetItems => _assetDb.RootItems;
    public string WorkspaceRoot => _workspaceRoot;

    public MainViewModel()
    {
        _workspaceRoot = DetermineWorkspaceRoot();
        try { if (Directory.Exists(_workspaceRoot)) Directory.SetCurrentDirectory(_workspaceRoot); } catch { }
        string searchDir = Path.Combine(_workspaceRoot, "build", "ninja-debug");
        EngineHost.ConfigureDllResolver(searchDir);
        try
        {
            Host = new EngineHost(_workspaceRoot, 1280, 720, false);
            Host.LogReceived += (level, msg) => AddLog($"[ENGINE] {msg}");
            AddLog($"[HOST] In-Process C17 EngineHost Connected (ABI {EngineHost.ExpectedAbiVersion})");
        }
        catch (Exception ex) { AddLog($"[HOST ERROR] Failed to connect native engine: {ex.Message}"); }

        _engineRunner.StateChanged += _ => OnPropertyChanged(nameof(IsGameRunning));
        _engineRunner.OutputReceived += msg => AddLog(msg);
        _buildService.LogReceived += msg => { AddLog(msg); if (IsBuilding && !string.IsNullOrWhiteSpace(msg)) BuildStatus = msg; };
        _buildService.StepChanged += step => { if (IsBuilding) BuildStatus = step; };
        LiveSync.LogReceived += msg => AddLog(msg);
        LiveSync.Start();

        TryLoadInitialScene();
        HostSyncService.SyncFullScene(Host, _activeScene);
        RefreshAssets();
        Plugins = new Plugins.PluginManager(this);
        Plugins.RegisterPlugin(new Plugins.DungeonGeneratorPlugin());
        Plugins.RegisterPlugin(new Plugins.GamePreviewPlugin());
        McpServer = new McpServerService(this);
        McpServer.StartNamedPipeServer();
        AddLog("[ENGINE] Studio Editor initialized with C17 EngineHost & Plugin Architecture.");
        AddLog("[MCP] Model Context Protocol server running on \\\\.\\pipe\\AetherGameEngineMcp");
    }

    public void AddLog(string msg)
    {
        Application.Current?.Dispatcher?.Invoke(() =>
        {
            string ts = DateTime.Now.ToString("HH:mm:ss");
            string sev = "Info", icon = "ℹ", fg = "#DEDEDE", bg = "#1E293B";
            if (msg.Contains("[ERROR]", StringComparison.OrdinalIgnoreCase) || msg.Contains("Failed", StringComparison.OrdinalIgnoreCase))
            { sev = "Error"; icon = "❌"; fg = "#F87171"; bg = "#7F1D1D"; ErrorCount++; }
            else if (msg.Contains("[WARN]", StringComparison.OrdinalIgnoreCase) || msg.Contains("Warning", StringComparison.OrdinalIgnoreCase))
            { sev = "Warning"; icon = "⚠"; fg = "#FBBF24"; bg = "#78350F"; WarningCount++; }
            else InfoCount++;

            ConsoleLogs.Add($"[{ts}] {msg}");
            LogEntries.Add(new ConsoleLogItem { Timestamp = ts, Message = msg, Severity = sev, IconText = icon, ForegroundHex = fg, BadgeBgHex = bg });
            if (LogEntries.Count > 500) LogEntries.RemoveAt(0);
            if (ConsoleLogs.Count > 500) ConsoleLogs.RemoveAt(0);
        });
    }

    public void ClearLogs()
    {
        ConsoleLogs.Clear(); LogEntries.Clear();
        InfoCount = 0; WarningCount = 0; ErrorCount = 0;
    }

    public void RefreshAssets()
    {
        if (Directory.Exists(Path.Combine(_workspaceRoot, "data"))) _assetDb.ScanWorkspace(_workspaceRoot);
    }

    public void ImportFilesToAssets(IEnumerable<string> filePaths, string? preferredFolder = null)
    {
        int count = 0;
        foreach (string file in filePaths)
        {
            if (File.Exists(file))
            {
                string targetDir = AssetDatabaseService.ResolveTargetFolder(_workspaceRoot, Path.GetExtension(file), preferredFolder);
                AssetDatabaseService.ImportFile(file, targetDir);
                count++;
            }
        }
        if (count > 0) { RefreshAssets(); AddLog($"[ASSET] Successfully imported {count} asset(s)."); }
    }

    public void CreateNewEntity(string name, float x = 0.0f, float y = 0.0f)
    {
        var ent = ActiveScene.CreateEntity(name);
        ent.Transform.PositionX = x; ent.Transform.PositionY = y;
        History.Execute(new CreateEntityCommand(ActiveScene, ent));
        SelectedEntity = ent;
        HostSyncService.SyncEntityCreated(Host, ent);
        LiveSync.SendEntityCreated(ent);
        AddLog($"[SCENE] Created entity '{name}' at ({x:F1}, {y:F1}).");
    }

    public void DeleteSelectedEntity()
    {
        if (SelectedEntity == null) return;
        string name = SelectedEntity.Name;
        HostSyncService.SyncEntityDeleted(Host, SelectedEntity);
        LiveSync.SendEntityDeleted(name);
        History.Execute(new DeleteEntityCommand(ActiveScene, SelectedEntity));
        SelectedEntity = null;
        AddLog($"[SCENE] Removed entity '{name}'.");
    }

    public void DuplicateSelectedEntity()
    {
        if (SelectedEntity == null) return;
        var clone = SceneOperationService.DuplicateEntity(ActiveScene, SelectedEntity);
        SelectedEntity = clone;
        HostSyncService.SyncEntityCreated(Host, clone);
        LiveSync.SendEntityCreated(clone);
        AddLog($"[SCENE] Duplicated entity into '{clone.Name}'.");
    }

    public void FocusCameraOnSelected()
    {
        if (SelectedEntity == null) return;
        CameraX = SelectedEntity.Transform.PositionX;
        CameraY = SelectedEntity.Transform.PositionY;
        AddLog($"[CAMERA] Focused on '{SelectedEntity.Name}' ({CameraX}, {CameraY}).");
    }

    public void ResetCamera() { CameraX = 0.0f; CameraY = 0.0f; CameraZoom = 1.0f; AddLog("[CAMERA] Camera reset to home."); }

    public void TogglePlayGame()
    {
        IsPlayingInEditor = !IsPlayingInEditor;
        InEditorPlayChanged?.Invoke(IsPlayingInEditor);
        AddLog(IsPlayingInEditor ? "[GAME] In-Editor Engine Play started." : "[GAME] In-Editor Engine Play stopped.");
    }

    public void StepGame()
    {
        if (Host != null)
        {
            Host.StepPlay();
            HostSyncService.PullSceneStateFromHost(Host, ActiveScene);
            AddLog("[GAME] Engine single step executed.");
        }
    }

    public void LaunchStandaloneGame()
    {
        if (_engineRunner.IsRunning) { _engineRunner.StopGame(); return; }
        string autoScenePath = Path.Combine(_workspaceRoot, "data", "scenes", "editor_autosave.scene");
        Directory.CreateDirectory(Path.GetDirectoryName(autoScenePath)!);
        SceneSerializer.SaveScene(ActiveScene, autoScenePath);
        _engineRunner.StartGame(_workspaceRoot, "@scenes://editor_autosave.scene");
    }

    public async Task BuildGameAsync()
    {
        if (IsBuilding) return;
        IsBuilding = true;
        BuildStatus = "C17 Ninja motor derleyicisi başlatılıyor...";
        string sDir = Path.Combine(_workspaceRoot, "data", "scenes");
        Directory.CreateDirectory(sDir);
        SceneSerializer.SaveScene(ActiveScene, Path.Combine(sDir, "main.scene"));
        SceneSerializer.SaveScene(ActiveScene, Path.Combine(sDir, "editor_autosave.scene"));
        var manifest = ProjectService.LoadProject(Path.Combine(_workspaceRoot, "project.manifest"));
        string gameTitle = !string.IsNullOrWhiteSpace(manifest?.ProjectName) ? manifest.ProjectName : (!string.IsNullOrWhiteSpace(ActiveScene.Name) ? ActiveScene.Name : "AetherGame");
        string distDir = Path.Combine(_workspaceRoot, "dist", "GameBuild");
        bool success = await _buildService.BuildGameExecutableAsync(_workspaceRoot, distDir, gameTitle);
        IsBuilding = false;
        BuildStatus = success ? "Derleme Başarıyla Tamamlandı!" : "Derleme Başarısız Oldu!";
        new BuildResultDialog(success, gameTitle, Path.Combine(distDir, $"{gameTitle}.exe")).ShowDialog();
    }

    public void OpenProject(string projectPath)
    {
        var manifest = ProjectService.LoadProject(Path.Combine(projectPath, "project.manifest"));
        if (manifest == null) return;
        _workspaceRoot = projectPath;
        Is3DMode = manifest.Is3DMode;
        LoadSceneFromDisk(Path.Combine(projectPath, "data", "scenes", "main.scene"));
        HostSyncService.SyncFullScene(Host, ActiveScene);
        RefreshAssets();
        AddLog($"[PROJECT] Opened project '{manifest.ProjectName}' at {projectPath}.");
    }

    public void SaveCurrentScene()
    {
        string path = SceneOperationService.SaveScene(ActiveScene, _workspaceRoot);
        HostSyncService.SyncFullScene(Host, ActiveScene);
        AddLog($"[SCENE] Scene saved to {path}.");
    }

    public void LoadSceneFromDisk(string path)
    {
        var scene = SceneOperationService.LoadScene(path);
        if (scene != null) { ActiveScene = scene; SelectedEntity = null; AddLog($"[SCENE] Loaded scene from {path}."); }
    }

    public void SpawnFromDrop(string itemType, float worldX, float worldY)
    {
        SelectedEntity = SceneOperationService.SpawnFromDrop(ActiveScene, itemType, worldX, worldY, History);
        if (SelectedEntity != null)
        {
            HostSyncService.SyncEntityCreated(Host, SelectedEntity);
            LiveSync.SendEntityCreated(SelectedEntity);
        }
        AddLog($"[SCENE] Dropped and spawned '{itemType}' at ({worldX:F1}, {worldY:F1}).");
    }

    public void Undo() { if (History.CanUndo) { History.Undo(); if (Host?.CanUndo == true) Host.Undo(); HostSyncService.SyncFullScene(Host, ActiveScene); if (Application.Current?.MainWindow is MainWindow mw) mw.ViewportPanel.Redraw(); AddLog("[HISTORY] Undo performed."); } }
    public void Redo() { if (History.CanRedo) { History.Redo(); if (Host?.CanRedo == true) Host.Redo(); HostSyncService.SyncFullScene(Host, ActiveScene); if (Application.Current?.MainWindow is MainWindow mw) mw.ViewportPanel.Redraw(); AddLog("[HISTORY] Redo performed."); } }
    public void LoadTemplatePlatformer() { ActiveScene = SceneTemplateService.Create2DPlatformerScene(); SelectedEntity = null; History.Clear(); AddLog("[SCENE] Loaded 2D Platformer template."); }
    public void LoadTemplateMarioPlatformer() { ActiveScene = MarioPlatformerBuilder.BuildMarioLevel(); SelectedEntity = ActiveScene.FindEntity("Mario"); History.Clear(); AddLog("[SCENE] Loaded Super Mario World 1-1 template."); }
    public void LoadTemplateDungeon() { ActiveScene = SceneTemplateService.CreateDungeonScene(); SelectedEntity = null; History.Clear(); AddLog("[SCENE] Loaded Dungeon template."); }

    private void TryLoadInitialScene()
    {
        string p1 = Path.Combine(_workspaceRoot, "data", "scenes", "main.scene");
        string p2 = Path.Combine(_workspaceRoot, "data", "scenes", "dungeon_crawl.scene");
        string target = File.Exists(p1) ? p1 : (File.Exists(p2) ? p2 : "");
        if (!string.IsNullOrEmpty(target) && SceneOperationService.LoadScene(target) is { } loaded) _activeScene = loaded;
    }

    private static string DetermineWorkspaceRoot()
    {
        string dir = AppDomain.CurrentDomain.BaseDirectory;
        while (!string.IsNullOrEmpty(dir))
        {
            if (File.Exists(Path.Combine(dir, "CMakeLists.txt")) || Directory.Exists(Path.Combine(dir, "src"))) return dir;
            dir = Path.GetDirectoryName(dir) ?? "";
        }
        return Directory.GetCurrentDirectory();
    }

    private void OnPropertyChanged([CallerMemberName] string? name = null) => PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(name));
}
