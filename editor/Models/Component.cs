using System.ComponentModel;
using System.Runtime.CompilerServices;

namespace GameEngine.Editor.Models;

public abstract class Component : INotifyPropertyChanged
{
    public event PropertyChangedEventHandler? PropertyChanged;

    public abstract string TypeName { get; }

    protected void OnPropertyChanged([CallerMemberName] string? name = null)
    {
        PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(name));
    }
}

public sealed class TransformComponent : Component
{
    private float _posX;
    private float _posY;
    private float _posZ;
    private float _rotX;
    private float _rotY;
    private float _rotZ;
    private float _scaleX = 1.0f;
    private float _scaleY = 1.0f;
    private float _scaleZ = 1.0f;

    public override string TypeName => "Transform3D";

    public float PositionX
    {
        get => _posX;
        set { if (_posX != value) { _posX = value; OnPropertyChanged(); } }
    }

    public float PositionY
    {
        get => _posY;
        set { if (_posY != value) { _posY = value; OnPropertyChanged(); } }
    }

    public float PositionZ
    {
        get => _posZ;
        set { if (_posZ != value) { _posZ = value; OnPropertyChanged(); } }
    }

    public float RotationX
    {
        get => _rotX;
        set { if (_rotX != value) { _rotX = value; OnPropertyChanged(); } }
    }

    public float RotationY
    {
        get => _rotY;
        set { if (_rotY != value) { _rotY = value; OnPropertyChanged(); } }
    }

    public float RotationZ
    {
        get => _rotZ;
        set { if (_rotZ != value) { _rotZ = value; OnPropertyChanged(); } }
    }

    public float ScaleX
    {
        get => _scaleX;
        set { if (_scaleX != value) { _scaleX = value; OnPropertyChanged(); } }
    }

    public float ScaleY
    {
        get => _scaleY;
        set { if (_scaleY != value) { _scaleY = value; OnPropertyChanged(); } }
    }

    public float ScaleZ
    {
        get => _scaleZ;
        set { if (_scaleZ != value) { _scaleZ = value; OnPropertyChanged(); } }
    }
}

public sealed class SpriteRendererComponent : Component
{
    private string _texturePath = "@assets://textures/hero.png";
    private string _colorHex = "#FFFFFF";
    private int _sortingOrder = 0;

    public override string TypeName => "SpriteRenderer";

    public string TexturePath
    {
        get => _texturePath;
        set { if (_texturePath != value) { _texturePath = value; OnPropertyChanged(); } }
    }

    public string ColorHex
    {
        get => _colorHex;
        set { if (_colorHex != value) { _colorHex = value; OnPropertyChanged(); } }
    }

    public int SortingOrder
    {
        get => _sortingOrder;
        set { if (_sortingOrder != value) { _sortingOrder = value; OnPropertyChanged(); } }
    }
}
