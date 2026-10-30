using System.Collections.ObjectModel;
using System.ComponentModel;
using System.IO;
using System.Runtime.CompilerServices;
using System.Windows;
using GameEngine.Editor.Models;
using GameEngine.Editor.Services;

namespace GameEngine.Editor.ViewModels;

public sealed class MainViewModel : INotifyPropertyChanged
{
    private readonly BuildService _buildService = new();
    private readonly EngineRunner _engineRunner = new();
    private readonly AssetDatabaseService _assetDb = new();

    private Scene _activeScene = Scene.CreateDefault2D();
    private Entity? _selectedEntity;
    private string _activeTool = "Move";
    private bool _is3DMode = false;
    private float _cameraX = 0.0f;
    private float _cameraY = 0.0f;
    private float _cameraZoom = 1.0f;
    private bool _isBuilding = false;
    private string _buildStatus = "Ready";
    private string _workspaceRoot = "";

    public event PropertyChangedEventHandler? PropertyChanged;

    public Scene ActiveScene
    {
        get => _activeScene;
        set { _activeScene = value; OnPropertyChanged(); }
    }

    public Entity? SelectedEntity { get => _selectedEntity; set { _selectedEntity = value; OnPropertyChanged(); } }
    public string ActiveTool { get => _activeTool; set { _activeTool = value; OnPropertyChanged(); } }
    public bool Is3DMode { get => _is3DMode; set { _is3DMode = value; OnPropertyChanged(); } }
    public float CameraX { get => _cameraX; set { _cameraX = value; OnPropertyChanged(); } }
    public float CameraY { get => _cameraY; set { _cameraY = value; OnPropertyChanged(); } }
    public float CameraZoom { get => _cameraZoom; set { _cameraZoom = Math.Clamp(value, 0.1f, 10.0f); OnPropertyChanged(); } }
    public bool IsGameRunning => _engineRunner.IsRunning;
    public bool IsBuilding { get => _isBuilding; set { _isBuilding = value; OnPropertyChanged(); } }
    public string BuildStatus { get => _buildStatus; set { _buildStatus = value; OnPropertyChanged(); } }

    public HistoryService History { get; } = new();
    public float GridSnap { get; set; } = 0.0f;

    public ObservableCollection<string> ConsoleLogs { get; } = new();

    public ObservableCollection<AssetItem> AssetItems => _assetDb.RootItems;

    public MainViewModel()
    {
        _workspaceRoot = DetermineWorkspaceRoot();
        _engineRunner.StateChanged += _ => OnPropertyChanged(nameof(IsGameRunning));
        _engineRunner.OutputReceived += msg => AddLog(msg);
        _buildService.LogReceived += msg => AddLog(msg);

        RefreshAssets();
        AddLog("[ENGINE] Studio Editor initialized.");
    }

    public void AddLog(string msg)
    {
        Application.Current?.Dispatcher?.Invoke(() =>
        {
            ConsoleLogs.Add($"[{DateTime.Now:HH:mm:ss}] {msg}");
            if (ConsoleLogs.Count > 500) { ConsoleLogs.RemoveAt(0); }
        });
    }

    public void RefreshAssets()
    {
        if (Directory.Exists(Path.Combine(_workspaceRoot, "data")))
        {
            _assetDb.ScanWorkspace(_workspaceRoot);
        }
    }

    public void CreateNewEntity(string name, float x = 0.0f, float y = 0.0f)
    {
        var ent = ActiveScene.CreateEntity(name);
        ent.Transform.PositionX = x;
        ent.Transform.PositionY = y;
        SelectedEntity = ent;
        AddLog($"[SCENE] Created entity '{name}' at ({x:F1}, {y:F1}).");
    }

    public void DeleteSelectedEntity()
    {
        if (SelectedEntity != null)
        {
            string name = SelectedEntity.Name;
            ActiveScene.RemoveEntity(SelectedEntity);
            SelectedEntity = null;
            AddLog($"[SCENE] Removed entity '{name}'.");
        }
    }

    public void DuplicateSelectedEntity()
    {
        if (SelectedEntity == null) return;
        var clone = ActiveScene.CreateEntity($"{SelectedEntity.Name}_Copy");
        clone.Transform.PositionX = SelectedEntity.Transform.PositionX + 20.0f;
        clone.Transform.PositionY = SelectedEntity.Transform.PositionY + 20.0f;
        SelectedEntity = clone;
        AddLog($"[SCENE] Duplicated entity into '{clone.Name}'.");
    }

    public void FocusCameraOnSelected()
    {
        if (SelectedEntity != null)
        {
            CameraX = SelectedEntity.Transform.PositionX;
            CameraY = SelectedEntity.Transform.PositionY;
            AddLog($"[CAMERA] Focused on '{SelectedEntity.Name}' ({CameraX}, {CameraY}).");
        }
    }

