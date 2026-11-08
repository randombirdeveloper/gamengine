#include "game/fps_energy.h"
#include <math.h>
#include "game/fps_energy_defs.h"
#include "math/scalar_ops.h"

static bool tuning_valid(const FpsEnergyTuning *tuning)
{
    if (tuning == NULL) { return false; }
    if (!isfinite(tuning->maximum) || tuning->maximum <= FPS_ENERGY_F32_ZERO) { return false; }
    if (!isfinite(tuning->sprint_drain_per_second) || tuning->sprint_drain_per_second <= FPS_ENERGY_F32_ZERO) { return false; }
    if (!isfinite(tuning->jump_cost) || tuning->jump_cost <= FPS_ENERGY_F32_ZERO) { return false; }
    if (!isfinite(tuning->push_drain_per_second) || tuning->push_drain_per_second <= FPS_ENERGY_F32_ZERO) { return false; }
    if (!isfinite(tuning->fast_push_drain_per_second) || tuning->fast_push_drain_per_second <= FPS_ENERGY_F32_ZERO) { return false; }
    if (!isfinite(tuning->shove_cost) || tuning->shove_cost <= FPS_ENERGY_F32_ZERO) { return false; }
    if (!isfinite(tuning->recovery_delay_seconds) || tuning->recovery_delay_seconds < FPS_ENERGY_F32_ZERO) { return false; }
    if (!isfinite(tuning->idle_recovery_per_second) || tuning->idle_recovery_per_second <= FPS_ENERGY_F32_ZERO) { return false; }
    if (!isfinite(tuning->walk_recovery_per_second) || tuning->walk_recovery_per_second < FPS_ENERGY_F32_ZERO) { return false; }
    if (!isfinite(tuning->bed_recovery_per_second) || tuning->bed_recovery_per_second <= FPS_ENERGY_F32_ZERO) { return false; }
    if (!isfinite(tuning->bed_settle_seconds) || tuning->bed_settle_seconds < FPS_ENERGY_F32_ZERO) { return false; }
    if (!isfinite(tuning->low_threshold) || tuning->low_threshold <= FPS_ENERGY_F32_ZERO || tuning->low_threshold > tuning->maximum) { return false; }
    if (!isfinite(tuning->exhausted_enter) || tuning->exhausted_enter < FPS_ENERGY_F32_ZERO) { return false; }
    if (!isfinite(tuning->exhausted_exit) || tuning->exhausted_exit <= tuning->exhausted_enter || tuning->exhausted_exit > tuning->maximum) { return false; }
    if (!isfinite(tuning->minimum_walk_multiplier) || tuning->minimum_walk_multiplier <= FPS_ENERGY_F32_ZERO || tuning->minimum_walk_multiplier > FPS_ENERGY_F32_ONE) { return false; }
    return true;
}

static void sync_exhausted(FpsEnergyState *state, const FpsEnergyTuning *tuning)
{
    if (state->current <= tuning->exhausted_enter) {
        state->exhausted = true;
    } else if (state->current >= tuning->exhausted_exit) {
        state->exhausted = false;
    }
}

EngineResult fps_energy_init(FpsEnergyState *state, const FpsEnergyTuning *tuning)
{
    if (state == NULL || !tuning_valid(tuning)) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    state->current = tuning->maximum;
    state->recovery_delay_seconds = FPS_ENERGY_F32_ZERO;
    state->bed_settle_seconds = FPS_ENERGY_F32_ZERO;
    state->exhausted = false;
    return ENGINE_RESULT_OK;
}

EngineResult fps_energy_consume(
    FpsEnergyState *state,
    const FpsEnergyTuning *tuning,
    float amount,
    bool *out_accepted)
{
    if (state == NULL || tuning == NULL || out_accepted == NULL || !isfinite(amount) || amount < FPS_ENERGY_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (tuning->maximum <= FPS_ENERGY_F32_ZERO) {
        *out_accepted = true;
        return ENGINE_RESULT_OK;
    }
    if (!tuning_valid(tuning)) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_accepted = false;
    if (state->exhausted || state->current < amount) { return ENGINE_RESULT_OK; }
    state->current = math_clamp_f32(state->current - amount, FPS_ENERGY_F32_ZERO, tuning->maximum);
    state->recovery_delay_seconds = tuning->recovery_delay_seconds;
    state->bed_settle_seconds = FPS_ENERGY_F32_ZERO;
    sync_exhausted(state, tuning);
    *out_accepted = true;
    return ENGINE_RESULT_OK;
}

EngineResult fps_energy_step(
    FpsEnergyState *state,
    const FpsEnergyTuning *tuning,
    bool sprinting,
    bool moving,
    bool resting_on_gurney,
    float delta_time)
{
    if (state == NULL || tuning == NULL || !isfinite(delta_time) || delta_time <= FPS_ENERGY_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (tuning->maximum <= FPS_ENERGY_F32_ZERO) { return ENGINE_RESULT_OK; }
    if (!tuning_valid(tuning)) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (sprinting && moving && !state->exhausted) {
        state->current = math_clamp_f32(state->current - tuning->sprint_drain_per_second * delta_time, FPS_ENERGY_F32_ZERO, tuning->maximum);
        state->recovery_delay_seconds = tuning->recovery_delay_seconds;
        state->bed_settle_seconds = FPS_ENERGY_F32_ZERO;
        sync_exhausted(state, tuning);
        return ENGINE_RESULT_OK;
    }
    if (!resting_on_gurney) { state->bed_settle_seconds = FPS_ENERGY_F32_ZERO; }
    if (state->recovery_delay_seconds > FPS_ENERGY_F32_ZERO) {
        state->recovery_delay_seconds = math_max_f32(state->recovery_delay_seconds - delta_time, FPS_ENERGY_F32_ZERO);
        return ENGINE_RESULT_OK;
    }
    float rate = moving ? tuning->walk_recovery_per_second : tuning->idle_recovery_per_second;
    if (resting_on_gurney) {
        state->bed_settle_seconds += delta_time;
        if (state->bed_settle_seconds >= tuning->bed_settle_seconds) {
            rate = tuning->bed_recovery_per_second;
        }
    }
    state->current = math_clamp_f32(state->current + rate * delta_time, FPS_ENERGY_F32_ZERO, tuning->maximum);
    sync_exhausted(state, tuning);
    return ENGINE_RESULT_OK;
}

bool fps_energy_can_sprint(const FpsEnergyState *state)
{
    return state != NULL && !state->exhausted;
}

float fps_energy_speed_multiplier(const FpsEnergyState *state, const FpsEnergyTuning *tuning)
{
    if (state == NULL || !tuning_valid(tuning)) { return FPS_ENERGY_F32_ONE; }
    float ratio = math_clamp_f32(state->current / tuning->low_threshold, FPS_ENERGY_F32_ZERO, FPS_ENERGY_F32_ONE);
    return tuning->minimum_walk_multiplier + (FPS_ENERGY_F32_ONE - tuning->minimum_walk_multiplier) * ratio;
}
