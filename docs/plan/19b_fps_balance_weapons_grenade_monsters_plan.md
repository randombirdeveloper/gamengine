# FPS Balance, Weapons, Grenade and Monsters Plan

## 1. Overview and Scope

This document details the architectural plan for Work Packages B00, B01, B02, and B03:
- Package B00: Shotgun effective range reduction and close-range damage boost.
- Package B01: Per-weapon recoil curves, spread dynamics, and control tuning.
- Package B02: Grenade explosion damage increase, blast radius expansion, and player self-damage verification.
- Package B03: Monster difficulty overhaul (health, speed, damage, sensory detection, and reaction times).

All balance changes are codified in `data/configs/` with paired `#define` defaults in domain headers, maintaining zero magic literals and zero comments.

## 2. Package B00: Shotgun Range and Close Damage Rebalance

### 2.1 Current State vs Required Behavior
- Current: Shotgun has range `150.0f`, pellet count `8U`, damage `18U` per pellet. Total potential damage is `144U`, and pellets travel across entire rooms without meaningful falloff.
- Target: Shotgun must behave as a high-risk, high-reward close-quarters weapon. Range is reduced to `20.0f` meters. Point-blank damage is boosted to `28U` per pellet (`8 * 28 = 224U` total potential damage), capable of eliminating light monsters in a single well-aimed blast. Beyond close range, spread dispersion and range cutoff dramatically degrade damage.

### 2.2 Configuration and Definition Updates
In `data/configs/fps_weapons.cfg`:
```ini
[fps.shotgun]
stats = (28.0, 28.0, 8.0, 32.0)
timing = (0.75, 2.4, 8.0, 20.0)
recoil = (1.80, 0.45, 3.5, 18.0)
spread = (3.5, 0.3, 7.5, 2.0)
```

In `examples/fps/src/game/fps_defs.h`:
```c
#define FPS_SHOTGUN_PELLET_COUNT ((uint32_t)8U)
#define FPS_SHOTGUN_PELLET_DAMAGE ((uint32_t)28U)
#define FPS_SHOTGUN_RANGE ((float)20.0f)
#define FPS_SHOTGUN_RECOIL ((float)1.80f)
```

In `fps_shot.c`:
Pellet tracing terminates at `profile->range` (`20.0f`), preventing long-range snipes.

## 3. Package B01: Recoil and Spread Profiles

### 3.1 Recoil and Spread Physics
`FpsRecoilState` integrates pitch kick, yaw displacement, and cone spread:
- Pitch climbs per shot, clamped to `recoil_limit_degrees`.
- Yaw applies directional bias per weapon burst index.
- Spread widens by `spread_step_degrees` per shot up to `spread_limit_degrees`.
- Recovery smoothly decays pitch, yaw, and spread via `recoil_recovery` and `spread_recovery`.

### 3.2 Per-Weapon Profiles
In `data/configs/fps_weapons.cfg`:
- AK-47:
  - Recoil: `(0.72, 0.26, 6.0, 14.0)`
  - Spread: `(0.09, 0.15, 3.8, 2.8)`
  - Behavior: Strong initial climb, characteristic horizontal sway after shot 4.
- P90:
  - Recoil: `(0.32, 0.32, 8.5, 9.5)`
  - Spread: `(0.14, 0.08, 3.2, 3.5)`
  - Behavior: Low vertical climb, rapid horizontal cyclic jitter, controllable full-auto spray.
- Glock:
  - Recoil: `(0.50, 0.12, 11.0, 7.5)`
  - Spread: `(0.04, 0.12, 2.2, 4.5)`
  - Behavior: Snappy semi-auto vertical pop, extremely fast settling between taps.
- Shotgun:
  - Recoil: `(1.80, 0.45, 3.5, 18.0)`
  - Spread: `(3.5, 0.3, 7.5, 2.0)`
  - Behavior: Violent muzzle rise and substantial kick requiring deliberate pacing.
- Sniper:
  - Recoil: `(5.2, 0.8, 2.5, 16.0)`
  - Spread: `(4.8, 1.6, 6.5, 1.2)`
  - Behavior: Massive single-shot displacement, knocks crosshair out of scope alignment.

