namespace GameEngine.Editor.Models;

public sealed class InteractableComponent : Component
{
    private uint _persistentId;
    private string _role = "Door";
    private string _profileId = "HospitalDoor";
    private string _assetId = "@assets://models/hospital_door.obj";
    private string _primarySocketId = "door_handle";
    private string _secondarySocketId = "";
    private uint _roomIndex;
    private float _reachDistance = 2.5f;
    private float _localBoundsX = 1.0f;
    private float _localBoundsY = 1.0f;
    private float _localBoundsZ = 1.0f;
    private bool _isEnabled = true;

    public override string TypeName => "Interactable";

    public uint PersistentId
    {
        get => _persistentId;
        set { if (_persistentId != value) { _persistentId = value; OnPropertyChanged(); } }
    }

    public string Role
    {
        get => _role;
        set { if (_role != value) { _role = value; OnPropertyChanged(); } }
    }

    public string ProfileId
    {
        get => _profileId;
        set { if (_profileId != value) { _profileId = value; OnPropertyChanged(); } }
    }

    public string AssetId
    {
        get => _assetId;
        set { if (_assetId != value) { _assetId = value; OnPropertyChanged(); } }
    }

    public string PrimarySocketId
    {
        get => _primarySocketId;
        set { if (_primarySocketId != value) { _primarySocketId = value; OnPropertyChanged(); } }
    }

    public string SecondarySocketId
    {
        get => _secondarySocketId;
        set { if (_secondarySocketId != value) { _secondarySocketId = value; OnPropertyChanged(); } }
    }

    public uint RoomIndex
    {
        get => _roomIndex;
        set { if (_roomIndex != value) { _roomIndex = value; OnPropertyChanged(); } }
    }

    public float ReachDistance
    {
        get => _reachDistance;
        set { if (_reachDistance != value) { _reachDistance = value; OnPropertyChanged(); } }
    }
    public float LocalBoundsX
    {
        get => _localBoundsX;
        set { if (_localBoundsX != value) { _localBoundsX = value; OnPropertyChanged(); } }
    }
    public float LocalBoundsY
    {
        get => _localBoundsY;
        set { if (_localBoundsY != value) { _localBoundsY = value; OnPropertyChanged(); } }
    }
    public float LocalBoundsZ
    {
        get => _localBoundsZ;
        set { if (_localBoundsZ != value) { _localBoundsZ = value; OnPropertyChanged(); } }
    }

    public bool IsEnabled
    {
        get => _isEnabled;
        set { if (_isEnabled != value) { _isEnabled = value; OnPropertyChanged(); } }
    }
}

public sealed class HingeComponent : Component
{
    private uint _doorIndex;
    private float _hingeOffsetX = -0.75f;
    private float _hingeOffsetY;
    private float _hingeOffsetZ;
    private float _closedAngleDeg;
    private float _openAngleDeg = 90.0f;
    private float _currentAngleDeg;
    private int _openDirection = 1;
    private bool _isLocked;
    private bool _isOpen;

    public override string TypeName => "Hinge";

    public uint DoorIndex
    {
        get => _doorIndex;
        set { if (_doorIndex != value) { _doorIndex = value; OnPropertyChanged(); } }
    }

    public float HingeOffsetX
    {
        get => _hingeOffsetX;
        set { if (_hingeOffsetX != value) { _hingeOffsetX = value; OnPropertyChanged(); } }
    }

    public float HingeOffsetY
    {
        get => _hingeOffsetY;
        set { if (_hingeOffsetY != value) { _hingeOffsetY = value; OnPropertyChanged(); } }
    }

    public float HingeOffsetZ
    {
        get => _hingeOffsetZ;
        set { if (_hingeOffsetZ != value) { _hingeOffsetZ = value; OnPropertyChanged(); } }
    }

    public float ClosedAngleDeg
    {
        get => _closedAngleDeg;
        set { if (_closedAngleDeg != value) { _closedAngleDeg = value; OnPropertyChanged(); } }
    }

    public float OpenAngleDeg
    {
        get => _openAngleDeg;
        set { if (_openAngleDeg != value) { _openAngleDeg = value; OnPropertyChanged(); } }
    }

    public float CurrentAngleDeg
    {
        get => _currentAngleDeg;
        set { if (_currentAngleDeg != value) { _currentAngleDeg = value; OnPropertyChanged(); } }
    }

    public int OpenDirection
    {
        get => _openDirection;
        set { if (_openDirection != value) { _openDirection = value; OnPropertyChanged(); } }
    }

    public bool IsLocked
    {
        get => _isLocked;
        set { if (_isLocked != value) { _isLocked = value; OnPropertyChanged(); } }
    }

    public bool IsOpen
    {
        get => _isOpen;
        set { if (_isOpen != value) { _isOpen = value; OnPropertyChanged(); } }
    }
}

public sealed class GurneyComponent : Component
{
    private float _lyingOffsetX;
    private float _lyingOffsetY = 1.05f;
    private float _lyingOffsetZ;
    private float _exitPrimaryX = -1.2f;
    private float _exitPrimaryZ;
    private float _exitSecondaryX = 1.2f;
    private float _exitSecondaryZ;
    private float _maxYawDeltaDeg = 70.0f;
    private float _maxPitchDeltaDeg = 45.0f;
    private bool _isOccupied;

    public override string TypeName => "Gurney";

    public float LyingOffsetX
    {
        get => _lyingOffsetX;
        set { if (_lyingOffsetX != value) { _lyingOffsetX = value; OnPropertyChanged(); } }
    }

    public float LyingOffsetY
    {
        get => _lyingOffsetY;
        set { if (_lyingOffsetY != value) { _lyingOffsetY = value; OnPropertyChanged(); } }
    }

    public float LyingOffsetZ
    {
        get => _lyingOffsetZ;
        set { if (_lyingOffsetZ != value) { _lyingOffsetZ = value; OnPropertyChanged(); } }
    }

    public float ExitPrimaryX
    {
        get => _exitPrimaryX;
        set { if (_exitPrimaryX != value) { _exitPrimaryX = value; OnPropertyChanged(); } }
    }

    public float ExitPrimaryZ
    {
        get => _exitPrimaryZ;
        set { if (_exitPrimaryZ != value) { _exitPrimaryZ = value; OnPropertyChanged(); } }
    }

    public float ExitSecondaryX
    {
        get => _exitSecondaryX;
        set { if (_exitSecondaryX != value) { _exitSecondaryX = value; OnPropertyChanged(); } }
    }

    public float ExitSecondaryZ
    {
        get => _exitSecondaryZ;
        set { if (_exitSecondaryZ != value) { _exitSecondaryZ = value; OnPropertyChanged(); } }
    }

    public float MaxYawDeltaDeg
    {
        get => _maxYawDeltaDeg;
        set { if (_maxYawDeltaDeg != value) { _maxYawDeltaDeg = value; OnPropertyChanged(); } }
    }

    public float MaxPitchDeltaDeg
    {
        get => _maxPitchDeltaDeg;
        set { if (_maxPitchDeltaDeg != value) { _maxPitchDeltaDeg = value; OnPropertyChanged(); } }
    }

    public bool IsOccupied
    {
        get => _isOccupied;
        set { if (_isOccupied != value) { _isOccupied = value; OnPropertyChanged(); } }
    }
}
