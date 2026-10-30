#include "game/dungeon_wall.h"
#include <math.h>

EngineResult dungeon_wall_system_init(DungeonWallSystem *sys)
{
    if (sys == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    sys->count = DUNGEON_WALL_ZERO_U32;
    for (uint32_t i = DUNGEON_WALL_ZERO_U32; i < DUNGEON_WALL_MAX_COUNT; i += DUNGEON_WALL_ONE_U32) {
        sys->walls[i].grid_x = DUNGEON_WALL_ZERO_U32;
        sys->walls[i].grid_y = DUNGEON_WALL_ZERO_U32;
        sys->walls[i].health = DUNGEON_WALL_HP_MAX;
        sys->walls[i].state = DUNGEON_WALL_STATE_INTACT;
        sys->walls[i].is_secret = false;
    }
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_wall_system_add(
    DungeonWallSystem *sys,
    uint32_t x,
    uint32_t y,
    bool is_secret)
{
    if (sys == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (sys->count >= DUNGEON_WALL_MAX_COUNT) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    for (uint32_t i = DUNGEON_WALL_ZERO_U32; i < sys->count; i += DUNGEON_WALL_ONE_U32) {
        if (sys->walls[i].grid_x == x && sys->walls[i].grid_y == y) {
            return ENGINE_RESULT_OK;
        }
    }
    uint32_t idx = sys->count;
    sys->walls[idx].grid_x = x;
    sys->walls[idx].grid_y = y;
    sys->walls[idx].health = DUNGEON_WALL_HP_MAX;
    sys->walls[idx].state = DUNGEON_WALL_STATE_INTACT;
    sys->walls[idx].is_secret = is_secret;
    sys->count += DUNGEON_WALL_ONE_U32;
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_wall_system_hit(
    DungeonWallSystem *sys,
    uint32_t x,
    uint32_t y,
    bool *out_destroyed)
{
    if (sys == NULL || out_destroyed == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_destroyed = false;
    for (uint32_t i = DUNGEON_WALL_ZERO_U32; i < sys->count; i += DUNGEON_WALL_ONE_U32) {
        if (sys->walls[i].grid_x == x && sys->walls[i].grid_y == y) {
            if (sys->walls[i].health > DUNGEON_WALL_HP_DESTROYED) {
                sys->walls[i].health -= DUNGEON_WALL_HIT_ONE;
                if (sys->walls[i].health == DUNGEON_WALL_HP_CRACKED) {
                    sys->walls[i].state = DUNGEON_WALL_STATE_DAMAGED;
                } else if (sys->walls[i].health == DUNGEON_WALL_HP_CRUMBLING) {
                    sys->walls[i].state = DUNGEON_WALL_STATE_CRUMBLING;
                } else if (sys->walls[i].health == DUNGEON_WALL_HP_DESTROYED) {
                    sys->walls[i].state = DUNGEON_WALL_STATE_BROKEN;
                    *out_destroyed = true;
                }
            }
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

EngineResult dungeon_wall_system_calc_pulse(
    float time_sec,
    float *out_brightness)
{
    if (out_brightness == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float s = (float)sin((double)(time_sec * DUNGEON_WALL_PULSE_FREQ));
    float val = DUNGEON_WALL_PULSE_BASE + s * DUNGEON_WALL_PULSE_AMP;
    if (val < DUNGEON_WALL_PULSE_MIN) {
        val = DUNGEON_WALL_PULSE_MIN;
    } else if (val > DUNGEON_WALL_PULSE_MAX) {
        val = DUNGEON_WALL_PULSE_MAX;
    }
    *out_brightness = val;
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_wall_system_find(
    const DungeonWallSystem *sys,
    uint32_t x,
    uint32_t y,
    const DungeonDestructibleWall **out_wall)
{
    if (sys == NULL || out_wall == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_wall = NULL;
    for (uint32_t i = DUNGEON_WALL_ZERO_U32; i < sys->count; i += DUNGEON_WALL_ONE_U32) {
        if (sys->walls[i].grid_x == x && sys->walls[i].grid_y == y) {
            *out_wall = &sys->walls[i];
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}
