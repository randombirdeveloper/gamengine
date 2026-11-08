#include "game/fps_noise_field.h"
#include <string.h>
#include <math.h>
#include "core/core_defs.h"
#include "math/scalar_ops.h"

static float resolve_weapon_noise(uint32_t weapon_slot)
{
    switch (weapon_slot) {
        case FPS_WEAPON_KNIFE: return FPS_NOISE_SHOT_KNIFE;
        case FPS_WEAPON_GLOCK: return FPS_NOISE_SHOT_GLOCK;
        case FPS_WEAPON_P90: return FPS_NOISE_SHOT_P90;
        case FPS_WEAPON_AK47: return FPS_NOISE_SHOT_AK47;
        case FPS_WEAPON_SHOTGUN: return FPS_NOISE_SHOT_SHOTGUN;
        case FPS_WEAPON_SNIPER: return FPS_NOISE_SHOT_SNIPER;
        default: return FPS_NOISE_SHOT_GLOCK;
    }
}

EngineResult fps_noise_field_init(
    FpsNoiseField *field)
{
    if (field == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(field, (int)INDEX_FIRST, sizeof(FpsNoiseField));
    field->shot_interval_seconds = FPS_NOISE_RAPID_INTERVAL;
    field->required_shots = FPS_NOISE_REQUIRED_SHOTS;
    return ENGINE_RESULT_OK;
}

EngineResult fps_noise_field_add_shot(
    FpsNoiseField *field,
    uint32_t weapon_slot,
    Vec3 origin,
    bool *out_triggered_frenzy)
{
    if (field == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float noise = resolve_weapon_noise(weapon_slot);
    if (noise <= FLOAT_ZERO) {
        if (out_triggered_frenzy != NULL) { *out_triggered_frenzy = false; }
        return ENGINE_RESULT_OK;
    }
    if (field->seconds_since_shot > field->shot_interval_seconds) {
        field->rapid_shot_counter = U32_ZERO;
    }
    field->seconds_since_shot = FLOAT_ZERO;
    field->accumulated_noise += noise;
    if (field->accumulated_noise > FPS_NOISE_MAX_ACCUMULATION) {
        field->accumulated_noise = FPS_NOISE_MAX_ACCUMULATION;
    }
    field->last_noise_origin = origin;
    if (field->rapid_shot_counter < field->required_shots) { field->rapid_shot_counter += U32_ONE; }

    bool was_frenzy = field->is_frenzy;
    if (field->rapid_shot_counter >= field->required_shots &&
        field->accumulated_noise >= FPS_NOISE_FRENZY_THRESHOLD) {
        field->is_frenzy = true;
        field->frenzy_timer = FPS_NOISE_FRENZY_DURATION_SEC;
    }

    if (out_triggered_frenzy != NULL) {
        *out_triggered_frenzy = (!was_frenzy && field->is_frenzy);
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_noise_field_update(
    FpsNoiseField *field,
    float delta_time)
{
    if (field == NULL || !isfinite(delta_time) || delta_time < FPS_NOISE_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    field->seconds_since_shot = fminf(field->seconds_since_shot + delta_time, FPS_NOISE_FRENZY_DURATION_SEC);
    if (field->seconds_since_shot > field->shot_interval_seconds) { field->rapid_shot_counter = U32_ZERO; }
    float decay = FPS_NOISE_DECAY_RATE_PER_SEC * delta_time;
    field->accumulated_noise -= decay;
    if (field->accumulated_noise < FPS_NOISE_F32_ZERO) {
        field->accumulated_noise = FPS_NOISE_F32_ZERO;
    }

    if (field->is_frenzy) {
        field->frenzy_timer -= delta_time;
        if (field->frenzy_timer <= FPS_NOISE_F32_ZERO &&
            field->accumulated_noise < FPS_NOISE_FRENZY_THRESHOLD) {
            field->is_frenzy = false;
            field->frenzy_timer = FPS_NOISE_F32_ZERO;
            field->rapid_shot_counter = INDEX_FIRST;
        }
    }
    return ENGINE_RESULT_OK;
}

bool fps_noise_field_is_frenzy(
    const FpsNoiseField *field)
{
    if (field == NULL) {
        return false;
    }
    return field->is_frenzy;
}

float fps_noise_field_get_loudness(
    const FpsNoiseField *field)
{
    if (field == NULL) {
        return FPS_NOISE_F32_ZERO;
    }
    return field->accumulated_noise;
}

Vec3 fps_noise_field_get_last_origin(
    const FpsNoiseField *field)
{
    if (field == NULL) {
        return (Vec3){ FPS_NOISE_F32_ZERO, FPS_NOISE_F32_ZERO, FPS_NOISE_F32_ZERO };
    }
    return field->last_noise_origin;
}
