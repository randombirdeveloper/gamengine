#include "game/test_fps_scope_sway.h"
#include <math.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_defs.h"
#include "game/fps_scope_sway.h"
#include "game/test_fps_scope_sway_defs.h"

static void test_amplitude(TestCaseContext *ctx)
{
    FpsScopeSwayState state = {0};
    TEST_CHECK_RESULT(ctx, fps_scope_sway_init(&state), ENGINE_RESULT_OK);

    FpsScopeSwayInput in_stand = {
        .aim_active = true,
        .breath_enabled = true,
        .hold_breath_down = false,
        .stance = FPS_STANCE_STAND,
        .is_moving = false,
        .blend = FPS_F32_ONE,
        .base_sway_degrees = FPS_SWAY_SNIPER_BASE_DEG,
        .elapsed_seconds = FPS_F32_ONE,
        .delta_time = TEST_SWAY_DELTA_60
    };
    FpsScopeSwayOutput out_stand = {0};
    TEST_CHECK_RESULT(ctx, fps_scope_sway_update(&state, &in_stand, &out_stand), ENGINE_RESULT_OK);

    FpsScopeSwayInput in_crouch = in_stand;
    in_crouch.stance = FPS_STANCE_CROUCH;
    FpsScopeSwayOutput out_crouch = {0};
    TEST_CHECK_RESULT(ctx, fps_scope_sway_update(&state, &in_crouch, &out_crouch), ENGINE_RESULT_OK);

    FpsScopeSwayInput in_prone = in_stand;
    in_prone.stance = FPS_STANCE_PRONE;
    FpsScopeSwayOutput out_prone = {0};
    TEST_CHECK_RESULT(ctx, fps_scope_sway_update(&state, &in_prone, &out_prone), ENGINE_RESULT_OK);

    TEST_CHECK_TRUE(ctx, fabsf(out_crouch.sway_degrees.x - out_stand.sway_degrees.x * FPS_SWAY_STANCE_CROUCH) < TEST_SWAY_TOLERANCE);
    TEST_CHECK_TRUE(ctx, fabsf(out_prone.sway_degrees.x - out_stand.sway_degrees.x * FPS_SWAY_STANCE_PRONE) < TEST_SWAY_TOLERANCE);

    FpsScopeSwayInput in_zero = in_stand;
    in_zero.base_sway_degrees = FLOAT_ZERO;
    FpsScopeSwayOutput out_zero = {0};
    TEST_CHECK_RESULT(ctx, fps_scope_sway_update(&state, &in_zero, &out_zero), ENGINE_RESULT_OK);
    TEST_CHECK_TRUE(ctx, fabsf(out_zero.sway_degrees.x) < TEST_SWAY_TOLERANCE);
    TEST_CHECK_TRUE(ctx, fabsf(out_zero.sway_degrees.y) < TEST_SWAY_TOLERANCE);
}

static void test_breath_fsm(TestCaseContext *ctx)
{
    FpsScopeSwayState state = {0};
    TEST_CHECK_RESULT(ctx, fps_scope_sway_init(&state), ENGINE_RESULT_OK);

    FpsScopeSwayInput in_hold = {
        .aim_active = true,
        .breath_enabled = true,
        .hold_breath_down = true,
        .stance = FPS_STANCE_STAND,
        .is_moving = false,
        .blend = FPS_F32_ONE,
        .base_sway_degrees = FPS_SWAY_SNIPER_BASE_DEG,
        .elapsed_seconds = FLOAT_ZERO,
        .delta_time = TEST_SWAY_DELTA_60
    };
    FpsScopeSwayOutput out = {0};
    TEST_CHECK_RESULT(ctx, fps_scope_sway_update(&state, &in_hold, &out), ENGINE_RESULT_OK);
    TEST_CHECK_TRUE(ctx, out.event_breath_in);
    TEST_CHECK_TRUE(ctx, out.breath_state == FPS_BREATH_STATE_HOLDING);

    for (uint32_t step = U32_ZERO; step < TEST_SWAY_STEPS_60 * TEST_SWAY_HOLD_CYCLES; step += U32_ONE) {
        in_hold.elapsed_seconds += TEST_SWAY_DELTA_60;
        TEST_CHECK_RESULT(ctx, fps_scope_sway_update(&state, &in_hold, &out), ENGINE_RESULT_OK);
    }

    TEST_CHECK_TRUE(ctx, out.breath_state == FPS_BREATH_STATE_EXHAUSTED);
    TEST_CHECK_TRUE(ctx, out.breath_fraction == FLOAT_ZERO);
}

