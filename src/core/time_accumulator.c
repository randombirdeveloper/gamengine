#include "core/time_accumulator.h"
#include <string.h>
#include "core/clock_defs.h"
#include "core/core_defs.h"

EngineResult time_accumulator_init(
    TimeAccumulator *acc,
    const TimeAccumulatorConfig *config)
{
    if (acc == NULL || config == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (config->fixed_dt_seconds != config->fixed_dt_seconds ||
        config->fixed_dt_seconds <= CLOCK_SECONDS_ZERO ||
        config->fixed_dt_seconds > CLOCK_DELTA_MAX_VALID) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (config->max_clamp_seconds != config->max_clamp_seconds ||
        config->max_clamp_seconds <= CLOCK_SECONDS_ZERO ||
        config->max_clamp_seconds > CLOCK_DELTA_MAX_VALID) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (config->time_scale != config->time_scale ||
        config->time_scale < CLOCK_SECONDS_ZERO ||
        config->time_scale > CLOCK_TIME_SCALE_MAX_VALID) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    acc->fixed_dt_seconds = config->fixed_dt_seconds;
    acc->max_clamp_seconds = config->max_clamp_seconds;
    acc->time_scale = config->time_scale;
    acc->max_substeps = (config->max_substeps > CLOCK_SUBSTEPS_ZERO) ? config->max_substeps : CLOCK_MAX_SUBSTEPS_DEFAULT;
    acc->substeps_consumed_this_frame = CLOCK_SUBSTEPS_ZERO;
    acc->accumulated_seconds = CLOCK_SECONDS_ZERO;
    acc->total_elapsed_seconds = CLOCK_SECONDS_ZERO;
    acc->total_dropped_seconds = CLOCK_SECONDS_ZERO;
    acc->total_steps_executed = U64_ZERO;
    return ENGINE_RESULT_OK;
}

EngineResult time_accumulator_update(
    TimeAccumulator *acc,
    double frame_delta_seconds)
{
    double clamped_delta = CLOCK_SECONDS_ZERO;
    double scaled_delta = CLOCK_SECONDS_ZERO;

    if (acc == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (frame_delta_seconds != frame_delta_seconds ||
        frame_delta_seconds < CLOCK_SECONDS_ZERO ||
        frame_delta_seconds > CLOCK_DELTA_MAX_VALID) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    acc->substeps_consumed_this_frame = CLOCK_SUBSTEPS_ZERO;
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
    if (acc->substeps_consumed_this_frame >= acc->max_substeps) {
        uint64_t dropped_count = (uint64_t)(acc->accumulated_seconds / acc->fixed_dt_seconds);
        double dropped_time = (double)dropped_count * acc->fixed_dt_seconds;
        acc->accumulated_seconds -= dropped_time;
        acc->total_dropped_seconds += dropped_time;
        return false;
    }
    acc->accumulated_seconds -= acc->fixed_dt_seconds;
    acc->substeps_consumed_this_frame += U32_ONE;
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
        acc->total_dropped_seconds = CLOCK_SECONDS_ZERO;
        acc->total_steps_executed = U64_ZERO;
        acc->substeps_consumed_this_frame = CLOCK_SUBSTEPS_ZERO;
    }
}

void time_accumulator_set_time_scale(TimeAccumulator *acc, double scale)
{
    if (acc != NULL && scale >= CLOCK_SECONDS_ZERO && scale <= CLOCK_TIME_SCALE_MAX_VALID) {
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

double time_accumulator_total_dropped(const TimeAccumulator *acc)
{
    return (acc != NULL) ? acc->total_dropped_seconds : CLOCK_SECONDS_ZERO;
}

uint64_t time_accumulator_step_count(const TimeAccumulator *acc)
{
    return (acc != NULL) ? acc->total_steps_executed : U64_ZERO;
}

uint32_t time_accumulator_substeps_this_frame(const TimeAccumulator *acc)
{
    return (acc != NULL) ? acc->substeps_consumed_this_frame : CLOCK_SUBSTEPS_ZERO;
}
