# HospitalFPS Vertical Slice

## 1. Overview and Scope

Phase D defines the structure, mission flow, objective logic, encounter dynamics, and progression systems for a 20-30 minute playable vertical slice of HospitalFPS.

## 2. Level Progression and Section Flow

The complete vertical slice consists of seven interconnected sections:
1. Hospital Entrance
   - Movement, look, and interaction tutorial.
   - Initial physics object carrying.
   - Checkpoint 1 registration.
2. Reception Hall
   - Glock firearm pickup.
   - Initial low-threat Zombie encounter.
   - Main electrical power restoration objective.
3. Patient Ward Corridor
   - Loadout choice between AK-47, P90, or Shotgun.
   - Two-phase encounter with Crawler and Mutant variants.
   - Flashbang tactical mechanics tutorial.
4. Service and Storage Wing
   - Security Keycard collection objective.
   - Physical barricade and door clearance interactions.
   - Checkpoint 2 registration.
5. Operating Room Approach
   - Hand grenade tutorial and cluster encounter.
   - Golem and Tank monster threats.
   - Resource and ammunition scarcity management.
6. Operating Theater Finale
   - Brute monster climactic boss encounter.
   - Checkpoint 3 registration.
   - Emergency perimeter blast doors unlock.
7. Evacuation Courtyard
   - Extraction zone arrival.
   - End of mission summary screen showing time, kills, accuracy, damage, and resource usage.

## 3. Objective Subsystem

Objective state structure:

```c
typedef struct FpsObjectiveState {
    uint32_t objective_id;
    FpsObjectiveStatus status;
    uint32_t current_count;
    uint32_t required_count;
} FpsObjectiveState;
```

Objective types:
- `ReachVolume`: Triggers when player bounds enter a spatial box.
- `InteractEntity`: Triggers on activation of a designated entity.
- `CollectItem`: Triggers upon picking up key items or weapons.
- `KillEncounter`: Triggers when an encounter group is eliminated.
- `ActivateSystem`: Triggers on terminal or breaker switches.
- `Escape`: Triggers on entering the final evacuation zone.

Status states: `Locked`, `Active`, `Completed`, `Failed`.

Rules:
- Objectives are loaded from scene and config data files.
- Hardcoded entity name strings in C source code are prohibited.
- Objective state transitions consume semantic gameplay events.

## 4. Encounter Subsystem

Encounter specifications:
- Bounding trigger volume.
- Spawn entity groups and monster archetypes.
- Maximum concurrent active enemy cap.
- Reinforcement wave trigger thresholds.
- Encounter completion requirements.
- Linked security door locking and unlocking.
- Associated checkpoint activation.
- Dynamic combat music tension level.

Rules:
- Spawn points are authorable scene entities.
- Spawn randomization is deterministic and driven by level random seed.

## 5. Tutorial Subsystem

Tutorial guidance uses semantic fact identifiers:
- `movement`: Basic locomotion controls.
- `interact`: Object and door interaction.
- `pickup_weapon`: Firearm pickup and slot allocation.
- `reload`: Magazine reload mechanics.
- `flash`: Flashbang blind and disorient mechanics.
- `grenade`: Explosive projectile fuse and trajectory.
- `cube_throw`: Kinetic throwable manipulation.
- `checkpoint`: Progression milestone saving.

Rules:
- Facts persist in player save profiles once seen.
- Action prompt strings are resolved dynamically from active keybindings.
- Hardcoded key letters in UI text are forbidden.

## 6. Acceptance Criteria

- The level can be completed from start to finish without soft-locks.
- Checkpoints restore accurate world, inventory, and objective state.
- Tutorial prompts reflect custom keybindings accurately.
- Missing or dropped key items never prevent level completion.
- Automated encounter tests pass deterministically across 10 distinct random seeds.
