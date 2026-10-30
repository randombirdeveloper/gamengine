using System.Collections.ObjectModel;
using System.ComponentModel;
using System.Runtime.CompilerServices;

namespace GameEngine.Editor.Models;

public sealed class Entity : INotifyPropertyChanged
{
    private string _name = "GameObject";
    private string _tag = "Untagged";
    private string _layer = "Default";
    private bool _isActive = true;
    private bool _isVisible = true;
    private bool _isLocked = false;
    private Entity? _parent;

    public uint Id { get; set; }
    public ulong NativeHandle { get; set; }

    public event PropertyChangedEventHandler? PropertyChanged;

    public string Name
    {
        get => _name;
        set { if (_name != value) { _name = value; OnPropertyChanged(); } }
    }

    public string Tag
    {
        get => _tag;
        set { if (_tag != value) { _tag = value; OnPropertyChanged(); } }
    }

    public string Layer
    {
        get => _layer;
        set { if (_layer != value) { _layer = value; OnPropertyChanged(); } }
    }

    public bool IsActive
    {
        get => _isActive;
        set { if (_isActive != value) { _isActive = value; OnPropertyChanged(); } }
    }

    public bool IsVisible
    {
        get => _isVisible;
        set { if (_isVisible != value) { _isVisible = value; OnPropertyChanged(); } }
    }

    public bool IsLocked
    {
        get => _isLocked;
        set { if (_isLocked != value) { _isLocked = value; OnPropertyChanged(); } }
    }

    private bool _isSelected = false;
    public bool IsSelected
    {
        get => _isSelected;
        set { if (_isSelected != value) { _isSelected = value; OnPropertyChanged(); } }
    }

    public string IconBadge
    {
        get
        {
            if (HasComponent<CameraComponent>()) return "CAM";
            if (HasComponent<LightComponent>()) return "LGT";
            if (HasComponent<AudioSourceComponent>()) return "AUD";
            if (HasComponent<SpriteRendererComponent>()) return "SPR";
            if (HasComponent<RigidbodyComponent>()) return "RB";
            return "OBJ";
        }
    }

    public TransformComponent Transform { get; } = new();

    public ObservableCollection<Component> Components { get; } = new();

    public ObservableCollection<Entity> Children { get; } = new();

    public Entity? Parent
    {
        get => _parent;
        set { if (_parent != value) { _parent = value; OnPropertyChanged(); } }
    }

    public Entity()
    {
        Components.Add(Transform);
    }

    public Entity(string name) : this()
    {
        _name = name;
    }

    public void AddChild(Entity child)
    {
        child.Parent?.Children.Remove(child);
        child.Parent = this;
        Children.Add(child);
    }

    public void RemoveChild(Entity child)
    {
        if (Children.Remove(child))
        {
            child.Parent = null;
        }
    }

    public T? GetComponent<T>() where T : Component
    {
        foreach (var c in Components)
        {
            if (c is T match) { return match; }
        }
        return null;
    }

    public bool HasComponent<T>() where T : Component
    {
        return GetComponent<T>() != null;
    }

    public T AddComponent<T>() where T : Component, new()
    {
        var existing = GetComponent<T>();
        if (existing != null) return existing;
        var comp = new T();
        Components.Add(comp);
        OnPropertyChanged(nameof(Components));
        return comp;
    }

    public bool RemoveComponent<T>() where T : Component
    {
        var existing = GetComponent<T>();
        if (existing != null && existing is not TransformComponent)
        {
            bool removed = Components.Remove(existing);
            if (removed) OnPropertyChanged(nameof(Components));
            return removed;
        }
        return false;
    }

    private void OnPropertyChanged([CallerMemberName] string? name = null)
    {
        PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(name));
    }
}