In `fps_recoil.c`:
`compute_yaw_kick` incorporates a dedicated clause for `FPS_WEAPON_SNIPER` providing subtle lateral kick on un-scoped shots.

## 4. Package B02: Grenade Damage, Radius and Self-Damage

### 4.1 Parameter Overhaul
In `data/configs/fps_interactions.cfg`:
```ini
[fps.throwable]
grenade_damage = 280
grenade_radius = 8.5
grenade_shake_amplitude_degrees = 6.0
grenade_shake_radius = 12.0
```

In `examples/fps/src/game/fps_throwables_defs.h`:
```c
#define FPS_GRENADE_DAMAGE_DEFAULT 280U
#define FPS_GRENADE_RADIUS_DEFAULT 8.5f
```

### 4.2 Self-Damage Mechanics
In `fps_game_items.c`:
`apply_grenade` evaluates player proximity:
1. Computes line-of-sight between explosion position and player eye position via `line_visible`.
2. Computes distance falloff ratio:
   `ratio = 1.0f - (player_distance / explosion_radius)`.
3. Computes raw damage:
   `raw_damage = (uint32_t)((float)explosion->damage * ratio)`.
4. Mitigates damage through player armor defense via `fps_equipment_get_total_defense`.
5. Applies damage to player via `fps_player_apply_damage`.
6. Sets `game->is_game_over = true` if `player->health == 0U`.
7. Applies screen pitch shake proportional to proximity.

## 5. Package B03: Monster AI Difficulty and Damage Overhaul

### 5.1 Monster Attributes Overhaul
In `examples/fps/src/game/fps_monster_defs.h`:

| Monster Kind | Health (HP) | Speed (m/s) | Damage | Detection (m) | Hearing Multiplier |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Zombie | 150U | 4.2f | 28U | 28.0f | 1.50f |
| Crawler | 90U | 8.0f | 38U | 32.0f | 1.80f |
| Tank | 450U | 2.8f | 60U | 24.0f | 1.20f |
| Golem | 550U | 3.0f | 70U | 28.0f | 1.35f |
| Mutant | 190U | 5.8f | 42U | 30.0f | 1.60f |
| Brute | 320U | 3.6f | 50U | 26.0f | 1.40f |

### 5.2 Sensory and AI State Acceleration
In `fps_monster_defs.h`:
```c
#define FPS_ATTACK_DIST_DEFAULT ((float)2.4f)
#define FPS_ATTACK_COOLDOWN_DEFAULT ((float)0.75f)
#define FPS_ALERT_DURATION ((float)1.2f)
#define FPS_GROWL_INTERVAL ((float)3.5f)
```

In `fps_monster.c`:
- `FPS_ALERT_DURATION` reduced from `2.5f` to `1.2f`: monsters transition from alert to active pursuit more than twice as fast.
- `FPS_ATTACK_COOLDOWN_DEFAULT` reduced from `1.05f` to `0.75f`: monsters attack with significantly higher frequency once within melee reach.
- Attack distance slightly increased to `2.4f` to prevent players from easily backpedaling out of monster swings.

## 6. Verification and Test Fixtures

### 6.1 Unit and Boundary Tests
New test cases added to `examples/fps/tests/game/`:
1. `test_fps_shotgun_damage_and_range_cutoff`:
   Asserts point-blank shot deals `224U` total damage, and shot at `21.0f` meters deals zero damage due to range boundary.
2. `test_fps_recoil_profiles_distinct`:
   Asserts AK-47, P90, Glock, Shotgun, and Sniper produce distinct pitch and yaw vectors matching specification.
3. `test_fps_grenade_increased_damage_and_self_damage`:
   Asserts grenade detonation at `2.0m` inflicts heavy damage on monsters and inflicts proportional self-damage on the player.
4. `test_fps_monster_difficulty_and_reaction_speed`:
   Asserts all 6 monster types instantiate with upgraded HP, speed, and damage, and alert timer elapses within `1.2s`.
