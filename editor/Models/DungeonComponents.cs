namespace GameEngine.Editor.Models;

public sealed class DestructibleWallComponent : Component
{
    private int _health = 3;
    private int _maxHealth = 3;
    private bool _isSecret = true;
    private float _pulseSpeed = 3.5f;
    private string _revealRoomName = "Secret Vault";

    public override string TypeName => "DestructibleWall";

    public int Health
    {
        get => _health;
        set { if (_health != value) { _health = Math.Clamp(value, 0, _maxHealth); OnPropertyChanged(); } }
    }

    public int MaxHealth
    {
        get => _maxHealth;
        set { if (_maxHealth != value) { _maxHealth = value; OnPropertyChanged(); } }
    }

    public bool IsSecret
    {
        get => _isSecret;
        set { if (_isSecret != value) { _isSecret = value; OnPropertyChanged(); } }
    }

    public float PulseSpeed
    {
        get => _pulseSpeed;
        set { if (_pulseSpeed != value) { _pulseSpeed = value; OnPropertyChanged(); } }
    }

    public string RevealRoomName
    {
        get => _revealRoomName;
        set { if (_revealRoomName != value) { _revealRoomName = value; OnPropertyChanged(); } }
    }
}

public sealed class ChestComponent : Component
{
    private string _chestType = "Golden";
    private bool _isOpened = false;
    private bool _requiresKey = false;
    private int _goldReward = 100;
    private string _itemReward = "Health Potion";

    public override string TypeName => "Chest";

    public string ChestType
    {
        get => _chestType;
        set { if (_chestType != value) { _chestType = value; OnPropertyChanged(); } }
    }

    public bool IsOpened
    {
        get => _isOpened;
        set { if (_isOpened != value) { _isOpened = value; OnPropertyChanged(); } }
    }

    public bool RequiresKey
    {
        get => _requiresKey;
        set { if (_requiresKey != value) { _requiresKey = value; OnPropertyChanged(); } }
    }

    public int GoldReward
    {
        get => _goldReward;
        set { if (_goldReward != value) { _goldReward = value; OnPropertyChanged(); } }
    }

    public string ItemReward
    {
        get => _itemReward;
        set { if (_itemReward != value) { _itemReward = value; OnPropertyChanged(); } }
    }
}

public sealed class ArmorComponent : Component
{
    private string _armorType = "Iron Plate";
    private int _defense = 22;
    private int _durability = 100;

    public override string TypeName => "Armor";

    public string ArmorType
    {
        get => _armorType;
        set { if (_armorType != value) { _armorType = value; OnPropertyChanged(); } }
    }

    public int Defense
    {
        get => _defense;
        set { if (_defense != value) { _defense = value; OnPropertyChanged(); OnPropertyChanged(nameof(DamageReduction)); } }
    }

    public int DamageReduction
    {
        get => _defense;
        set { if (_defense != value) { _defense = value; OnPropertyChanged(); OnPropertyChanged(nameof(Defense)); } }
    }

    public int Durability
    {
        get => _durability;
        set { if (_durability != value) { _durability = Math.Clamp(value, 0, 100); OnPropertyChanged(); } }
    }
}

public sealed class EnemyComponent : Component
{
    private string _enemyType = "Skeleton";
    private int _health = 45;
    private int _maxHealth = 45;
    private int _attackDamage = 12;
    private float _moveSpeed = 80.0f;
    private int _goldDrop = 25;
    private float _aggroRadius = 180.0f;
    private string _aiState = "Idle";

    public override string TypeName => "Enemy";

    public string EnemyType
    {
        get => _enemyType;
        set { if (_enemyType != value) { _enemyType = value; OnPropertyChanged(); } }
    }

    public int Health
    {
        get => _health;
        set { if (_health != value) { _health = Math.Clamp(value, 0, _maxHealth); OnPropertyChanged(); } }
    }

    public int MaxHealth
    {
        get => _maxHealth;
        set { if (_maxHealth != value) { _maxHealth = value; OnPropertyChanged(); } }
    }

    public int AttackDamage
    {
        get => _attackDamage;
        set { if (_attackDamage != value) { _attackDamage = value; OnPropertyChanged(); } }
    }

    public float MoveSpeed
    {
        get => _moveSpeed;
        set { if (_moveSpeed != value) { _moveSpeed = value; OnPropertyChanged(); } }
    }

    public int GoldDrop
    {
        get => _goldDrop;
        set { if (_goldDrop != value) { _goldDrop = value; OnPropertyChanged(); } }
    }

    public float AggroRadius
    {
        get => _aggroRadius;
        set { if (_aggroRadius != value) { _aggroRadius = value; OnPropertyChanged(); } }
    }

    public string AiState
    {
        get => _aiState;
        set { if (_aiState != value) { _aiState = value; OnPropertyChanged(); } }
    }

    public int Damage { get => _attackDamage; set => AttackDamage = value; }
    public float PatrolRange { get; set; } = 6.0f;
    public float DetectionRadius { get => _aggroRadius; set => AggroRadius = value; }
    public float AttackRange { get; set; } = 15.0f;
    public int XpReward { get => _goldDrop; set => GoldDrop = value; }
}

public sealed class GoldPickupComponent : Component
{
    private int _amount = 35;
    private bool _isCollected = false;

    public override string TypeName => "GoldPickup";

    public int Amount
    {
        get => _amount;
        set { if (_amount != value) { _amount = value; OnPropertyChanged(); } }
    }

    public bool IsCollected
    {
        get => _isCollected;
        set { if (_isCollected != value) { _isCollected = value; OnPropertyChanged(); } }
    }
}

public sealed class BowComponent : Component
{
    private int _ammo = 30;
    private int _maxAmmo = 99;
    private int _damage = 20;
    private float _arrowSpeed = 450.0f;
    private float _fireRate = 0.25f;

    public override string TypeName => "Bow";

    public int Ammo
    {
        get => _ammo;
        set { if (_ammo != value) { _ammo = Math.Clamp(value, 0, _maxAmmo); OnPropertyChanged(); } }
    }

    public int MaxAmmo
    {
        get => _maxAmmo;
        set { if (_maxAmmo != value) { _maxAmmo = value; OnPropertyChanged(); } }
    }

    public int Damage
    {
        get => _damage;
        set { if (_damage != value) { _damage = value; OnPropertyChanged(); } }
    }

    public float ArrowSpeed
    {
        get => _arrowSpeed;
        set { if (_arrowSpeed != value) { _arrowSpeed = value; OnPropertyChanged(); } }
    }

    public float FireRate
    {
        get => _fireRate;
        set { if (_fireRate != value) { _fireRate = Math.Max(0.05f, value); OnPropertyChanged(); } }
    }
}
