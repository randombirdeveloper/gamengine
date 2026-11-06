#include "game/fps_recoil.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_weapon_defs.h"
#include "math/scalar_ops.h"

EngineResult fps_recoil_init(FpsRecoilState *state)
{
    if (state == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *state = (FpsRecoilState)CORE_ZERO_INIT;
    return ENGINE_RESULT_OK;
}

EngineResult fps_recoil_reset(FpsRecoilState *state)
{
    if (state == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    state->pitch_degrees = FPS_F32_ZERO;
    state->yaw_degrees = FPS_F32_ZERO;
    state->current_spread_degrees = FPS_F32_ZERO;
    state->burst_idle_timer = FPS_F32_ZERO;
    state->shot_count_in_burst = FPS_U32_ZERO;
    return ENGINE_RESULT_OK;
}

static float stance_mult(uint32_t stance)
{
    if (stance == FPS_STANCE_CROUCH) { return FPS_STANCE_MULT_CROUCH; }
    if (stance == FPS_STANCE_PRONE) { return FPS_STANCE_MULT_PRONE; }
    if (stance == FPS_STANCE_SNEAK) { return FPS_STANCE_MULT_SNEAK; }
    return FPS_STANCE_MULT_STAND;
}

static float move_mult(const FpsPlayer *player)
{
    if (player == NULL) { return FPS_MOVE_MULT_STILL; }
    if (!player->is_grounded) { return FPS_MOVE_MULT_AIR; }
    if (player->is_sprinting) { return FPS_MOVE_MULT_SPRINT; }
    if (player->is_moving) { return FPS_MOVE_MULT_WALK; }
    return FPS_MOVE_MULT_STILL;
}

static float compute_yaw_kick(uint32_t weapon_type, uint32_t shot, float base_yaw)
{
    if (weapon_type == FPS_WEAPON_AK47) {
        if (shot <= FPS_RECOIL_AK_STAGE_ONE) { return -base_yaw * FPS_RECOIL_AK_BIAS_LOW; }
        if (shot <= FPS_RECOIL_AK_STAGE_TWO) { return base_yaw; }
        return -base_yaw;
    }
    if (weapon_type == FPS_WEAPON_P90) {
        return ((shot % FPS_RECOIL_P90_CYCLE) < FPS_RECOIL_P90_HALF_CYCLE) ? base_yaw : -base_yaw;
    }
    if (weapon_type == FPS_WEAPON_GLOCK) {
        return (shot % FPS_U32_TWO == FPS_U32_ZERO) ? (base_yaw * FPS_RECOIL_GLOCK_FACTOR) : (-base_yaw * FPS_RECOIL_GLOCK_FACTOR);
    }
    if (weapon_type == FPS_WEAPON_SHOTGUN) {
        return (shot % FPS_U32_TWO == FPS_U32_ZERO) ? (base_yaw * FPS_RECOIL_SHOTGUN_FACTOR) : (-base_yaw * FPS_RECOIL_SHOTGUN_FACTOR);
    }
    if (weapon_type == FPS_WEAPON_SNIPER) {
        return (shot % FPS_U32_TWO == FPS_U32_ZERO) ? base_yaw : -base_yaw;
    }
    return FPS_F32_ZERO;
}

EngineResult fps_recoil_on_shot(
    FpsRecoilState *state, const FpsWeaponProfile *profile, uint32_t weapon_type, const FpsPlayer *player)
{
    if (state == NULL || profile == NULL || player == NULL || weapon_type >= FPS_WEAPON_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (weapon_type == FPS_WEAPON_KNIFE) { return ENGINE_RESULT_OK; }
    float factor = stance_mult(player->stance) * move_mult(player);
    state->shot_count_in_burst += FPS_U32_ONE;
    state->burst_idle_timer = FPS_F32_ZERO;
    float pitch_add = profile->recoil_pitch_degrees * factor;
    state->pitch_degrees = math_min_f32(state->pitch_degrees + pitch_add, profile->recoil_limit_degrees);
    float yaw_add = compute_yaw_kick(weapon_type, state->shot_count_in_burst, profile->recoil_yaw_degrees) * factor;
    float max_yaw = profile->recoil_limit_degrees * FPS_RECOIL_YAW_LIMIT_FACTOR;
    state->yaw_degrees = math_clamp_f32(state->yaw_degrees + yaw_add, -max_yaw, max_yaw);
    float spread_add = profile->spread_step_degrees * factor;
    state->current_spread_degrees = math_min_f32(state->current_spread_degrees + spread_add, profile->spread_limit_degrees);
    return ENGINE_RESULT_OK;
}

EngineResult fps_recoil_update(FpsRecoilState *state, const FpsWeaponProfile *profile, float delta_time)
{
    if (state == NULL || profile == NULL || !isfinite(delta_time) || delta_time < FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    state->pitch_degrees = math_max_f32(FPS_F32_ZERO, state->pitch_degrees - profile->recoil_recovery * delta_time);
    if (state->yaw_degrees > FPS_F32_ZERO) {
        state->yaw_degrees = math_max_f32(FPS_F32_ZERO, state->yaw_degrees - profile->recoil_recovery * delta_time);
    } else if (state->yaw_degrees < FPS_F32_ZERO) {
        state->yaw_degrees = math_min_f32(FPS_F32_ZERO, state->yaw_degrees + profile->recoil_recovery * delta_time);
    }
    state->current_spread_degrees = math_max_f32(FPS_F32_ZERO, state->current_spread_degrees - profile->spread_recovery * delta_time);
    state->burst_idle_timer += delta_time;
    if (state->burst_idle_timer >= FPS_RECOIL_BURST_RESET_TIMEOUT) {
        state->shot_count_in_burst = FPS_U32_ZERO;
    }
    return ENGINE_RESULT_OK;
}

float fps_recoil_compute_effective_spread(
    const FpsRecoilState *state, const FpsWeaponProfile *profile, const FpsPlayer *player)
{
    if (profile == NULL) { return FPS_F32_ZERO; }
    float base = profile->spread_base_degrees;
    if (state != NULL) { base = math_max_f32(base, profile->spread_base_degrees + state->current_spread_degrees); }
    float factor = (player != NULL) ? (stance_mult(player->stance) * move_mult(player)) : FPS_F32_ONE;
    return base * factor;
}

static uint64_t hash_step(uint64_t hash, uint64_t val)
{
    return (hash ^ val) * FPS_RECOIL_HASH_PRIME;
}

Vec2 fps_recoil_compute_pellet_spread_offset(
    uint64_t shot_id, uint32_t weapon_type, uint32_t pellet_index, uint32_t pellet_count, float effective_spread_rad)
{
    if (effective_spread_rad <= MATH_EPSILON_F32) { return (Vec2){FPS_F32_ZERO, FPS_F32_ZERO}; }
    if (pellet_count <= FPS_U32_ONE) {
        uint64_t h = FPS_RECOIL_HASH_BASIS;
        h = hash_step(h, shot_id);
        h = hash_step(h, (uint64_t)weapon_type);
        h = hash_step(h, (uint64_t)pellet_index);
        float angle = ((float)(h % FPS_RECOIL_MOD_STEPS) / FPS_RECOIL_NORM_DIVISOR) * MATH_PI_F32 * FPS_F32_TWO;
        float radius = ((float)((h / FPS_RECOIL_MOD_STEPS) % FPS_RECOIL_MOD_STEPS) / FPS_RECOIL_NORM_DIVISOR) * effective_spread_rad;
        return (Vec2){cosf(angle) * radius, sinf(angle) * radius};
    }
    if (pellet_index == FPS_U32_ZERO) { return (Vec2){FPS_F32_ZERO, FPS_F32_ZERO}; }
    float angle = (MATH_PI_F32 * FPS_F32_TWO * (float)(pellet_index - FPS_U32_ONE)) / (float)(pellet_count - FPS_U32_ONE);
    return (Vec2){cosf(angle) * effective_spread_rad, sinf(angle) * effective_spread_rad};
}

int32_t fps_recoil_crosshair_gap(float effective_spread_deg)
{
    int32_t gap = FPS_RECOIL_CROSSHAIR_BASE_GAP + (int32_t)(effective_spread_deg * FPS_RECOIL_CROSSHAIR_SCALE);
    return gap > FPS_RECOIL_CROSSHAIR_MAX_GAP ? FPS_RECOIL_CROSSHAIR_MAX_GAP : gap;
}
