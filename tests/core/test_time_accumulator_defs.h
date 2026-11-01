#ifndef TESTS_CORE_TEST_TIME_ACCUMULATOR_DEFS_H
#define TESTS_CORE_TEST_TIME_ACCUMULATOR_DEFS_H

#include <stdint.h>

#define TEST_TIME_ACC_SUITE_NAME "core.time_accumulator"
#define TEST_CASE_TIME_ACC_FIXED_STEPS "time_accumulator_fixed_steps_and_alpha"
#define TEST_CASE_TIME_ACC_CLAMP_AND_SCALE "time_accumulator_spiral_clamp_and_time_scale"
#define TEST_CASE_TIME_ACC_SUBSTEP_BUDGET "time_accumulator_substep_budget_and_drop"

#define TEST_TIME_ACC_DT (1.0 / 60.0)
#define TEST_TIME_ACC_CLAMP (0.1)
#define TEST_TIME_ACC_BUDGET_CLAMP (0.25)
#define TEST_TIME_ACC_SCALE_NORMAL (1.0)
#define TEST_TIME_ACC_SCALE_DOUBLE (2.0)
#define TEST_TIME_ACC_SCALE_HALF (0.5)

#define TEST_TIME_ACC_DELTA_TWO_STEPS (2.5 / 60.0)
#define TEST_TIME_ACC_DELTA_TEN_STEPS (10.0 / 60.0)
#define TEST_TIME_ACC_HUGE_DELTA (1.0)
#define TEST_TIME_ACC_NEGATIVE_DELTA (-0.01)
#define TEST_TIME_ACC_TOLERANCE (0.0001)

#define TEST_TIME_ACC_SUBSTEPS_MAX ((uint32_t)8U)
#define TEST_TIME_ACC_SUBSTEPS_FOUR ((uint32_t)4U)
#define TEST_TIME_ACC_STEPS_TWO ((uint64_t)2ULL)
#define TEST_TIME_ACC_STEPS_FOUR ((uint64_t)4ULL)
#define TEST_TIME_ACC_STEPS_SIX ((uint64_t)6ULL)
#define TEST_TIME_ACC_STEPS_EIGHT ((uint64_t)8ULL)

#endif
