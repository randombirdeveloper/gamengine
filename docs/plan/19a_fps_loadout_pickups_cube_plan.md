# FPS Loadout, Ground Pickups and Cube Plan

## 1. Overview and Scope

This document details the architectural plan for Work Packages L00, L01, and C00:
- Package L00: Two-firearm loadout model, slot mapping (keys 1 and 2 for firearms, key 3 for knife), swap and ground drop rules.
- Package L01: Start state configuration where player begins with knife only, and all five firearms lie on the floor near spawn.
- Package C00: Cube (rock) pickup bug root-cause analysis, viewmodel decoupling, and clean throwable behavior.

All implementations strictly target `examples/fps/` and `data/` while preserving pure ISO C17 compliance, zero comments, zero magic literals, and files under 300 lines.

## 2. Package L00: Two-Firearm Loadout Model

### 2.1 Problem Analysis
Currently, `FpsWeaponInventory` treats `slots[FPS_WEAPON_COUNT]` as a direct mapping from weapon index to slot index (0: AK-47, 1: P90, 2: Glock, 3: Knife, 4: Shotgun, 5: Sniper). Key presses 1 through 6 activate the corresponding weapon directly if unlocked.
When picking up a new firearm, `fps_weapon_pickups_interact` executes an ad-hoc drop heuristic that drops either the active firearm or the first unlocked firearm, allowing only one firearm to be held alongside the knife.

### 2.2 Loadout Model Design
The player can carry at most two firearms in designated loadout slots:
- Slot 1 (`FPS_LOADOUT_SLOT_PRIMARY = 0U`): Primary firearm slot.
- Slot 2 (`FPS_LOADOUT_SLOT_SECONDARY = 1U`): Secondary firearm slot.
- Knife (`FPS_LOADOUT_SLOT_KNIFE = 2U`): Always-available melee weapon, mapped to key 3.

```c
#define FPS_LOADOUT_FIREARM_CAPACITY 2U
#define FPS_LOADOUT_SLOT_PRIMARY 0U
#define FPS_LOADOUT_SLOT_SECONDARY 1U
#define FPS_LOADOUT_SLOT_KNIFE 2U
#define FPS_LOADOUT_SLOT_NONE UINT32_MAX
```

In `FpsWeaponInventory`:
```c
typedef struct FpsWeaponInventory {
    FpsWeaponSettings settings;
    FpsWeaponSlot slots[FPS_WEAPON_COUNT];
    uint32_t loadout[FPS_LOADOUT_FIREARM_CAPACITY];
    uint32_t active_loadout_slot;
    uint32_t active_slot;
    float recoil_kick;
    FpsRecoilState recoil;
    FpsMeleeState melee;
    FpsViewmodelAnimState vm_anim;
    FpsAimState aim;
    FpsScopeSwayState sway;
} FpsWeaponInventory;
```

`loadout[0]` and `loadout[1]` store either a firearm weapon type (`FPS_WEAPON_AK47`, `FPS_WEAPON_P90`, `FPS_WEAPON_GLOCK`, `FPS_WEAPON_SHOTGUN`, `FPS_WEAPON_SNIPER`) or `FPS_WEAPON_COUNT` when empty.
`active_loadout_slot` indicates which loadout slot is currently selected (`0`, `1`, or `FPS_LOADOUT_SLOT_KNIFE`).
`active_slot` remains the resolved active weapon type (`0..5`) to preserve downstream rendering, audio, and physics contracts.

### 2.3 Keybind Mapping
In `fps_game_events.c` and `fps_input.c`:
- Key 1 (`PLATFORM_SCANCODE_1`): selects firearm in `loadout[0]` if not empty.
- Key 2 (`PLATFORM_SCANCODE_2`): selects firearm in `loadout[1]` if not empty.
- Key 3 (`PLATFORM_SCANCODE_3`): selects `FPS_WEAPON_KNIFE`.
- Keys 4, 5, 6: ignored or unbound for weapon switching.

### 2.4 Pickup, Swap and Ground Drop Rules
When player interacts with a firearm ground pickup of type `W`:
1. If `W` matches a firearm already in `loadout[0]` or `loadout[1]`:
   - Transfer ammo up to reserve limit (`FPS_PICKUP_RESULT_AMMO` or `FPS_PICKUP_RESULT_FULL`).
2. If `loadout[0]` is empty:
   - Assign `loadout[0] = W`.
   - Unlock `slots[W]`, initialize magazine and reserve ammo from pickup.
   - Switch active weapon to `W`.
3. Else if `loadout[1]` is empty:
   - Assign `loadout[1] = W`.
   - Unlock `slots[W]`, initialize magazine and reserve ammo from pickup.
   - Switch active weapon to `W`.
