#ifndef GAME_DUNGEON_PLAYER_H
#define GAME_DUNGEON_PLAYER_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/dungeon_defs.h"
#include "game/dungeon_matrix.h"
#include "math/vec3.h"

typedef struct DungeonPlayer {
    Vec3 position;
    uint32_t facing_direction;
    float health;
    float max_health;
    float speed;
    float attack_cooldown;
    float swing_timer;
    bool is_attacking;
    bool is_moving;
    float dash_timer;
    float dash_cooldown;
    bool is_dashing;
    uint32_t combo_count;
    float combo_timer;
} DungeonPlayer;

ENGINE_NODISCARD EngineResult dungeon_player_init(
    DungeonPlayer *player,
    Vec3 spawn_position);

ENGINE_NODISCARD EngineResult dungeon_player_move(
    DungeonPlayer *player,
    const DungeonMatrix *matrix,
    float input_axis_x,
    float input_axis_y,
    float delta_seconds);

ENGINE_NODISCARD EngineResult dungeon_player_start_attack(
    DungeonPlayer *player);

ENGINE_NODISCARD EngineResult dungeon_player_dash(
    DungeonPlayer *player);

ENGINE_NODISCARD EngineResult dungeon_player_update(
    DungeonPlayer *player,
    float delta_seconds);

ENGINE_NODISCARD EngineResult dungeon_player_take_damage(
    DungeonPlayer *player,
    float damage);

ENGINE_NODISCARD EngineResult dungeon_player_heal(
    DungeonPlayer *player,
    float heal_amount);

ENGINE_NODISCARD EngineResult dungeon_player_get_attack_hitbox(
    const DungeonPlayer *player,
    float weapon_reach,
    Vec3 *out_center,
    float *out_radius);

ENGINE_NODISCARD uint32_t dungeon_player_get_combo(
    const DungeonPlayer *player);

#endif
