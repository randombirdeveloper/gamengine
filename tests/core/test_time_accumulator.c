#include "core/test_time_accumulator.h"
#include <string.h>
#include "core/clock_defs.h"
#include "core/core_defs.h"
#include "core/test_time_accumulator_defs.h"
#include "core/time_accumulator.h"
#include "framework/test_assertions.h"

static void test_fixed_steps_and_alpha(TestCaseContext *ctx)
{
    TimeAccumulatorConfig cfg = {TEST_TIME_ACC_DT, TEST_TIME_ACC_CLAMP, TEST_TIME_ACC_SCALE_NORMAL, TEST_TIME_ACC_SUBSTEPS_MAX};
    TimeAccumulator acc = {0};
    uint64_t consumed = U64_ZERO;
    double alpha = CLOCK_SECONDS_ZERO;

    TEST_CHECK_OK(ctx, time_accumulator_init(&acc, &cfg));
    TEST_CHECK_TRUE(ctx, time_accumulator_fixed_dt(&acc) == TEST_TIME_ACC_DT);
    TEST_CHECK_U64_EQ(ctx, time_accumulator_step_count(&acc), U64_ZERO);

    TEST_CHECK_OK(ctx, time_accumulator_update(&acc, TEST_TIME_ACC_DELTA_TWO_STEPS));
    while (time_accumulator_consume_step(&acc)) {
        consumed += U64_ONE;
    }
    TEST_CHECK_U64_EQ(ctx, consumed, TEST_TIME_ACC_STEPS_TWO);
    TEST_CHECK_U64_EQ(ctx, time_accumulator_step_count(&acc), TEST_TIME_ACC_STEPS_TWO);

    alpha = time_accumulator_alpha(&acc);
    TEST_CHECK_TRUE(ctx, alpha >= (TEST_TIME_ACC_SCALE_HALF - TEST_TIME_ACC_TOLERANCE) &&
                         alpha <= (TEST_TIME_ACC_SCALE_HALF + TEST_TIME_ACC_TOLERANCE));

    time_accumulator_reset(&acc);
    TEST_CHECK_U64_EQ(ctx, time_accumulator_step_count(&acc), U64_ZERO);
    TEST_CHECK_TRUE(ctx, time_accumulator_alpha(&acc) == CLOCK_SECONDS_ZERO);
}

static void test_spiral_clamp_and_time_scale(TestCaseContext *ctx)
{
    TimeAccumulatorConfig cfg = {TEST_TIME_ACC_DT, TEST_TIME_ACC_CLAMP, TEST_TIME_ACC_SCALE_NORMAL, TEST_TIME_ACC_SUBSTEPS_MAX};
    TimeAccumulator acc = {0};
    uint64_t consumed = U64_ZERO;

    TEST_CHECK_OK(ctx, time_accumulator_init(&acc, &cfg));
    TEST_CHECK_RESULT(
        ctx, time_accumulator_update(&acc, TEST_TIME_ACC_NEGATIVE_DELTA), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, time_accumulator_update(&acc, TEST_TIME_ACC_HUGE_DELTA));
    TEST_CHECK_TRUE(ctx, time_accumulator_total_elapsed(&acc) <= (TEST_TIME_ACC_CLAMP + TEST_TIME_ACC_TOLERANCE));
    while (time_accumulator_consume_step(&acc)) {
        consumed += U64_ONE;
    }
    TEST_CHECK_U64_EQ(ctx, consumed, TEST_TIME_ACC_STEPS_SIX);

    time_accumulator_set_time_scale(&acc, TEST_TIME_ACC_SCALE_DOUBLE);
    time_accumulator_reset(&acc);
    TEST_CHECK_OK(ctx, time_accumulator_update(&acc, TEST_TIME_ACC_DT));
    consumed = U64_ZERO;
    while (time_accumulator_consume_step(&acc)) {
        consumed += U64_ONE;
    }
    TEST_CHECK_U64_EQ(ctx, consumed, TEST_TIME_ACC_STEPS_TWO);
}

static void test_substep_budget_and_drop(TestCaseContext *ctx)
{
    TimeAccumulatorConfig cfg = {TEST_TIME_ACC_DT, TEST_TIME_ACC_BUDGET_CLAMP, TEST_TIME_ACC_SCALE_NORMAL, TEST_TIME_ACC_SUBSTEPS_FOUR};
    TimeAccumulator acc = {0};
    uint64_t consumed = U64_ZERO;

    TEST_CHECK_OK(ctx, time_accumulator_init(&acc, &cfg));
    TEST_CHECK_OK(ctx, time_accumulator_update(&acc, TEST_TIME_ACC_DELTA_TEN_STEPS));
    while (time_accumulator_consume_step(&acc)) {
        consumed += U64_ONE;
    }
    TEST_CHECK_U64_EQ(ctx, consumed, TEST_TIME_ACC_STEPS_FOUR);
    TEST_CHECK_TRUE(ctx, time_accumulator_total_dropped(&acc) > CLOCK_SECONDS_ZERO);
    TEST_CHECK_TRUE(ctx, time_accumulator_alpha(&acc) < CLOCK_ALPHA_MAX);

    TimeAccumulatorConfig invalid_cfg = {CLOCK_SECONDS_ZERO, TEST_TIME_ACC_CLAMP, TEST_TIME_ACC_SCALE_NORMAL, TEST_TIME_ACC_SUBSTEPS_FOUR};
    TEST_CHECK_RESULT(ctx, time_accumulator_init(&acc, &invalid_cfg), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_time_acc_cases[] = {
    {TEST_CASE_TIME_ACC_FIXED_STEPS, test_fixed_steps_and_alpha},
    {TEST_CASE_TIME_ACC_CLAMP_AND_SCALE, test_spiral_clamp_and_time_scale},
    {TEST_CASE_TIME_ACC_SUBSTEP_BUDGET, test_substep_budget_and_drop}};

void test_time_accumulator_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_TIME_ACC_SUITE_NAME;
    suite.cases = k_time_acc_cases;
    suite.case_count = sizeof(k_time_acc_cases) / sizeof(k_time_acc_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
