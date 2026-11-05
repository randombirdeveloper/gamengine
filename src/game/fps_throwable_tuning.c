#include "game/fps_throwable_tuning.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_defs.h"

static bool positive(float value)
{
    return isfinite(value) && value > FPS_F32_ZERO;
}

static bool unit_range(float value)
{
    return isfinite(value) && value >= FPS_F32_ZERO && value <= FPS_THROWABLE_TUNING_MAX_RATIO;
}

static bool kinds_valid(const FpsThrowableTuning *tuning)
{
    for (uint32_t kind = FPS_U32_ZERO; kind < FPS_THROWABLE_KIND_COUNT; kind += FPS_U32_ONE) {
        const FpsThrowableKindTuning *entry = &tuning->kinds[kind];
        if (!positive(entry->throw_speed) || !isfinite(entry->upward_speed) || !positive(entry->fuse_seconds)) {
            return false;
        }
    }
    return true;
}

static bool flash_valid(const FpsThrowableFlashTuning *flash)
{
    return unit_range(flash->occluded_factor) && unit_range(flash->facing_weight) &&
        positive(flash->monster_blind_seconds) && unit_range(flash->monster_blind_speed_factor) &&
        unit_range(flash->monster_blind_min_falloff);
}

static bool feedback_valid(const FpsThrowableFeedbackTuning *feedback)
{
    return positive(feedback->grenade_light_radius) && positive(feedback->grenade_light_seconds) &&
        positive(feedback->grenade_shake_amplitude_degrees) && positive(feedback->grenade_shake_seconds) &&
        positive(feedback->grenade_shake_radius) && positive(feedback->flash_light_radius) &&
        positive(feedback->flash_sphere_seconds) && positive(feedback->audible_radius) &&
        feedback->grenade_particle_count > FPS_U32_ZERO;
}

EngineResult fps_throwable_tuning_travel_bound(
    const FpsThrowableTuning *tuning, uint32_t kind, float *out_distance)
{
    if (tuning == NULL || out_distance == NULL || kind >= FPS_THROWABLE_KIND_COUNT ||
        !isfinite(tuning->drag) || tuning->drag < FPS_F32_ZERO || tuning->drag > FPS_F32_ONE) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    const FpsThrowableKindTuning *entry = &tuning->kinds[kind];
    float distance = entry->throw_speed * entry->fuse_seconds;
    if (tuning->drag <= FPS_THROWABLE_TUNING_DRAG_EPSILON) {
        distance = FPS_F32_ZERO;
    } else if (tuning->drag < FPS_F32_ONE - FPS_THROWABLE_TUNING_DRAG_EPSILON) {
        distance = entry->throw_speed * (FPS_F32_ONE - powf(tuning->drag, entry->fuse_seconds)) / -logf(tuning->drag);
    }
    *out_distance = distance;
    return ENGINE_RESULT_OK;
}

static bool travel_valid(const FpsThrowableTuning *tuning)
{
    float grenade = FPS_F32_ZERO;
    float flash = FPS_F32_ZERO;
    if (fps_throwable_tuning_travel_bound(tuning, FPS_THROWABLE_KIND_GRENADE, &grenade) != ENGINE_RESULT_OK ||
        fps_throwable_tuning_travel_bound(tuning, FPS_THROWABLE_KIND_FLASH, &flash) != ENGINE_RESULT_OK) {
        return false;
    }
    return flash <= tuning->flash_radius * FPS_THROWABLE_TUNING_FLASH_TRAVEL_MAX_RATIO &&
        grenade >= tuning->grenade_radius * FPS_THROWABLE_TUNING_GRENADE_TRAVEL_MIN_RATIO;
}

EngineResult fps_throwable_tuning_validate(const FpsThrowableTuning *tuning)
{
    if (tuning == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    bool valid = isfinite(tuning->gravity) && tuning->gravity >= FPS_F32_ZERO && unit_range(tuning->drag) &&
        unit_range(tuning->bounce) && isfinite(tuning->floor_y) && kinds_valid(tuning) &&
        positive(tuning->grenade_radius) && positive(tuning->flash_radius) && positive(tuning->flash_seconds) &&
        positive(tuning->model_scale) && tuning->grenade_damage > FPS_U32_ZERO &&
        tuning->initial_grenades <= FPS_THROWABLE_CAPACITY && tuning->initial_flashes <= FPS_THROWABLE_CAPACITY &&
        flash_valid(&tuning->flash) && feedback_valid(&tuning->feedback);
    if (!valid || !travel_valid(tuning)) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    return ENGINE_RESULT_OK;
}
