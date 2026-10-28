#include "core/time_accumulator.h"
#include <string.h>
#include "core/clock_defs.h"
#include "core/core_defs.h"

EngineResult time_accumulator_init(
    TimeAccumulator *acc,
    const TimeAccumulatorConfig *config)
{
    if (acc == NULL || config == NULL ||
        config->fixed_dt_seconds <= CLOCK_SECONDS_ZERO ||
        config->max_clamp_seconds <= CLOCK_SECONDS_ZERO ||
        config->time_scale < CLOCK_SECONDS_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    acc->fixed_dt_seconds = config->fixed_dt_seconds;
    acc->max_clamp_seconds = config->max_clamp_seconds;
    acc->time_scale = config->time_scale;
    acc->accumulated_seconds = CLOCK_SECONDS_ZERO;
    acc->total_elapsed_seconds = CLOCK_SECONDS_ZERO;
    acc->total_steps_executed = U64_ZERO;
    return ENGINE_RESULT_OK;
}

EngineResult time_accumulator_update(
    TimeAccumulator *acc,
    double frame_delta_seconds)
{
    double clamped_delta = CLOCK_SECONDS_ZERO;
    double scaled_delta = CLOCK_SECONDS_ZERO;

    if (acc == NULL || frame_delta_seconds < CLOCK_SECONDS_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    clamped_delta = (frame_delta_seconds > acc->max_clamp_seconds)
                        ? acc->max_clamp_seconds
                        : frame_delta_seconds;
    scaled_delta = clamped_delta * acc->time_scale;
    acc->accumulated_seconds += scaled_delta;
    acc->total_elapsed_seconds += scaled_delta;
    return ENGINE_RESULT_OK;
}

bool time_accumulator_consume_step(TimeAccumulator *acc)
{
    if (acc == NULL || acc->accumulated_seconds < acc->fixed_dt_seconds) {
        return false;
    }
    acc->accumulated_seconds -= acc->fixed_dt_seconds;
    acc->total_steps_executed += U64_ONE;
    return true;
}

double time_accumulator_alpha(const TimeAccumulator *acc)
{
    double raw_alpha = CLOCK_SECONDS_ZERO;
    if (acc == NULL || acc->fixed_dt_seconds <= CLOCK_SECONDS_ZERO) {
        return CLOCK_ALPHA_MIN;
    }
    raw_alpha = acc->accumulated_seconds / acc->fixed_dt_seconds;
    if (raw_alpha < CLOCK_ALPHA_MIN) {
        return CLOCK_ALPHA_MIN;
    }
    if (raw_alpha > CLOCK_ALPHA_MAX) {
        return CLOCK_ALPHA_MAX;
    }
    return raw_alpha;
}

void time_accumulator_reset(TimeAccumulator *acc)
{
    if (acc != NULL) {
        acc->accumulated_seconds = CLOCK_SECONDS_ZERO;
        acc->total_elapsed_seconds = CLOCK_SECONDS_ZERO;
        acc->total_steps_executed = U64_ZERO;
    }
}

void time_accumulator_set_time_scale(TimeAccumulator *acc, double scale)
{
    if (acc != NULL && scale >= CLOCK_SECONDS_ZERO) {
        acc->time_scale = scale;
    }
}

double time_accumulator_fixed_dt(const TimeAccumulator *acc)
{
    return (acc != NULL) ? acc->fixed_dt_seconds : CLOCK_SECONDS_ZERO;
}

double time_accumulator_total_elapsed(const TimeAccumulator *acc)
{
    return (acc != NULL) ? acc->total_elapsed_seconds : CLOCK_SECONDS_ZERO;
}

uint64_t time_accumulator_step_count(const TimeAccumulator *acc)
{
    return (acc != NULL) ? acc->total_steps_executed : U64_ZERO;
}
