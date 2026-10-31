using System.Collections.ObjectModel;
using System.ComponentModel;
using System.IO;
using System.Runtime.CompilerServices;
using System.Text.Json;

namespace GameEngine.Editor.Models;

public sealed class AnimatorState : INotifyPropertyChanged
{
    private string _name = "State";
    private string _clipName = "idle.clip";
    private float _speed = 1.0f;
    private bool _isLooping = true;
    private double _x;
    private double _y;
    private bool _isDefault;
    private bool _isActive;

    public event PropertyChangedEventHandler? PropertyChanged;

    public string Name
    {
        get => _name;
        set { if (_name != value) { _name = value; OnPropertyChanged(); } }
    }

    public string ClipName
    {
        get => _clipName;
        set { if (_clipName != value) { _clipName = value; OnPropertyChanged(); } }
    }

    public float Speed
    {
        get => _speed;
        set { if (_speed != value) { _speed = value; OnPropertyChanged(); } }
    }

    public bool IsLooping
    {
        get => _isLooping;
        set { if (_isLooping != value) { _isLooping = value; OnPropertyChanged(); } }
    }

    public double X
    {
        get => _x;
        set { if (_x != value) { _x = value; OnPropertyChanged(); } }
    }

    public double Y
    {
        get => _y;
        set { if (_y != value) { _y = value; OnPropertyChanged(); } }
    }

    public bool IsDefault
    {
        get => _isDefault;
        set { if (_isDefault != value) { _isDefault = value; OnPropertyChanged(); } }
    }

    public bool IsActive
    {
        get => _isActive;
        set { if (_isActive != value) { _isActive = value; OnPropertyChanged(); } }
    }

    private void OnPropertyChanged([CallerMemberName] string? name = null)
    {
        PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(name));
    }
}

public sealed class AnimatorTransition
{
    public string SourceName { get; set; } = "";
    public string TargetName { get; set; } = "";
    public string ParamName { get; set; } = "Speed";
    public string Operator { get; set; } = ">";
    public float Value { get; set; } = 0.1f;
}

public sealed class AnimatorMachine
{
    public ObservableCollection<AnimatorState> States { get; } = new();
    public ObservableCollection<AnimatorTransition> Transitions { get; } = new();

    public static AnimatorMachine CreateDefault()
    {
        var machine = new AnimatorMachine();
        machine.PopulateDefault();
        return machine;
    }

    public void PopulateDefault()
    {
        States.Clear();
        Transitions.Clear();
        States.Add(new AnimatorState { Name = "Idle", ClipName = "hero_idle.clip", X = 80, Y = 120, IsDefault = true, IsActive = true });
        States.Add(new AnimatorState { Name = "Walk", ClipName = "hero_walk.clip", X = 320, Y = 80 });
        States.Add(new AnimatorState { Name = "Jump", ClipName = "hero_jump.clip", X = 320, Y = 220 });
        States.Add(new AnimatorState { Name = "Attack", ClipName = "hero_slash.clip", X = 560, Y = 150 });

        Transitions.Add(new AnimatorTransition { SourceName = "Idle", TargetName = "Walk", ParamName = "Speed", Operator = ">", Value = 0.1f });
        Transitions.Add(new AnimatorTransition { SourceName = "Walk", TargetName = "Idle", ParamName = "Speed", Operator = "<=", Value = 0.1f });
        Transitions.Add(new AnimatorTransition { SourceName = "Idle", TargetName = "Jump", ParamName = "IsGrounded", Operator = "==", Value = 0.0f });
        Transitions.Add(new AnimatorTransition { SourceName = "Walk", TargetName = "Jump", ParamName = "IsGrounded", Operator = "==", Value = 0.0f });
        Transitions.Add(new AnimatorTransition { SourceName = "Idle", TargetName = "Attack", ParamName = "TriggerAttack", Operator = "==", Value = 1.0f });
    }

    private static string ResolvePath(string workspaceRoot, string? entityName)
    {
        string raw = string.IsNullOrWhiteSpace(entityName) ? "default" : entityName.ToLowerInvariant();
        string safe = string.Concat(raw.Select(c => char.IsLetterOrDigit(c) ? c : '_'));
        string root = string.IsNullOrWhiteSpace(workspaceRoot) ? Directory.GetCurrentDirectory() : workspaceRoot;
        return Path.Combine(root, "data", "assets", "animations", $"{safe}.animgraph");
    }

    public void LoadForEntity(string workspaceRoot, string? entityName)
    {
        string path = ResolvePath(workspaceRoot, entityName);
        if (!File.Exists(path))
        {
            PopulateDefault();
            return;
        }
        try
        {
            using var doc = JsonDocument.Parse(File.ReadAllText(path));
            if (doc.RootElement.TryGetProperty("States", out var sArr) && sArr.ValueKind == JsonValueKind.Array)
            {
                var loadedStates = JsonSerializer.Deserialize<List<AnimatorState>>(sArr.GetRawText());
                if (loadedStates is { Count: > 0 })
                {
                    States.Clear();
                    foreach (var s in loadedStates) States.Add(s);
                }
            }
            if (doc.RootElement.TryGetProperty("Transitions", out var tArr) && tArr.ValueKind == JsonValueKind.Array)
            {
                var loadedTrans = JsonSerializer.Deserialize<List<AnimatorTransition>>(tArr.GetRawText());
                if (loadedTrans != null)
                {
                    Transitions.Clear();
                    foreach (var t in loadedTrans) Transitions.Add(t);
                }
            }
        }
        catch
        {
            PopulateDefault();
        }
    }

    public void SaveForEntity(string workspaceRoot, string? entityName)
    {
        try
        {
            string path = ResolvePath(workspaceRoot, entityName);
            Directory.CreateDirectory(Path.GetDirectoryName(path)!);
            string json = JsonSerializer.Serialize(new { States, Transitions });
            File.WriteAllText(path, json);
        }
        catch
        {
        }
    }
}
