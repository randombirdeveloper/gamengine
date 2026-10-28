#ifndef CORE_TIME_ACCUMULATOR_H
#define CORE_TIME_ACCUMULATOR_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"

typedef struct TimeAccumulatorConfig {
    double fixed_dt_seconds;
    double max_clamp_seconds;
    double time_scale;
} TimeAccumulatorConfig;

typedef struct TimeAccumulator {
    double fixed_dt_seconds;
    double max_clamp_seconds;
    double time_scale;
    double accumulated_seconds;
    double total_elapsed_seconds;
    uint64_t total_steps_executed;
} TimeAccumulator;

ENGINE_NODISCARD EngineResult time_accumulator_init(
    TimeAccumulator *acc,
    const TimeAccumulatorConfig *config);

ENGINE_NODISCARD EngineResult time_accumulator_update(
    TimeAccumulator *acc,
    double frame_delta_seconds);

bool time_accumulator_consume_step(TimeAccumulator *acc);

double time_accumulator_alpha(const TimeAccumulator *acc);

void time_accumulator_reset(TimeAccumulator *acc);

void time_accumulator_set_time_scale(TimeAccumulator *acc, double scale);

double time_accumulator_fixed_dt(const TimeAccumulator *acc);

double time_accumulator_total_elapsed(const TimeAccumulator *acc);

uint64_t time_accumulator_step_count(const TimeAccumulator *acc);

#endif
