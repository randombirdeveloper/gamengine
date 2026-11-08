#include "game/fps_player.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_player_defs.h"
#include "math/scalar_ops.h"

EngineResult fps_player_init(FpsPlayer *player, Vec3 spawn_position)
{
    if (player == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    player->position = spawn_position;
    player->yaw_degrees = FPS_F32_ZERO;
    player->pitch_degrees = FPS_F32_ZERO;
    player->stance = FPS_STANCE_STAND;
    player->current_eye_height = FPS_HEIGHT_STAND;
    player->target_eye_height = FPS_HEIGHT_STAND;
    player->camera_mode = FPS_CAMERA_FIRST_PERSON;
    player->health = FPS_PLAYER_INITIAL_HEALTH;
    player->max_health = FPS_PLAYER_MAX_HEALTH;
    player->armor = FPS_PLAYER_INITIAL_ARMOR;
    player->max_armor = FPS_PLAYER_MAX_ARMOR;
    player->cash = FPS_PLAYER_INITIAL_CASH;
    player->noise_radius = FPS_F32_ZERO;
    player->step_timer = FPS_F32_ZERO;
    player->velocity_y = FPS_F32_ZERO;
    player->movement_speed_multiplier = FPS_F32_ONE;
    player->is_sprinting = false;
    player->is_moving = false;
    player->is_grounded = true;
    return ENGINE_RESULT_OK;
}

EngineResult fps_player_set_stance(
    FpsPlayer *player,
    uint32_t new_stance,
    uint32_t *out_audio_event)
{
    if (player == NULL || new_stance >= FPS_STANCE_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t prev = player->stance;
    player->stance = new_stance;

    if (new_stance == FPS_STANCE_PRONE) {
        player->target_eye_height = FPS_HEIGHT_PRONE;
    } else if (new_stance == FPS_STANCE_CROUCH || new_stance == FPS_STANCE_SNEAK) {
        player->target_eye_height = FPS_HEIGHT_CROUCH;
    } else {
        player->target_eye_height = FPS_HEIGHT_STAND;
    }

    uint32_t event = FPS_AUDIO_EVENT_NONE;
    if (new_stance != prev) {
        if (new_stance == FPS_STANCE_PRONE) {
            event = FPS_AUDIO_EVENT_PRONE;
        } else if (new_stance == FPS_STANCE_CROUCH) {
            event = FPS_AUDIO_EVENT_CROUCH;
        }
    }
    if (out_audio_event != NULL) {
        *out_audio_event = event;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_player_toggle_camera_mode(FpsPlayer *player)
{
    if (player == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (player->camera_mode == FPS_CAMERA_FIRST_PERSON) {
        player->camera_mode = FPS_CAMERA_THIRD_PERSON;
    } else {
        player->camera_mode = FPS_CAMERA_FIRST_PERSON;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_player_update_look(
    FpsPlayer *player,
    float delta_yaw,
    float delta_pitch)
{
    if (player == NULL || !isfinite(delta_yaw) || !isfinite(delta_pitch) ||
        !isfinite(player->yaw_degrees + delta_yaw) || !isfinite(player->pitch_degrees + delta_pitch)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    player->yaw_degrees = fmodf(player->yaw_degrees + delta_yaw, FPS_PLAYER_YAW_WRAP);
    if (player->yaw_degrees < FPS_F32_ZERO) {
        player->yaw_degrees += FPS_PLAYER_YAW_WRAP;
    }
    player->pitch_degrees = math_clamp_f32(player->pitch_degrees + delta_pitch, FPS_PLAYER_PITCH_MIN, FPS_PLAYER_PITCH_MAX);
    return ENGINE_RESULT_OK;
}

EngineResult fps_player_update_movement(
    FpsPlayer *player,
    float move_forward,
    float move_strafe,
    bool sprint_requested,
    bool jump_requested,
    float delta_time,
    uint32_t *out_audio_event)
{
    if (player == NULL || !isfinite(delta_time) || delta_time <= FPS_F32_ZERO ||
        !isfinite(move_forward) || !isfinite(move_strafe)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t audio_event = FPS_AUDIO_EVENT_NONE;

    float t = math_clamp_f32(delta_time * FPS_HEIGHT_LERP_SPEED, FPS_F32_ZERO, FPS_F32_ONE);
    player->current_eye_height = math_lerp_f32(player->current_eye_height, player->target_eye_height, t);

    float mag = math_sqrt_f32(move_forward * move_forward + move_strafe * move_strafe);
    player->is_moving = (mag > FPS_F32_HALF * FPS_F32_HALF);

    float speed = FPS_SPEED_STAND;
    player->is_sprinting = false;

    if (player->stance == FPS_STANCE_PRONE) {
        speed = FPS_SPEED_PRONE;
        player->noise_radius = player->is_moving ? FPS_NOISE_PRONE : FPS_F32_ZERO;
    } else if (player->stance == FPS_STANCE_SNEAK) {
        speed = FPS_SPEED_SNEAK;
        player->noise_radius = player->is_moving ? FPS_NOISE_SNEAK : FPS_F32_ZERO;
    } else if (player->stance == FPS_STANCE_CROUCH) {
        speed = FPS_SPEED_CROUCH;
        player->noise_radius = player->is_moving ? FPS_NOISE_CROUCH : FPS_F32_ZERO;
    } else {
        if (sprint_requested && player->is_moving && move_forward > FPS_F32_ZERO) {
            speed = FPS_SPEED_SPRINT;
            player->is_sprinting = true;
            player->noise_radius = FPS_NOISE_SPRINT;
        } else {
            speed = FPS_SPEED_STAND;
            player->noise_radius = player->is_moving ? FPS_NOISE_STAND : FPS_F32_ZERO;
        }
    }

    if (player->is_moving) {
        speed *= math_clamp_f32(player->movement_speed_multiplier, FPS_F32_ZERO, FPS_F32_ONE);
        float norm_fwd = move_forward / mag;
        float norm_str = move_strafe / mag;
        float rad = math_deg_to_rad_f32(player->yaw_degrees);
        float sin_y = sinf(rad);
        float cos_y = cosf(rad);

        float dx = (sin_y * norm_fwd + cos_y * norm_str) * speed * delta_time;
        float dz = (cos_y * norm_fwd - sin_y * norm_str) * speed * delta_time;
        player->position.x += dx;
        player->position.z += dz;

        float step_interval = player->is_sprinting ? FPS_STEP_INTERVAL_SPRINT :
            (player->stance == FPS_STANCE_SNEAK ? FPS_STEP_INTERVAL_SNEAK : FPS_STEP_INTERVAL_WALK);
        player->step_timer += delta_time;
        if (player->step_timer >= step_interval) {
            player->step_timer = FPS_F32_ZERO;
            audio_event = (player->stance == FPS_STANCE_SNEAK || player->stance == FPS_STANCE_PRONE) ?
                FPS_AUDIO_EVENT_STEP_SNEAK : FPS_AUDIO_EVENT_STEP_WALK;
        }
    } else {
        player->step_timer = FPS_F32_ZERO;
    }

    if (jump_requested && player->is_grounded && player->stance == FPS_STANCE_STAND) {
        player->velocity_y = FPS_PLAYER_JUMP_IMPULSE;
        player->is_grounded = false;
    }

    if (!player->is_grounded) {
        player->velocity_y -= FPS_PLAYER_GRAVITY * delta_time;
        player->position.y += player->velocity_y * delta_time;
        if (player->position.y <= FPS_F32_ZERO) {
            player->position.y = FPS_F32_ZERO;
            player->velocity_y = FPS_F32_ZERO;
            player->is_grounded = true;
            audio_event = FPS_AUDIO_EVENT_STEP_WALK;
        }
    }

    if (out_audio_event != NULL) {
        *out_audio_event = audio_event;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_player_get_eye_position(const FpsPlayer *player, Vec3 *out_position)
{
    if (player == NULL || out_position == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    out_position->x = player->position.x;
    out_position->y = player->position.y + player->current_eye_height;
    out_position->z = player->position.z;
    return ENGINE_RESULT_OK;
}

EngineResult fps_player_get_camera_position(const FpsPlayer *player, Vec3 *out_position)
{
    if (player == NULL || out_position == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (player->camera_mode == FPS_CAMERA_FIRST_PERSON) {
        return fps_player_get_eye_position(player, out_position);
    }
    float rad = math_deg_to_rad_f32(player->yaw_degrees);
    float pitch_rad = math_deg_to_rad_f32(player->pitch_degrees);
    float cos_p = cosf(pitch_rad);
    float sin_p = sinf(pitch_rad);
    float fwd_x = sinf(rad) * cos_p;
    float fwd_y = -sin_p;
    float fwd_z = cosf(rad) * cos_p;

    float right_x = cosf(rad);
    float right_z = -sinf(rad);

    out_position->x = player->position.x - fwd_x * FPS_TPS_DIST_DEFAULT + right_x * FPS_TPS_SHOULDER_OFFSET;
    out_position->y = player->position.y + player->current_eye_height + FPS_TPS_HEIGHT_OFFSET - fwd_y * FPS_TPS_DIST_DEFAULT;
    out_position->z = player->position.z - fwd_z * FPS_TPS_DIST_DEFAULT + right_z * FPS_TPS_SHOULDER_OFFSET;
    return ENGINE_RESULT_OK;
}

EngineResult fps_player_apply_damage(
    FpsPlayer *player,
    uint32_t raw_damage,
    uint32_t armor_defense,
    uint32_t *out_damage_taken)
{
    if (player == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t mitigation = armor_defense / FPS_U32_TWO;
    uint32_t effective = (raw_damage > mitigation) ? (raw_damage - mitigation) : FPS_U32_ONE;
    uint32_t armor_damage = (effective * FPS_ARMOR_ABSORB_PERCENT) / FPS_ARMOR_PERCENT_BASE;
    if (armor_damage > player->armor) {
        armor_damage = player->armor;
    }
    player->armor -= armor_damage;
    uint32_t health_damage = effective - armor_damage;
    if (player->health > health_damage) {
        player->health -= health_damage;
    } else {
        player->health = FPS_U32_ZERO;
    }
    if (out_damage_taken != NULL) {
        *out_damage_taken = effective;
    }
    return ENGINE_RESULT_OK;
}
