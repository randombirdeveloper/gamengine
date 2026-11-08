#include "game/test_fps_energy.h"
#include <math.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_energy.h"
#include "game/fps_energy_defs.h"
#include "game/test_fps_energy_defs.h"

static FpsEnergyTuning test_tuning(void)
{
    FpsEnergyTuning tuning = {0};
    tuning.maximum = TEST_FPS_ENERGY_MAX;
    tuning.sprint_drain_per_second = TEST_FPS_ENERGY_SPRINT;
    tuning.jump_cost = TEST_FPS_ENERGY_JUMP;
    tuning.push_drain_per_second = TEST_FPS_ENERGY_PUSH;
    tuning.fast_push_drain_per_second = TEST_FPS_ENERGY_FAST_PUSH;
    tuning.shove_cost = TEST_FPS_ENERGY_SHOVE;
    tuning.recovery_delay_seconds = TEST_FPS_ENERGY_DELAY;
    tuning.idle_recovery_per_second = TEST_FPS_ENERGY_IDLE;
    tuning.walk_recovery_per_second = TEST_FPS_ENERGY_WALK;
    tuning.bed_recovery_per_second = TEST_FPS_ENERGY_BED;
    tuning.bed_settle_seconds = TEST_FPS_ENERGY_SETTLE;
    tuning.low_threshold = TEST_FPS_ENERGY_LOW;
    tuning.exhausted_enter = TEST_FPS_ENERGY_ENTER;
    tuning.exhausted_exit = TEST_FPS_ENERGY_EXIT;
    tuning.minimum_walk_multiplier = TEST_FPS_ENERGY_MIN_SPEED;
    return tuning;
}

static void test_flow(TestCaseContext *context)
{
    FpsEnergyTuning tuning = test_tuning();
    FpsEnergyState state = {0};
    TEST_CHECK_OK(context, fps_energy_init(&state, &tuning));
    TEST_CHECK_FLOAT_NEAR(context, state.current, TEST_FPS_ENERGY_MAX, TEST_FPS_ENERGY_EPS);
    TEST_CHECK_OK(context, fps_energy_step(&state, &tuning, true, true, false, TEST_FPS_ENERGY_DT));
    TEST_CHECK_FLOAT_NEAR(context, state.current, TEST_FPS_ENERGY_MAX - TEST_FPS_ENERGY_SPRINT, TEST_FPS_ENERGY_EPS);
    bool accepted = false;
    TEST_CHECK_OK(context, fps_energy_consume(&state, &tuning, TEST_FPS_ENERGY_JUMP, &accepted));
    TEST_CHECK_TRUE(context, accepted);
    TEST_CHECK_TRUE(context, fps_energy_can_sprint(&state));
    state.current = TEST_FPS_ENERGY_ENTER;
    TEST_CHECK_OK(context, fps_energy_consume(&state, &tuning, FPS_ENERGY_F32_ZERO, &accepted));
    TEST_CHECK_TRUE(context, state.exhausted);
    TEST_CHECK_FALSE(context, fps_energy_can_sprint(&state));
    TEST_CHECK_FLOAT_NEAR(context, fps_energy_speed_multiplier(&state, &tuning),
        TEST_FPS_ENERGY_MIN_SPEED + (FPS_ENERGY_F32_ONE - TEST_FPS_ENERGY_MIN_SPEED) * (TEST_FPS_ENERGY_ENTER / TEST_FPS_ENERGY_LOW),
        TEST_FPS_ENERGY_EPS);
    state.recovery_delay_seconds = FPS_ENERGY_F32_ZERO;
    TEST_CHECK_OK(context, fps_energy_step(&state, &tuning, false, false, true, TEST_FPS_ENERGY_SETTLE));
    TEST_CHECK_OK(context, fps_energy_step(&state, &tuning, false, false, true, TEST_FPS_ENERGY_DT));
    TEST_CHECK_FALSE(context, state.exhausted);
}

static void test_invalid(TestCaseContext *context)
{
    FpsEnergyTuning tuning = test_tuning();
    FpsEnergyState state = {0};
    bool accepted = false;
    TEST_CHECK_RESULT(context, fps_energy_init(NULL, &tuning), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_energy_init(&state, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_energy_step(NULL, &tuning, false, false, false, TEST_FPS_ENERGY_DT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_energy_step(&state, &tuning, false, false, false, FPS_ENERGY_F32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_energy_consume(&state, &tuning, -TEST_FPS_ENERGY_DT, &accepted), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_energy_consume(&state, &tuning, TEST_FPS_ENERGY_DT, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

void test_fps_energy_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_FPS_ENERGY_CASE_FLOW, test_flow},
        {TEST_FPS_ENERGY_CASE_INVALID, test_invalid}
    };
    const TestSuiteDesc suite = {TEST_FPS_ENERGY_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
