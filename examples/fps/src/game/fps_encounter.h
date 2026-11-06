#ifndef GAME_FPS_ENCOUNTER_H
#define GAME_FPS_ENCOUNTER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_encounter_defs.h"
#include "math/vec3.h"

typedef struct FpsSpawnPoint {
    Vec3 position;
    uint32_t archetype;
} FpsSpawnPoint;

typedef struct FpsEncounterWave {
    uint32_t spawn_count;
    FpsSpawnPoint spawns[FPS_ENCOUNTER_MAX_SPAWNS];
} FpsEncounterWave;

typedef struct FpsEncounterDesc {
    uint32_t encounter_id;
    uint32_t section_id;
    Vec3 trigger_min;
    Vec3 trigger_max;
    uint32_t max_concurrent;
    uint32_t wave_count;
    FpsEncounterWave waves[FPS_ENCOUNTER_MAX_WAVES];
    uint32_t linked_door_id;
    uint32_t checkpoint_id;
    bool is_boss;
} FpsEncounterDesc;

typedef struct FpsEncounterState {
    uint32_t encounter_id;
    bool is_active;
    bool is_completed;
    bool doors_locked;
    uint32_t current_wave;
    uint32_t active_enemies;
    uint32_t killed_in_wave;
    uint32_t total_killed;
    uint32_t tension_level;
} FpsEncounterState;

ENGINE_NODISCARD EngineResult fps_encounter_init(
    FpsEncounterState *state,
    const FpsEncounterDesc *desc);

ENGINE_NODISCARD EngineResult fps_encounter_trigger(
    FpsEncounterState *state,
    const FpsEncounterDesc *desc);

ENGINE_NODISCARD EngineResult fps_encounter_record_kill(
    FpsEncounterState *state,
    const FpsEncounterDesc *desc,
    uint32_t archetype);

ENGINE_NODISCARD bool fps_encounter_check_player_trigger(
    const FpsEncounterDesc *desc,
    Vec3 player_pos);

ENGINE_NODISCARD uint32_t fps_encounter_get_spawn_budget(
    const FpsEncounterState *state,
    const FpsEncounterDesc *desc);

#endif