    public void ResetCamera()
    {
        CameraX = 0.0f;
        CameraY = 0.0f;
        CameraZoom = 1.0f;
        AddLog("[CAMERA] Camera reset to home.");
    }

    public void TogglePlayGame()
    {
        if (_engineRunner.IsRunning)
        {
            _engineRunner.StopGame();
        }
        else
        {
            string autoScenePath = Path.Combine(_workspaceRoot, "data", "scenes", "editor_autosave.scene");
            Directory.CreateDirectory(Path.GetDirectoryName(autoScenePath)!);
            SceneSerializer.SaveScene(ActiveScene, autoScenePath);
            _engineRunner.StartGame(_workspaceRoot, "@scenes://editor_autosave.scene");
        }
    }

    public async Task BuildGameAsync()
    {
        if (IsBuilding) return;
        IsBuilding = true;
        BuildStatus = "Compiling & Packaging...";
        string distDir = Path.Combine(_workspaceRoot, "dist", "GameBuild");

        bool success = await _buildService.BuildGameExecutableAsync(_workspaceRoot, distDir, "MyAwesomeGame");
        IsBuilding = false;
        BuildStatus = success ? "Build Succeeded!" : "Build Failed!";
        if (success)
        {
            MessageBox.Show($"Oyun başarıyla derlendi ve hazırlandı!\n\nKonum: {distDir}\\MyAwesomeGame.exe",
                "Derleme Başarılı", MessageBoxButton.OK, MessageBoxImage.Information);
        }
    }

    public void SaveCurrentScene()
    {
        string path = string.IsNullOrEmpty(ActiveScene.FilePath) ?
            Path.Combine(_workspaceRoot, "data", "scenes", $"{ActiveScene.Name}.scene") :
            ActiveScene.FilePath;
        Directory.CreateDirectory(Path.GetDirectoryName(path)!);
        SceneSerializer.SaveScene(ActiveScene, path);
        AddLog($"[SCENE] Scene saved to {path}.");
    }

    public void LoadSceneFromDisk(string path)
    {
        if (File.Exists(path))
        {
            ActiveScene = SceneSerializer.LoadScene(path);
            SelectedEntity = null;
            AddLog($"[SCENE] Loaded scene from {path}.");
        }
    }

    public void SpawnFromDrop(string itemType, float worldX, float worldY)
    {
        var ent = ActiveScene.CreateEntity(itemType);
        ent.Transform.PositionX = worldX;
        ent.Transform.PositionY = worldY;

        if (itemType.Contains("Sprite") || itemType.EndsWith(".png"))
        {
            ent.Components.Add(new SpriteRendererComponent { TexturePath = itemType.EndsWith(".png") ? itemType : "@assets://textures/hero.png" });
            ent.Components.Add(new ColliderComponent { SizeX = 32.0f, SizeY = 32.0f });
        }
        else if (itemType.Contains("Light"))
        {
            ent.Components.Add(new LightComponent { LightType = "Point" });
        }
        else if (itemType.Contains("Camera"))
        {
            ent.Components.Add(new CameraComponent());
        }
        else if (itemType.Contains("Physics") || itemType.Contains("Body"))
        {
            ent.Components.Add(new RigidbodyComponent());
            ent.Components.Add(new ColliderComponent());
        }

        SelectedEntity = ent;
        History.Execute(new CreateEntityCommand(ActiveScene, ent));
        AddLog($"[SCENE] Dropped and spawned '{itemType}' at ({worldX:F1}, {worldY:F1}).");
    }

    public void Undo()
    {
        if (History.CanUndo)
        {
            History.Undo();
            AddLog("[HISTORY] Undo performed.");
        }
    }

    public void Redo()
    {
        if (History.CanRedo)
        {
            History.Redo();
            AddLog("[HISTORY] Redo performed.");
        }
    }

    public void LoadTemplatePlatformer()
    {
        ActiveScene = SceneTemplateService.Create2DPlatformerScene();
        SelectedEntity = null;
        History.Clear();
        AddLog("[SCENE] Loaded 2D Platformer template scene.");
    }

    public void LoadTemplateDungeon()
    {
        ActiveScene = SceneTemplateService.CreateDungeonScene();
        SelectedEntity = null;
        History.Clear();
        AddLog("[SCENE] Loaded Top-Down Dungeon template scene.");
    }

    private static string DetermineWorkspaceRoot()
    {
        string dir = AppDomain.CurrentDomain.BaseDirectory;
        while (!string.IsNullOrEmpty(dir))
        {
            if (File.Exists(Path.Combine(dir, "CMakeLists.txt")) || Directory.Exists(Path.Combine(dir, "src")))
            {
                return dir;
            }
            dir = Path.GetDirectoryName(dir) ?? "";
        }
        return Directory.GetCurrentDirectory();
    }

    private void OnPropertyChanged([CallerMemberName] string? name = null)
    {
        PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(name));
    }
}