4. If both `loadout[0]` and `loadout[1]` are occupied (carrying 2 firearms):
   - Determine victim slot to drop:
     - If active weapon is in `loadout[0]`: replace `loadout[0]`.
     - If active weapon is in `loadout[1]`: replace `loadout[1]`.
     - If active weapon is `FPS_WEAPON_KNIFE`: replace `loadout[0]` (or the most recently active firearm slot).
   - Let dropped weapon type be `D = loadout[victim_slot]`.
   - Cancel reload and attacks on `D`.
   - Spawn dropped pickup at player position via `fps_weapon_pickups_spawn_dropped` with preserved `current_mag` and `reserve_ammo`.
   - Lock `slots[D]`, reset its ammo fields.
   - Assign `loadout[victim_slot] = W`.
   - Unlock `slots[W]` with pickup's ammo, switch active weapon to `W`.

The knife cannot be dropped under any circumstance.

## 3. Package L01: World Start State and Ground Weapons

### 3.1 Initial Player Loadout
In `fps_game_lifecycle.c`:
- `game->weapons.loadout[0] = FPS_WEAPON_COUNT;`
- `game->weapons.loadout[1] = FPS_WEAPON_COUNT;`
- `game->weapons.active_loadout_slot = FPS_LOADOUT_SLOT_KNIFE;`
- `game->weapons.active_slot = FPS_WEAPON_KNIFE;`
- For all firearm types `w` (`0, 1, 2, 4, 5`):
  - `game->weapons.slots[w].is_unlocked = false;`
  - `game->weapons.slots[w].current_mag = 0U;`
  - `game->weapons.slots[w].reserve_ammo = 0U;`
- For knife (`FPS_WEAPON_KNIFE = 3U`):
  - `game->weapons.slots[FPS_WEAPON_KNIFE].is_unlocked = true;`

### 3.2 Floor Pickup Placement
In `fps_weapon_pickups.c` and `fps_weapon_pickups_defs.h`:
Spawn all 5 firearms around `player_spawn` in Room 0 within clear interaction reach:
```c
#define FPS_INITIAL_GROUND_WEAPONS_COUNT 5U
```

Layout in front of spawn:
- AK-47: offset `(-1.6f, floor_y, 2.0f)`
- P90: offset `(-0.8f, floor_y, 2.2f)`
- Glock: offset `(0.0f, floor_y, 2.4f)`
- Shotgun: offset `(0.8f, floor_y, 2.2f)`
- Sniper: offset `(1.6f, floor_y, 2.0f)`

All initial firearm pickups are initialized with standard magazine capacity and reserve ammo from `FpsWeaponSettings`.

## 4. Package C00: Cube Bug Root Cause Analysis and Fix

### 4.1 Root Cause Identification
1. In `fps_gpu_draw.c` at line 248:
   `if (game->throwables.inventory[FPS_THROWABLE_KIND_ROCK] > FPS_U32_ZERO) { return ENGINE_RESULT_OK; }`
   When a rock/cube pickup is acquired, this early exit bypasses `fps_character_animation_arms`, viewmodel pose resolution, and weapon mesh rendering.
2. In `fps_gpu_draw_items.c` lines 11-21:
   The renderer draws a floating spinning cube directly in front of the camera using camera orientation without arms or hand sockets.
3. In `fps_game.c`:
   The player's active firearm or knife remained functionally equipped under the hood. Firing or swinging executed invisible attacks with mismatching sound and animations.
4. Result:
   Picking up the cube caused the entire first-person viewmodel and arms to vanish, placing the game in an unrecoverable half-selected state.

### 4.2 Fix Design
1. Delete the viewmodel suppression check from `fps_gpu_draw.c`. The held weapon and arms must continue to render normally when carrying a rock/cube in inventory.
2. The cube is an offhand throwable item, identical in behavior to grenades and flashbangs:
   - Carried count lives in `game->throwables.inventory[FPS_THROWABLE_KIND_ROCK]`.
   - Max capacity governed by `FPS_THROWABLE_ROCK_CARRY_CAPACITY` (1U).
   - Thrown via dedicated input `input->throw_rock` (key 'V' or throwable action).
3. Delete the camera-floating spinning cube from `fps_gpu_draw_items.c`.
4. Ballistic flight, surface bounce, monster kinetic impact, and ground re-spawn on landing remain fully functional via `fps_game_items.c`.
5. Interaction state properly acknowledges `FPS_INTERACT_ACTION_ROCK_PICKUP` without altering active weapon slot.

## 5. Verification and Test Fixtures

### 5.1 Unit and Integration Tests
New test cases added to `examples/fps/tests/game/`:
1. `test_fps_loadout_initial_knife_only`:
   Asserts player starts with knife equipped, loadout slots empty, and all 5 firearms locked.
2. `test_fps_loadout_pickups_first_and_second`:
   Asserts picking up firearm 1 fills `loadout[0]`, picking up firearm 2 fills `loadout[1]`, both switch properly via keys 1 and 2.
3. `test_fps_loadout_drop_third_firearm`:
   Asserts picking up a third firearm drops the active firearm to the ground with preserved ammo, fills the slot with the new weapon, and never drops the knife.
4. `test_fps_cube_pickup_retains_viewmodel`:
   Asserts `fps_gpu_draw_weapon` succeeds and draws arms when `inventory[FPS_THROWABLE_KIND_ROCK] > 0`.
5. `test_fps_cube_throw_and_repickup`:
   Asserts throwing cube decrements inventory, spawns ballistic projectile, lands on ground, and allows clean re-pickup.
