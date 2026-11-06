#include "game/fps_encounter.h"
#include <string.h>

EngineResult fps_encounter_init(
    FpsEncounterState *state,
    const FpsEncounterDesc *desc)
{
    if (state == NULL || desc == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(state, (int)FPS_ENCOUNTER_U32_ZERO, sizeof(FpsEncounterState));
    state->encounter_id = desc->encounter_id;
    state->tension_level = FPS_TENSION_CALM;
    return ENGINE_RESULT_OK;
}

EngineResult fps_encounter_trigger(
    FpsEncounterState *state,
    const FpsEncounterDesc *desc)
{
    if (state == NULL || desc == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (state->is_completed) {
        return ENGINE_RESULT_OK;
    }
    state->is_active = true;
    state->doors_locked = (desc->linked_door_id != FPS_ENCOUNTER_U32_ZERO);
    state->current_wave = FPS_ENCOUNTER_U32_ZERO;
    state->killed_in_wave = FPS_ENCOUNTER_U32_ZERO;
    state->tension_level = desc->is_boss ? FPS_TENSION_BOSS : FPS_TENSION_COMBAT;
    if (desc->wave_count > FPS_ENCOUNTER_U32_ZERO) {
        state->active_enemies = desc->waves[FPS_ENCOUNTER_U32_ZERO].spawn_count;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_encounter_record_kill(
    FpsEncounterState *state,
    const FpsEncounterDesc *desc,
    uint32_t archetype)
{
    (void)archetype;
    if (state == NULL || desc == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!state->is_active || state->is_completed) {
        return ENGINE_RESULT_OK;
    }
    if (state->active_enemies > FPS_ENCOUNTER_U32_ZERO) {
        state->active_enemies -= FPS_ENCOUNTER_U32_ONE;
    }
    state->killed_in_wave += FPS_ENCOUNTER_U32_ONE;
    state->total_killed += FPS_ENCOUNTER_U32_ONE;

    uint32_t wave = state->current_wave;
    if (wave < desc->wave_count && state->killed_in_wave >= desc->waves[wave].spawn_count) {
        uint32_t next_wave = wave + FPS_ENCOUNTER_U32_ONE;
        if (next_wave < desc->wave_count) {
            state->current_wave = next_wave;
            state->killed_in_wave = FPS_ENCOUNTER_U32_ZERO;
            state->active_enemies = desc->waves[next_wave].spawn_count;
        } else {
            state->is_active = false;
            state->is_completed = true;
            state->doors_locked = false;
            state->active_enemies = FPS_ENCOUNTER_U32_ZERO;
            state->tension_level = FPS_TENSION_CALM;
        }
    }
    return ENGINE_RESULT_OK;
}

bool fps_encounter_check_player_trigger(
    const FpsEncounterDesc *desc,
    Vec3 player_pos)
{
    if (desc == NULL) {
        return false;
    }
    return (player_pos.x >= desc->trigger_min.x && player_pos.x <= desc->trigger_max.x &&
            player_pos.y >= desc->trigger_min.y && player_pos.y <= desc->trigger_max.y &&
            player_pos.z >= desc->trigger_min.z && player_pos.z <= desc->trigger_max.z);
}

uint32_t fps_encounter_get_spawn_budget(
    const FpsEncounterState *state,
    const FpsEncounterDesc *desc)
{
    if (state == NULL || desc == NULL || !state->is_active || state->is_completed) {
        return FPS_ENCOUNTER_U32_ZERO;
    }
    uint32_t max_con = (desc->max_concurrent > FPS_ENCOUNTER_U32_ZERO)
        ? desc->max_concurrent : FPS_ENCOUNTER_MAX_CONCURRENT_DEFAULT;
    if (state->active_enemies >= max_con) {
        return FPS_ENCOUNTER_U32_ZERO;
    }
    return max_con - state->active_enemies;
}