static void test_framerate(TestCaseContext *ctx)
{
    FpsScopeSwayState s30 = {0};
    FpsScopeSwayState s60 = {0};
    TEST_CHECK_RESULT(ctx, fps_scope_sway_init(&s30), ENGINE_RESULT_OK);
    TEST_CHECK_RESULT(ctx, fps_scope_sway_init(&s60), ENGINE_RESULT_OK);

    FpsScopeSwayOutput out30 = {0};
    FpsScopeSwayOutput out60 = {0};

    float t30 = FLOAT_ZERO;
    for (uint32_t i = U32_ZERO; i < TEST_SWAY_STEPS_30; i += U32_ONE) {
        t30 += TEST_SWAY_DELTA_30;
        FpsScopeSwayInput in = {true, true, true, FPS_STANCE_STAND, false, FPS_F32_ONE, FPS_SWAY_SNIPER_BASE_DEG, t30, TEST_SWAY_DELTA_30};
        TEST_CHECK_RESULT(ctx, fps_scope_sway_update(&s30, &in, &out30), ENGINE_RESULT_OK);
    }

    float t60 = FLOAT_ZERO;
    for (uint32_t i = U32_ZERO; i < TEST_SWAY_STEPS_60; i += U32_ONE) {
        t60 += TEST_SWAY_DELTA_60;
        FpsScopeSwayInput in = {true, true, true, FPS_STANCE_STAND, false, FPS_F32_ONE, FPS_SWAY_SNIPER_BASE_DEG, t60, TEST_SWAY_DELTA_60};
        TEST_CHECK_RESULT(ctx, fps_scope_sway_update(&s60, &in, &out60), ENGINE_RESULT_OK);
    }

    TEST_CHECK_TRUE(ctx, fabsf(out30.sway_degrees.x - out60.sway_degrees.x) < TEST_SWAY_APPROX_TOLERANCE);
    TEST_CHECK_TRUE(ctx, fabsf(out30.breath_fraction - out60.breath_fraction) < TEST_SWAY_APPROX_TOLERANCE);
}

static void test_invalid(TestCaseContext *ctx)
{
    FpsScopeSwayState state = {0};
    FpsScopeSwayInput input = {0};
    FpsScopeSwayOutput output = {0};

    TEST_CHECK_RESULT(ctx, fps_scope_sway_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_scope_sway_update(NULL, &input, &output), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_scope_sway_update(&state, NULL, &output), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_scope_sway_update(&state, &input, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    input.delta_time = -FPS_F32_ONE;
    TEST_CHECK_RESULT(ctx, fps_scope_sway_update(&state, &input, &output), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_sway_cases[] = {
    {TEST_FPS_SCOPE_SWAY_CASE_AMPLITUDE, test_amplitude},
    {TEST_FPS_SCOPE_SWAY_CASE_BREATH_FSM, test_breath_fsm},
    {TEST_FPS_SCOPE_SWAY_CASE_FRAMERATE, test_framerate},
    {TEST_FPS_SCOPE_SWAY_CASE_INVALID, test_invalid}
};

void test_fps_scope_sway_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_FPS_SCOPE_SWAY_SUITE;
    suite.cases = k_sway_cases;
    suite.case_count = sizeof(k_sway_cases) / sizeof(k_sway_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
