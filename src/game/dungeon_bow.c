#include "game/dungeon_bow.h"
#include <math.h>
#include <stddef.h>

EngineResult dungeon_bow_init(DungeonBow *bow)
{
    if (bow == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    bow->active_arrow_count = DUNGEON_BOW_ZERO_U32;
    bow->current_ammo = DUNGEON_BOW_DEFAULT_ARROWS;
    bow->max_ammo = DUNGEON_BOW_MAX_ARROWS;
    bow->cooldown_timer = DUNGEON_BOW_ZERO_F32;

    for (uint32_t i = DUNGEON_BOW_ZERO_U32; i < DUNGEON_BOW_MAX_FLIGHT_ARROWS; ++i) {
        bow->arrows[i].is_active = false;
        bow->arrows[i].damage = DUNGEON_BOW_ZERO_U32;
        bow->arrows[i].pos_x = DUNGEON_BOW_ZERO_F32;
        bow->arrows[i].pos_y = DUNGEON_BOW_ZERO_F32;
        bow->arrows[i].dir_x = DUNGEON_BOW_ZERO_F32;
        bow->arrows[i].dir_y = DUNGEON_BOW_ZERO_F32;
        bow->arrows[i].speed = DUNGEON_BOW_ZERO_F32;
        bow->arrows[i].lifetime = DUNGEON_BOW_ZERO_F32;
        bow->arrows[i].is_player = false;
    }
    return ENGINE_RESULT_OK;
}

bool dungeon_bow_can_fire(const DungeonBow *bow)
{
    if (bow == NULL) {
        return false;
    }
    return (bow->cooldown_timer <= DUNGEON_BOW_ZERO_F32) && (bow->current_ammo > DUNGEON_BOW_ZERO_U32);
}

EngineResult dungeon_bow_fire(
    DungeonBow *bow,
    float origin_x,
    float origin_y,
    float dir_x,
    float dir_y,
    bool is_player)
{
    if (bow == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (bow->cooldown_timer > DUNGEON_BOW_ZERO_F32) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (is_player && bow->current_ammo == DUNGEON_BOW_ZERO_U32) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    float len = sqrtf((dir_x * dir_x) + (dir_y * dir_y));
    if (len <= DUNGEON_BOW_MIN_LEN) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float norm_x = dir_x / len;
    float norm_y = dir_y / len;

    for (uint32_t i = DUNGEON_BOW_ZERO_U32; i < DUNGEON_BOW_MAX_FLIGHT_ARROWS; ++i) {
        if (!bow->arrows[i].is_active) {
            bow->arrows[i].is_active = true;
            bow->arrows[i].pos_x = origin_x;
            bow->arrows[i].pos_y = origin_y;
            bow->arrows[i].dir_x = norm_x;
            bow->arrows[i].dir_y = norm_y;
            bow->arrows[i].speed = DUNGEON_BOW_ARROW_SPEED;
            bow->arrows[i].damage = DUNGEON_BOW_BASE_DAMAGE;
            bow->arrows[i].lifetime = DUNGEON_BOW_ARROW_LIFETIME;
            bow->arrows[i].is_player = is_player;

            bow->active_arrow_count += DUNGEON_BOW_ONE_U32;
            bow->cooldown_timer = DUNGEON_BOW_COOLDOWN;
            if (is_player && bow->current_ammo > DUNGEON_BOW_ZERO_U32) {
                bow->current_ammo -= DUNGEON_BOW_ONE_U32;
            }
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
}

EngineResult dungeon_bow_update(
    DungeonBow *bow,
    float delta_time)
{
    if (bow == NULL || delta_time < DUNGEON_BOW_ZERO_F32) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (bow->cooldown_timer > DUNGEON_BOW_ZERO_F32) {
        bow->cooldown_timer -= delta_time;
        if (bow->cooldown_timer < DUNGEON_BOW_ZERO_F32) {
            bow->cooldown_timer = DUNGEON_BOW_ZERO_F32;
        }
    }

    for (uint32_t i = DUNGEON_BOW_ZERO_U32; i < DUNGEON_BOW_MAX_FLIGHT_ARROWS; ++i) {
        if (!bow->arrows[i].is_active) {
            continue;
        }
        bow->arrows[i].pos_x += bow->arrows[i].dir_x * bow->arrows[i].speed * delta_time;
        bow->arrows[i].pos_y += bow->arrows[i].dir_y * bow->arrows[i].speed * delta_time;
        bow->arrows[i].lifetime -= delta_time;

        if (bow->arrows[i].lifetime <= DUNGEON_BOW_ZERO_F32) {
            bow->arrows[i].is_active = false;
            if (bow->active_arrow_count > DUNGEON_BOW_ZERO_U32) {
                bow->active_arrow_count -= DUNGEON_BOW_ONE_U32;
            }
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_bow_add_ammo(
    DungeonBow *bow,
    uint32_t amount)
{
    if (bow == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    bow->current_ammo += amount;
    if (bow->current_ammo > bow->max_ammo) {
        bow->current_ammo = bow->max_ammo;
    }
    return ENGINE_RESULT_OK;
}

uint32_t dungeon_bow_get_arrow_color(bool is_player)
{
    if (is_player) {
        return DUNGEON_BOW_COLOR_PLAYER_ARROW;
    }
    return DUNGEON_BOW_COLOR_ENEMY_ARROW;
}
