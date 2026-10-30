using System.Collections.ObjectModel;
using System.ComponentModel;
using System.Runtime.CompilerServices;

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
        var idle = new AnimatorState { Name = "Idle", ClipName = "hero_idle.clip", X = 80, Y = 120, IsDefault = true, IsActive = true };
        var walk = new AnimatorState { Name = "Walk", ClipName = "hero_walk.clip", X = 320, Y = 80 };
        var jump = new AnimatorState { Name = "Jump", ClipName = "hero_jump.clip", X = 320, Y = 220 };
        var attack = new AnimatorState { Name = "Attack", ClipName = "hero_slash.clip", X = 560, Y = 150 };

        machine.States.Add(idle);
        machine.States.Add(walk);
        machine.States.Add(jump);
        machine.States.Add(attack);

        machine.Transitions.Add(new AnimatorTransition { SourceName = "Idle", TargetName = "Walk", ParamName = "Speed", Operator = ">", Value = 0.1f });
        machine.Transitions.Add(new AnimatorTransition { SourceName = "Walk", TargetName = "Idle", ParamName = "Speed", Operator = "<=", Value = 0.1f });
        machine.Transitions.Add(new AnimatorTransition { SourceName = "Idle", TargetName = "Jump", ParamName = "IsGrounded", Operator = "==", Value = 0.0f });
        machine.Transitions.Add(new AnimatorTransition { SourceName = "Walk", TargetName = "Jump", ParamName = "IsGrounded", Operator = "==", Value = 0.0f });
        machine.Transitions.Add(new AnimatorTransition { SourceName = "Idle", TargetName = "Attack", ParamName = "TriggerAttack", Operator = "==", Value = 1.0f });

        return machine;
    }
}
