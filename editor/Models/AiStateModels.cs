using System.Collections.ObjectModel;
using System.ComponentModel;
using System.Runtime.CompilerServices;

namespace GameEngine.Editor.Models;

public sealed class AiStateNode : INotifyPropertyChanged
{
    private string _name = "Idle";
    private string _description = "Waiting for player";
    private string _colorHex = "#3B82F6";
    private bool _isActive;
    private double _x = 50, _y = 50;

    public event PropertyChangedEventHandler? PropertyChanged;

    public string Name
    {
        get => _name;
        set { if (_name != value) { _name = value; OnPropertyChanged(); } }
    }

    public string Description
    {
        get => _description;
        set { if (_description != value) { _description = value; OnPropertyChanged(); } }
    }

    public string ColorHex
    {
        get => _colorHex;
        set { if (_colorHex != value) { _colorHex = value; OnPropertyChanged(); } }
    }

    public bool IsActive
    {
        get => _isActive;
        set { if (_isActive != value) { _isActive = value; OnPropertyChanged(); } }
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

    private void OnPropertyChanged([CallerMemberName] string? name = null) => PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(name));
}

public sealed class AiTransition
{
    public string From { get; set; } = "";
    public string To { get; set; } = "";
    public string Trigger { get; set; } = "";
}

public sealed class AiStateMachine
{
    public string Name { get; set; } = "EnemyAI";
    public ObservableCollection<AiStateNode> States { get; } = new();
    public List<AiTransition> Transitions { get; } = new();

    public static AiStateMachine CreateDungeonDefault()
    {
        var sm = new AiStateMachine { Name = "DungeonMobBrain" };
        sm.States.Add(new AiStateNode { Name = "Idle", Description = "Sleeping / guarding spot", ColorHex = "#64748B", X = 40, Y = 60, IsActive = true });
        sm.States.Add(new AiStateNode { Name = "Patrol", Description = "Moving between waypoints", ColorHex = "#3B82F6", X = 200, Y = 60 });
        sm.States.Add(new AiStateNode { Name = "Alert", Description = "Noticed player footsteps", ColorHex = "#F59E0B", X = 360, Y = 60 });
        sm.States.Add(new AiStateNode { Name = "Chase", Description = "Charging towards hero", ColorHex = "#EF4444", X = 200, Y = 190 });
        sm.States.Add(new AiStateNode { Name = "Attack", Description = "Swinging melee / firing bow", ColorHex = "#DC2626", X = 360, Y = 190 });
        sm.States.Add(new AiStateNode { Name = "Flee", Description = "Low health, retreating", ColorHex = "#8B5CF6", X = 40, Y = 190 });

        sm.Transitions.Add(new AiTransition { From = "Idle", To = "Patrol", Trigger = "TimeElapsed > 3s" });
        sm.Transitions.Add(new AiTransition { From = "Patrol", To = "Alert", Trigger = "HearNoise" });
        sm.Transitions.Add(new AiTransition { From = "Alert", To = "Chase", Trigger = "LineOfSight" });
        sm.Transitions.Add(new AiTransition { From = "Chase", To = "Attack", Trigger = "Distance <= 24px" });
        sm.Transitions.Add(new AiTransition { From = "Chase", To = "Flee", Trigger = "Health < 20%" });
        sm.Transitions.Add(new AiTransition { From = "Flee", To = "Idle", Trigger = "PlayerLost" });
        return sm;
    }
}
