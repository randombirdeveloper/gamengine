#ifndef GAME_DUNGEON_BOW_H
#define GAME_DUNGEON_BOW_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/dungeon_bow_defs.h"

typedef struct DungeonArrow {
    float pos_x;
    float pos_y;
    float dir_x;
    float dir_y;
    float speed;
    uint32_t damage;
    float lifetime;
    bool is_active;
    bool is_player;
} DungeonArrow;

typedef struct DungeonBow {
    DungeonArrow arrows[DUNGEON_BOW_MAX_FLIGHT_ARROWS];
    uint32_t active_arrow_count;
    uint32_t current_ammo;
    uint32_t max_ammo;
    float cooldown_timer;
} DungeonBow;

ENGINE_NODISCARD EngineResult dungeon_bow_init(
    DungeonBow *bow);

ENGINE_NODISCARD bool dungeon_bow_can_fire(
    const DungeonBow *bow);

ENGINE_NODISCARD EngineResult dungeon_bow_fire(
    DungeonBow *bow,
    float origin_x,
    float origin_y,
    float dir_x,
    float dir_y,
    bool is_player);

ENGINE_NODISCARD EngineResult dungeon_bow_update(
    DungeonBow *bow,
    float delta_time);

ENGINE_NODISCARD EngineResult dungeon_bow_add_ammo(
    DungeonBow *bow,
    uint32_t amount);

ENGINE_NODISCARD uint32_t dungeon_bow_get_arrow_color(
    bool is_player);

#endif
