#include "game/dungeon_tile.h"
#include "game/dungeon_defs.h"

bool dungeon_tile_is_solid(uint32_t tile_type)
{
    if (tile_type == DUNGEON_TILE_WALL || tile_type == DUNGEON_TILE_EMPTY) {
        return true;
    }
    return false;
}

bool dungeon_tile_is_walkable(uint32_t tile_type)
{
    return !dungeon_tile_is_solid(tile_type);
}

Vec4 dungeon_tile_get_color(uint32_t tile_type)
{
    switch (tile_type) {
    case DUNGEON_TILE_WALL:
        return vec4_create(
            DUNGEON_COLOR_BRICK_R,
            DUNGEON_COLOR_BRICK_G,
            DUNGEON_COLOR_BRICK_B,
            DUNGEON_COLOR_BRICK_A);
    case DUNGEON_TILE_FLOOR:
    case DUNGEON_TILE_SPAWN:
    case DUNGEON_TILE_DOOR:
        return vec4_create(
            DUNGEON_COLOR_FLOOR_R,
            DUNGEON_COLOR_FLOOR_G,
            DUNGEON_COLOR_FLOOR_B,
            DUNGEON_COLOR_FLOOR_A);
    case DUNGEON_TILE_CHEST:
        return vec4_create(
            DUNGEON_COLOR_GOLD_R,
            DUNGEON_COLOR_GOLD_G,
            DUNGEON_COLOR_GOLD_B,
            DUNGEON_COLOR_GOLD_A);
    case DUNGEON_TILE_BOSS_ROOM:
        return vec4_create(
            DUNGEON_COLOR_BOSS_R,
            DUNGEON_COLOR_BOSS_G,
            DUNGEON_COLOR_BOSS_B,
            DUNGEON_COLOR_BOSS_A);
    case DUNGEON_TILE_EXIT:
        return vec4_create(
            DUNGEON_COLOR_PLAYER_R,
            DUNGEON_COLOR_PLAYER_G,
            DUNGEON_COLOR_PLAYER_B,
            DUNGEON_COLOR_PLAYER_A);
    default:
        return vec4_create(
            DUNGEON_F32_ZERO,
            DUNGEON_F32_ZERO,
            DUNGEON_F32_ZERO,
            DUNGEON_F32_ZERO);
    }
}

StringView dungeon_tile_get_name(uint32_t tile_type)
{
    switch (tile_type) {
    case DUNGEON_TILE_EMPTY:
        return string_view_from_cstr(DUNGEON_TILE_NAME_EMPTY);
    case DUNGEON_TILE_WALL:
        return string_view_from_cstr(DUNGEON_TILE_NAME_WALL);
    case DUNGEON_TILE_FLOOR:
        return string_view_from_cstr(DUNGEON_TILE_NAME_FLOOR);
    case DUNGEON_TILE_DOOR:
        return string_view_from_cstr(DUNGEON_TILE_NAME_DOOR);
    case DUNGEON_TILE_CHEST:
        return string_view_from_cstr(DUNGEON_TILE_NAME_CHEST);
    case DUNGEON_TILE_SPAWN:
        return string_view_from_cstr(DUNGEON_TILE_NAME_SPAWN);
    case DUNGEON_TILE_BOSS_ROOM:
        return string_view_from_cstr(DUNGEON_TILE_NAME_BOSS);
    case DUNGEON_TILE_EXIT:
        return string_view_from_cstr(DUNGEON_TILE_NAME_EXIT);
    default:
        return string_view_from_cstr(DUNGEON_TILE_NAME_UNKNOWN);
    }
}
