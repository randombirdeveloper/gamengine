namespace GameEngine.Editor.Models;

public sealed class AudioSourceComponent : Component
{
    private string _clipPath = "@assets://audio/theme.wav";
    private float _volume = 0.8f;
    private float _pitch = 1.0f;
    private bool _loop = true;
    private bool _playOnAwake = true;

    public override string TypeName => "AudioSource";

    public string ClipPath
    {
        get => _clipPath;
        set { if (_clipPath != value) { _clipPath = value; OnPropertyChanged(); } }
    }

    public float Volume
    {
        get => _volume;
        set { if (_volume != value) { _volume = Math.Clamp(value, 0.0f, 1.0f); OnPropertyChanged(); } }
    }

    public float Pitch
    {
        get => _pitch;
        set { if (_pitch != value) { _pitch = Math.Clamp(value, 0.1f, 3.0f); OnPropertyChanged(); } }
    }

    public bool Loop
    {
        get => _loop;
        set { if (_loop != value) { _loop = value; OnPropertyChanged(); } }
    }

    public bool PlayOnAwake
    {
        get => _playOnAwake;
        set { if (_playOnAwake != value) { _playOnAwake = value; OnPropertyChanged(); } }
    }
}

public sealed class CameraFollowComponent : Component
{
    private string _targetEntityName = "Player";
    private float _smoothSpeed = 5.0f;
    private float _offsetX = 0.0f;
    private float _offsetY = 50.0f;

    public override string TypeName => "CameraFollow";

    public string TargetEntityName
    {
        get => _targetEntityName;
        set { if (_targetEntityName != value) { _targetEntityName = value; OnPropertyChanged(); } }
    }

    public float SmoothSpeed
    {
        get => _smoothSpeed;
        set { if (_smoothSpeed != value) { _smoothSpeed = value; OnPropertyChanged(); } }
    }

    public float OffsetX
    {
        get => _offsetX;
        set { if (_offsetX != value) { _offsetX = value; OnPropertyChanged(); } }
    }

    public float OffsetY
    {
        get => _offsetY;
        set { if (_offsetY != value) { _offsetY = value; OnPropertyChanged(); } }
    }
}

public sealed class TilemapComponent : Component
{
    private string _tileAtlasPath = "@assets://textures/tiles.png";
    private int _gridWidth = 32;
    private int _gridHeight = 32;
    private int _tileSize = 16;

    public override string TypeName => "Tilemap";

    public string TileAtlasPath
    {
        get => _tileAtlasPath;
        set { if (_tileAtlasPath != value) { _tileAtlasPath = value; OnPropertyChanged(); } }
    }

    public int GridWidth
    {
        get => _gridWidth;
        set { if (_gridWidth != value) { _gridWidth = value; OnPropertyChanged(); } }
    }

    public int GridHeight
    {
        get => _gridHeight;
        set { if (_gridHeight != value) { _gridHeight = value; OnPropertyChanged(); } }
    }

    public int TileSize
    {
        get => _tileSize;
        set { if (_tileSize != value) { _tileSize = value; OnPropertyChanged(); } }
    }

    public Dictionary<long, int> Tiles { get; } = new();
    public int TileCount => Tiles.Count;

    public static (int X, int Y) UnpackCoord(long key) => ((int)(key >> 32), (int)(uint)key);

    public void SetTile(int x, int y, int tileId)
    {
        long key = PackCoord(x, y);
        if (tileId <= 0) { Tiles.Remove(key); }
        else { Tiles[key] = tileId; }
        OnPropertyChanged(nameof(Tiles));
    }

    public int GetTile(int x, int y)
    {
        return Tiles.TryGetValue(PackCoord(x, y), out int id) ? id : 0;
    }

    public void ClearAllTiles()
    {
        Tiles.Clear();
        OnPropertyChanged(nameof(Tiles));
    }

    private static long PackCoord(int x, int y) => ((long)x << 32) | (uint)y;
}
