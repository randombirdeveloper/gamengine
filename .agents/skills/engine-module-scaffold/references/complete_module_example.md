# Golden Reference Example: Complete 100%-Compliant 5-File Engine Module

This reference demonstrates an end-to-end C17 module (`src/core/time_accumulator`) and its unit test suite (`tests/core/test_time_accumulator`) obeying **every single constitutional rule**:

- `0` comments anywhere (`//` or `/* */`)
- `0` magic numbers or raw string literals inside `.c` files
- `1:1` `.h` and `.c` pairing (`<= 300` lines per file)
- Explicit `struct` encapsulation, `ENGINE_NODISCARD EngineResult`, zero global state, and complete 4-tier boundary/state tests

---

## 1. `src/core/time_accumulator_defs.h`

```c
#ifndef CORE_TIME_ACCUMULATOR_DEFS_H
#define CORE_TIME_ACCUMULATOR_DEFS_H

#define TIME_ACCUM_ZERO_SECONDS 0.0
#define TIME_ACCUM_MIN_FIXED_STEP_SECONDS 0.0001
#define TIME_ACCUM_MAX_FIXED_STEP_SECONDS 1.0
#define TIME_ACCUM_MIN_SUBSTEPS_LIMIT 1U
#define TIME_ACCUM_ZERO_SUBSTEPS 0U
#define TIME_ACCUM_SINGLE_SUBSTEP 1U
#define TIME_ACCUM_ALPHA_MIN 0.0
#define TIME_ACCUM_ALPHA_MAX 1.0

#endif
```

---

## 2. `src/core/time_accumulator.h`

```c
#ifndef CORE_TIME_ACCUMULATOR_H
#define CORE_TIME_ACCUMULATOR_H

#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"

typedef struct TimeAccumulatorConfig {
    double fixed_step_seconds;
    double max_frame_delta_clamp_seconds;
    uint32_t max_substeps_per_frame;
} TimeAccumulatorConfig;

typedef struct TimeAccumulator {
    TimeAccumulatorConfig config;
    double banked_seconds;
    double interpolation_alpha;
    uint32_t last_substep_count;
} TimeAccumulator;

ENGINE_NODISCARD EngineResult time_accumulator_init(
    TimeAccumulator *accumulator,
    const TimeAccumulatorConfig *config);

ENGINE_NODISCARD EngineResult time_accumulator_advance(
    TimeAccumulator *accumulator,
    double raw_frame_delta_seconds,
    uint32_t *out_substeps_to_execute);

#endif
```

---

## 3. `src/core/time_accumulator.c`

```c
#include "core/time_accumulator.h"
#include <stddef.h>
#include "core/time_accumulator_defs.h"

static double clamp_double(double value, double minimum, double maximum)
{
    if (value < minimum) {
        return minimum;
    }
    if (value > maximum) {
        return maximum;
    }
    return value;
}

EngineResult time_accumulator_init(
    TimeAccumulator *accumulator,
    const TimeAccumulatorConfig *config)
{
    if (accumulator == NULL || config == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    if (config->fixed_step_seconds < TIME_ACCUM_MIN_FIXED_STEP_SECONDS ||
        config->fixed_step_seconds > TIME_ACCUM_MAX_FIXED_STEP_SECONDS ||
        config->max_frame_delta_clamp_seconds < config->fixed_step_seconds ||
        config->max_substeps_per_frame < TIME_ACCUM_MIN_SUBSTEPS_LIMIT) {
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }

    *accumulator = (TimeAccumulator){0};
    accumulator->config = *config;
    accumulator->banked_seconds = TIME_ACCUM_ZERO_SECONDS;
    accumulator->interpolation_alpha = TIME_ACCUM_ALPHA_MIN;
    accumulator->last_substep_count = TIME_ACCUM_ZERO_SUBSTEPS;
    return ENGINE_RESULT_OK;
}

EngineResult time_accumulator_advance(
    TimeAccumulator *accumulator,
    double raw_frame_delta_seconds,
    uint32_t *out_substeps_to_execute)
{
    double clamped_delta = TIME_ACCUM_ZERO_SECONDS;
    uint32_t substeps = TIME_ACCUM_ZERO_SUBSTEPS;

    if (accumulator == NULL || out_substeps_to_execute == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (raw_frame_delta_seconds < TIME_ACCUM_ZERO_SECONDS) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    clamped_delta = clamp_double(
        raw_frame_delta_seconds,
        TIME_ACCUM_ZERO_SECONDS,
        accumulator->config.max_frame_delta_clamp_seconds);

    accumulator->banked_seconds += clamped_delta;

    while (accumulator->banked_seconds >= accumulator->config.fixed_step_seconds &&
           substeps < accumulator->config.max_substeps_per_frame) {
        accumulator->banked_seconds -= accumulator->config.fixed_step_seconds;
        substeps += TIME_ACCUM_SINGLE_SUBSTEP;
    }

    if (substeps == accumulator->config.max_substeps_per_frame &&
        accumulator->banked_seconds >= accumulator->config.fixed_step_seconds) {
        accumulator->banked_seconds = TIME_ACCUM_ZERO_SECONDS;
    }

    accumulator->interpolation_alpha = clamp_double(
        accumulator->banked_seconds / accumulator->config.fixed_step_seconds,
        TIME_ACCUM_ALPHA_MIN,
        TIME_ACCUM_ALPHA_MAX);
    accumulator->last_substep_count = substeps;
    *out_substeps_to_execute = substeps;
    return ENGINE_RESULT_OK;
}
```

---

## 4. `tests/core/test_time_accumulator.h` & `tests/core/test_time_accumulator.c`

`tests/core/test_time_accumulator.h`:

```c
#ifndef TESTS_CORE_TEST_TIME_ACCUMULATOR_H
#define TESTS_CORE_TEST_TIME_ACCUMULATOR_H

#include "framework/test_runner.h"

void test_time_accumulator_register_suite(TestRunner *runner);

#endif
```

`tests/core/test_time_accumulator_defs.h`:

```c
#ifndef TESTS_CORE_TEST_TIME_ACCUMULATOR_DEFS_H
#define TESTS_CORE_TEST_TIME_ACCUMULATOR_DEFS_H

#define TEST_ACCUM_SUITE_NAME "core.time_accumulator"
#define TEST_CASE_INIT_VALIDATION "init_rejects_null_and_invalid_bounds"
#define TEST_CASE_STEP_AND_ALPHA "advance_computes_exact_substeps_and_alpha"
#define TEST_STEP_60HZ_SECONDS (1.0 / 60.0)
#define TEST_MAX_CLAMP_SECONDS 0.25
#define TEST_MAX_SUBSTEPS 4U
#define TEST_NEGATIVE_DELTA (-0.01)
#define TEST_TWO_AND_HALF_STEPS (2.5 / 60.0)
#define TEST_EXPECTED_TWO_STEPS 2U
#define TEST_EXPECTED_HALF_ALPHA 0.5
#define TEST_FLOAT_TOLERANCE 0.000001

#endif
```
