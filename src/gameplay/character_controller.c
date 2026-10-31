#include "gameplay/character_controller.h"
#include <string.h>

EngineResult character_controller_get_default_config(
    CharacterControllerConfig *out_config)
{
    if (out_config == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    out_config->walk_speed = GAMEPLAY_DEFAULT_WALK_SPEED;
    out_config->sprint_speed = GAMEPLAY_DEFAULT_SPRINT_SPEED;
    out_config->acceleration = GAMEPLAY_DEFAULT_ACCELERATION;
    out_config->deceleration = GAMEPLAY_DEFAULT_DECELERATION;
    out_config->max_stamina = GAMEPLAY_DEFAULT_STAMINA_MAX;
    out_config->stamina_drain = GAMEPLAY_DEFAULT_STAMINA_DRAIN;
    out_config->stamina_recovery = GAMEPLAY_DEFAULT_STAMINA_RECOVERY;
    out_config->gravity = GAMEPLAY_DEFAULT_GRAVITY;
    return ENGINE_RESULT_OK;
}

EngineResult character_controller_init(
    CharacterControllerState *state,
    const CharacterControllerConfig *config)
{
    if (state == NULL || config == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(state, (int)GAMEPLAY_U32_ZERO, sizeof(CharacterControllerState));
    state->position = vec3_create(GAMEPLAY_F32_ZERO, GAMEPLAY_F32_ZERO, GAMEPLAY_F32_ZERO);
    state->velocity = vec3_create(GAMEPLAY_F32_ZERO, GAMEPLAY_F32_ZERO, GAMEPLAY_F32_ZERO);
    state->current_speed = GAMEPLAY_F32_ZERO;
    state->stamina = config->max_stamina;
    state->mode = MOVEMENT_MODE_IDLE;
    state->is_sprinting = false;
    state->is_grounded = true;
    return ENGINE_RESULT_OK;
}

EngineResult character_controller_update(
    CharacterControllerState *state,
    const CharacterControllerConfig *config,
    Vec3 input_dir,
    bool want_sprint,
    float delta_time)
{
    if (state == NULL || config == NULL || delta_time <= GAMEPLAY_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float input_len_sq = vec3_dot(input_dir, input_dir);
    bool has_input = (input_len_sq > GAMEPLAY_F32_EPSILON);
    Vec3 norm_dir = input_dir;
    if (has_input) {
        norm_dir = vec3_normalize(input_dir);
    }

    bool can_sprint = (want_sprint && state->stamina > GAMEPLAY_F32_ZERO);
    float target_speed = GAMEPLAY_F32_ZERO;

    if (has_input) {
        if (can_sprint) {
            target_speed = config->sprint_speed;
            state->is_sprinting = true;
            state->mode = MOVEMENT_MODE_SPRINT;
            state->stamina -= config->stamina_drain * delta_time;
            if (state->stamina < GAMEPLAY_F32_ZERO) {
                state->stamina = GAMEPLAY_F32_ZERO;
                state->is_sprinting = false;
            }
        } else {
            target_speed = config->walk_speed;
            state->is_sprinting = false;
            state->mode = MOVEMENT_MODE_WALK;
            state->stamina += config->stamina_recovery * delta_time;
            if (state->stamina > config->max_stamina) {
                state->stamina = config->max_stamina;
            }
        }
        float speed_diff = target_speed - state->current_speed;
        float step = config->acceleration * delta_time;
        if (speed_diff > step) {
            state->current_speed += step;
        } else {
            state->current_speed = target_speed;
        }
    } else {
        state->is_sprinting = false;
        state->mode = MOVEMENT_MODE_IDLE;
        state->stamina += config->stamina_recovery * delta_time;
        if (state->stamina > config->max_stamina) {
            state->stamina = config->max_stamina;
        }
        float decel_step = config->deceleration * delta_time;
        if (state->current_speed > decel_step) {
            state->current_speed -= decel_step;
        } else {
            state->current_speed = GAMEPLAY_F32_ZERO;
        }
        Vec3 horiz_vel = vec3_create(state->velocity.x, GAMEPLAY_F32_ZERO, state->velocity.z);
        float horiz_len_sq = vec3_dot(horiz_vel, horiz_vel);
        if (horiz_len_sq > GAMEPLAY_F32_EPSILON) {
            norm_dir = vec3_normalize(horiz_vel);
        }
    }

    state->velocity.x = norm_dir.x * state->current_speed;
    state->velocity.z = norm_dir.z * state->current_speed;

    if (!state->is_grounded) {
        state->velocity.y -= config->gravity * delta_time;
        if (state->position.y <= GAMEPLAY_F32_ZERO) {
            state->position.y = GAMEPLAY_F32_ZERO;
            state->velocity.y = GAMEPLAY_F32_ZERO;
            state->is_grounded = true;
        }
    }

    state->position.x += state->velocity.x * delta_time;
    state->position.y += state->velocity.y * delta_time;
    state->position.z += state->velocity.z * delta_time;

    return ENGINE_RESULT_OK;
}

EngineResult character_controller_jump(
    CharacterControllerState *state,
    float jump_force)
{
    if (state == NULL || jump_force <= GAMEPLAY_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (state->is_grounded) {
        state->velocity.y = jump_force;
        state->is_grounded = false;
        state->mode = MOVEMENT_MODE_AIRBORNE;
    }
    return ENGINE_RESULT_OK;
}

EngineResult character_controller_teleport(
    CharacterControllerState *state,
    Vec3 new_pos)
{
    if (state == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    state->position = new_pos;
    state->velocity = vec3_create(GAMEPLAY_F32_ZERO, GAMEPLAY_F32_ZERO, GAMEPLAY_F32_ZERO);
    state->current_speed = GAMEPLAY_F32_ZERO;
    return ENGINE_RESULT_OK;
}
