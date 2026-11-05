#include "game/dungeon_player.h"
#include <math.h>
#include "game/dungeon_defs.h"

EngineResult dungeon_player_init(
    DungeonPlayer *player,
    Vec3 spawn_position)
{
    if (player == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    player->position = spawn_position;
    player->facing_direction = DUNGEON_DIR_SOUTH;
    player->health = DUNGEON_PLAYER_MAX_HP;
    player->max_health = DUNGEON_PLAYER_MAX_HP;
    player->speed = DUNGEON_PLAYER_SPEED;
    player->attack_cooldown = DUNGEON_F32_ZERO;
    player->swing_timer = DUNGEON_F32_ZERO;
    player->dash_timer = DUNGEON_F32_ZERO;
    player->dash_cooldown = DUNGEON_F32_ZERO;
    player->is_attacking = false;
    player->is_moving = false;
    player->is_dashing = false;
    player->combo_count = DUNGEON_U32_ZERO;
    player->combo_timer = DUNGEON_F32_ZERO;
    return ENGINE_RESULT_OK;
}

static bool check_player_collision(const DungeonMatrix *matrix, float center_x, float center_y)
{
    float radius = DUNGEON_PLAYER_RADIUS;
    if (dungeon_matrix_is_solid_at_world(matrix, center_x - radius, center_y - radius)) {
        return true;
    }
    if (dungeon_matrix_is_solid_at_world(matrix, center_x + radius, center_y - radius)) {
        return true;
    }
    if (dungeon_matrix_is_solid_at_world(matrix, center_x - radius, center_y + radius)) {
        return true;
    }
    if (dungeon_matrix_is_solid_at_world(matrix, center_x + radius, center_y + radius)) {
        return true;
    }
    return false;
}

EngineResult dungeon_player_move(
    DungeonPlayer *player,
    const DungeonMatrix *matrix,
    float input_axis_x,
    float input_axis_y,
    float delta_seconds)
{
    if (player == NULL || matrix == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float length_sq = (input_axis_x * input_axis_x) + (input_axis_y * input_axis_y);
    if (length_sq <= DUNGEON_F32_ZERO) {
        player->is_moving = false;
        return ENGINE_RESULT_OK;
    }
    player->is_moving = true;
    float inv_len = DUNGEON_F32_ONE / sqrtf(length_sq);
    float normal_x = input_axis_x * inv_len;
    float normal_y = input_axis_y * inv_len;

    if (fabsf(input_axis_x) > fabsf(input_axis_y)) {
        player->facing_direction = (input_axis_x > DUNGEON_F32_ZERO) ? DUNGEON_DIR_EAST : DUNGEON_DIR_WEST;
    } else {
        player->facing_direction = (input_axis_y > DUNGEON_F32_ZERO) ? DUNGEON_DIR_SOUTH : DUNGEON_DIR_NORTH;
    }
    float move_speed = player->is_dashing ? (player->speed * DUNGEON_DASH_SPEED_MULTIPLIER) : player->speed;
    float step = move_speed * delta_seconds;
    float next_x = player->position.x + (normal_x * step);
    float next_y = player->position.y + (normal_y * step);

    if (!check_player_collision(matrix, next_x, player->position.y)) {
        player->position.x = next_x;
    }
    if (!check_player_collision(matrix, player->position.x, next_y)) {
        player->position.y = next_y;
    }
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_player_start_attack(DungeonPlayer *player)
{
    if (player == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (player->attack_cooldown > DUNGEON_F32_ZERO) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    player->is_attacking = true;
    player->swing_timer = DUNGEON_PLAYER_SWING_DURATION;
    player->attack_cooldown = DUNGEON_PLAYER_ATTACK_COOLDOWN;
    if (player->combo_timer > DUNGEON_F32_ZERO) {
        player->combo_count = (player->combo_count + DUNGEON_U32_ONE) % DUNGEON_COMBO_MAX_STEPS;
    } else {
        player->combo_count = DUNGEON_COMBO_STEP_FIRST;
    }
    player->combo_timer = DUNGEON_COMBO_WINDOW_SECONDS;
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_player_dash(DungeonPlayer *player)
{
    if (player == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (player->dash_cooldown <= DUNGEON_F32_ZERO) {
        player->is_dashing = true;
        player->dash_timer = DUNGEON_DASH_DURATION;
        player->dash_cooldown = DUNGEON_DASH_COOLDOWN;
    }
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_player_update(
    DungeonPlayer *player,
    float delta_seconds)
{
    if (player == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (player->attack_cooldown > DUNGEON_F32_ZERO) {
        player->attack_cooldown -= delta_seconds;
        if (player->attack_cooldown < DUNGEON_F32_ZERO) {
            player->attack_cooldown = DUNGEON_F32_ZERO;
        }
    }
    if (player->is_attacking) {
        player->swing_timer -= delta_seconds;
        if (player->swing_timer <= DUNGEON_F32_ZERO) {
            player->is_attacking = false;
            player->swing_timer = DUNGEON_F32_ZERO;
        }
    }
    if (player->dash_cooldown > DUNGEON_F32_ZERO) {
        player->dash_cooldown -= delta_seconds;
        if (player->dash_cooldown < DUNGEON_F32_ZERO) {
            player->dash_cooldown = DUNGEON_F32_ZERO;
        }
    }
    if (player->is_dashing) {
        player->dash_timer -= delta_seconds;
        if (player->dash_timer <= DUNGEON_F32_ZERO) {
            player->is_dashing = false;
            player->dash_timer = DUNGEON_F32_ZERO;
        }
    }
    if (player->combo_timer > DUNGEON_F32_ZERO) {
        player->combo_timer -= delta_seconds;
        if (player->combo_timer <= DUNGEON_F32_ZERO) {
            player->combo_timer = DUNGEON_F32_ZERO;
            player->combo_count = DUNGEON_COMBO_STEP_FIRST;
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_player_take_damage(
    DungeonPlayer *player,
    float damage)
{
    if (player == NULL || damage < DUNGEON_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (player->is_dashing) {
        return ENGINE_RESULT_OK;
    }
    player->health -= damage;
    if (player->health < DUNGEON_F32_ZERO) {
        player->health = DUNGEON_F32_ZERO;
    }
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_player_heal(
    DungeonPlayer *player,
    float heal_amount)
{
    if (player == NULL || heal_amount < DUNGEON_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    player->health += heal_amount;
    if (player->health > player->max_health) {
        player->health = player->max_health;
    }
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_player_get_attack_hitbox(
    const DungeonPlayer *player,
    float weapon_reach,
    Vec3 *out_center,
    float *out_radius)
{
    if (player == NULL || out_center == NULL || out_radius == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float offset_dist = weapon_reach * DUNGEON_F32_HALF;
    float offset_x = DUNGEON_F32_ZERO;
    float offset_y = DUNGEON_F32_ZERO;

    if (player->facing_direction == DUNGEON_DIR_EAST) {
        offset_x = offset_dist;
    } else if (player->facing_direction == DUNGEON_DIR_WEST) {
        offset_x = -offset_dist;
    } else if (player->facing_direction == DUNGEON_DIR_SOUTH) {
        offset_y = offset_dist;
    } else if (player->facing_direction == DUNGEON_DIR_NORTH) {
        offset_y = -offset_dist;
    }
    *out_center = vec3_create(player->position.x + offset_x, player->position.y + offset_y, DUNGEON_F32_ZERO);
    *out_radius = offset_dist;
    return ENGINE_RESULT_OK;
}

uint32_t dungeon_player_get_combo(const DungeonPlayer *player)
{
    if (player == NULL) {
        return DUNGEON_U32_ZERO;
    }
    return player->combo_count;
}
