using System.Numerics;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public sealed class FpsBullet
{
    public Vector3 Position { get; set; }
    public Vector3 Velocity { get; set; }
    public float Life { get; set; } = 1.2f;
    public bool IsPlayerBullet { get; set; } = true;
    public int Damage { get; set; } = 38;
    public bool IsMelee { get; set; }
}

public sealed class FpsWeaponSlotState
{
    public string Name { get; set; } = "AK-47";
    public string MeshPath { get; set; } = "@assets://models/ak47.obj";
    public int MagAmmo { get; set; } = 30;
    public int MagCapacity { get; set; } = 30;
    public int ReserveAmmo { get; set; } = 150;
    public int Damage { get; set; } = 38;
    public float FireRate { get; set; } = 0.105f;
    public float ReloadDuration { get; set; } = 1.85f;
    public float Recoil { get; set; } = 0.65f;
    public bool IsMelee { get; set; }
    public string SfxFire { get; set; } = "sfx_rifle_shot.wav";
}

public sealed class FpsEquipmentState
{
    public bool HasHelmet { get; set; } = true;
    public bool HasJacket { get; set; } = true;
    public bool HasJeans { get; set; } = true;
    public bool HasBoots { get; set; } = true;
    public bool HasGloves { get; set; } = true;
    public bool HasBackpack { get; set; } = false;

    public int GetTotalDefense()
    {
        int def = 0;
        if (HasHelmet) def += 35;
        if (HasJacket) def += 50;
        if (HasJeans) def += 15;
        if (HasBoots) def += 10;
        if (HasGloves) def += 5;
        return def;
    }
}

public sealed class FpsSimulationState
{
    public float Yaw { get; set; }
    public float Pitch { get; set; } = 2.0f;
    public float VelocityY { get; set; }
    public bool IsGrounded { get; set; } = true;
    public int Stance { get; set; } = 0;
    public bool IsCrouching => Stance == 1;
    public bool IsProne => Stance == 2;
    public bool IsSneaking => Stance == 3;
    public bool IsThirdPerson { get; set; }
    public bool IsInventoryOpen { get; set; }
    public bool IsAds { get; set; }
    public bool IsAdsKeyToggled { get; set; }
    public int ActiveWeaponIndex { get; set; } = 0;
    public List<FpsWeaponSlotState> Weapons { get; } = [];
    public FpsEquipmentState Equipment { get; } = new();

    public int Armor { get; set; } = 50;
    public int Helmet { get; set; } = 35;
    public int Score { get; set; }
    public float ReloadTimer { get; set; }
    public float FireCooldown { get; set; }
    public float RecoilKick { get; set; }
    public float MuzzleFlashTimer { get; set; }
    public float HitMarkerTimer { get; set; }
    public float StepTimer { get; set; }
    public float NoiseRadius { get; set; }
    public float DamageFlashTimer { get; set; }
    public float JumpScareTimer { get; set; }

    public List<FpsBullet> Bullets { get; } = [];
    public Dictionary<Entity, float> RespawnTimers { get; } = [];
    public Dictionary<Entity, float> InitialX { get; } = [];
    public Dictionary<Entity, float> EnemyFireCooldowns { get; } = [];
    public Dictionary<Entity, float> MonsterGrowlTimers { get; } = [];
    public HashSet<Entity> AmbushTriggered { get; } = [];

    public FpsWeaponSlotState ActiveWeapon => (ActiveWeaponIndex >= 0 && ActiveWeaponIndex < Weapons.Count) ? Weapons[ActiveWeaponIndex] : Weapons[0];
}
