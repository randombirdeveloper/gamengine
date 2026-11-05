#include "game/dungeon_floor.h"
#include "game/dungeon_defs.h"

EngineResult dungeon_floor_init(DungeonFloor *floor)
{
    if (floor == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    floor->current_floor = DUNGEON_FLOOR_START;
    floor->current_biome = DUNGEON_BIOME_CATACOMBS;
    floor->difficulty_multiplier = DUNGEON_F32_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_floor_advance(DungeonFloor *floor)
{
    if (floor == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (floor->current_floor < DUNGEON_FLOOR_MAX) {
        floor->current_floor += DUNGEON_U32_ONE;
    }
    uint32_t biome_index = ((floor->current_floor - DUNGEON_U32_ONE) / DUNGEON_FLOORS_PER_BIOME) % DUNGEON_BIOME_COUNT;
    floor->current_biome = biome_index;
    floor->difficulty_multiplier = DUNGEON_F32_ONE + ((float)(floor->current_floor - DUNGEON_U32_ONE) * DUNGEON_FLOOR_DIFF_SCALE);
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_floor_get_colors(
    const DungeonFloor *floor,
    uint32_t *out_wall_color,
    uint32_t *out_floor_color)
{
    if (floor == NULL || out_wall_color == NULL || out_floor_color == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (floor->current_biome == DUNGEON_BIOME_INFERNO) {
        *out_wall_color = DUNGEON_HEX_INFERNO_WALL;
        *out_floor_color = DUNGEON_HEX_INFERNO_FLOOR;
    } else if (floor->current_biome == DUNGEON_BIOME_FROZEN_KEEP) {
        *out_wall_color = DUNGEON_HEX_FROZEN_WALL;
        *out_floor_color = DUNGEON_HEX_FROZEN_FLOOR;
    } else if (floor->current_biome == DUNGEON_BIOME_TOXIC_SEWERS) {
        *out_wall_color = DUNGEON_HEX_SEWERS_WALL;
        *out_floor_color = DUNGEON_HEX_SEWERS_FLOOR;
    } else if (floor->current_biome == DUNGEON_BIOME_VOID_CRYPT) {
        *out_wall_color = DUNGEON_HEX_VOID_WALL;
        *out_floor_color = DUNGEON_HEX_VOID_FLOOR;
    } else {
        *out_wall_color = DUNGEON_HEX_CATACOMBS_WALL;
        *out_floor_color = DUNGEON_HEX_CATACOMBS_FLOOR;
    }
    return ENGINE_RESULT_OK;
}

bool dungeon_floor_is_boss_floor(const DungeonFloor *floor)
{
    if (floor == NULL) {
        return false;
    }
    return ((floor->current_floor % DUNGEON_FLOORS_PER_BIOME) == DUNGEON_U32_ZERO) || (floor->current_floor == DUNGEON_FLOOR_MAX);
}
