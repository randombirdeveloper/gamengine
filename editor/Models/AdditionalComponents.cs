namespace GameEngine.Editor.Models;

public sealed class ColliderComponent : Component
{
    private string _shapeType = "Box2D";
    private float _sizeX = 32.0f;
    private float _sizeY = 32.0f;
    private bool _isTrigger = false;

    public override string TypeName => "Collider";

    public string ShapeType
    {
        get => _shapeType;
        set { if (_shapeType != value) { _shapeType = value; OnPropertyChanged(); } }
    }

    public float SizeX
    {
        get => _sizeX;
        set { if (_sizeX != value) { _sizeX = value; OnPropertyChanged(); } }
    }

    public float SizeY
    {
        get => _sizeY;
        set { if (_sizeY != value) { _sizeY = value; OnPropertyChanged(); } }
    }

    public bool IsTrigger
    {
        get => _isTrigger;
        set { if (_isTrigger != value) { _isTrigger = value; OnPropertyChanged(); } }
    }
}

public sealed class RigidbodyComponent : Component
{
    private string _bodyType = "Dynamic";
    private float _mass = 1.0f;
    private float _gravityScale = 1.0f;
    private bool _useGravity = true;

    public override string TypeName => "Rigidbody";

    public string BodyType
    {
        get => _bodyType;
        set { if (_bodyType != value) { _bodyType = value; OnPropertyChanged(); } }
    }

    public float Mass
    {
        get => _mass;
        set { if (_mass != value) { _mass = value; OnPropertyChanged(); } }
    }

    public float GravityScale
    {
        get => _gravityScale;
        set { if (_gravityScale != value) { _gravityScale = value; OnPropertyChanged(); } }
    }

    public bool UseGravity
    {
        get => _useGravity;
        set { if (_useGravity != value) { _useGravity = value; OnPropertyChanged(); } }
    }
}

public sealed class LightComponent : Component
{
    private string _lightType = "Point";
    private string _colorHex = "#FFDD88";
    private float _intensity = 1.5f;
    private float _range = 150.0f;

    public override string TypeName => "Light";

    public string LightType
    {
        get => _lightType;
        set { if (_lightType != value) { _lightType = value; OnPropertyChanged(); } }
    }

    public string ColorHex
    {
        get => _colorHex;
        set { if (_colorHex != value) { _colorHex = value; OnPropertyChanged(); } }
    }

    public float Intensity
    {
        get => _intensity;
        set { if (_intensity != value) { _intensity = value; OnPropertyChanged(); } }
    }

    public float Range
    {
        get => _range;
        set { if (_range != value) { _range = value; OnPropertyChanged(); } }
    }
}

public sealed class CameraComponent : Component
{
    private string _projection = "Orthographic";
    private float _fovOrSize = 5.0f;
    private float _nearPlane = 0.1f;
    private float _farPlane = 1000.0f;

    public override string TypeName => "Camera";

    public string Projection
    {
        get => _projection;
        set { if (_projection != value) { _projection = value; OnPropertyChanged(); } }
    }

    public float FovOrSize
    {
        get => _fovOrSize;
        set { if (_fovOrSize != value) { _fovOrSize = value; OnPropertyChanged(); } }
    }

    public float NearPlane
    {
        get => _nearPlane;
        set { if (_nearPlane != value) { _nearPlane = value; OnPropertyChanged(); } }
    }

    public float FarPlane
    {
        get => _farPlane;
        set { if (_farPlane != value) { _farPlane = value; OnPropertyChanged(); } }
    }
}

public sealed class ScriptComponent : Component
{
    private string _scriptFile = "@scripts://player_movement.c";

    public override string TypeName => "ScriptComponent";

    public string ScriptFile
    {
        get => _scriptFile;
        set { if (_scriptFile != value) { _scriptFile = value; OnPropertyChanged(); } }
    }
}
