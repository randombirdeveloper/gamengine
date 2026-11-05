#include "game/test_fps_aim_tuning.h"
#include <math.h>
#include "framework/test_assertions.h"
#include "game/fps_aim_tuning.h"
#include "game/test_fps_gpu_fixture.h"
#include "game/test_fps_aim_tuning_defs.h"

static void test_tuning_valid(TestCaseContext *ctx)
{
    FpsAimSettings s = {FPS_AIM_MODE_HOLD, 0.10f, 0.15f, 1.0f};
    TEST_CHECK_OK(ctx, fps_aim_tuning_validate(&s));
    s.mode = FPS_AIM_MODE_TOGGLE;
    TEST_CHECK_OK(ctx, fps_aim_tuning_validate(&s));
    TEST_CHECK_RESULT(ctx, fps_aim_tuning_validate(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_tuning_invalid(TestCaseContext *ctx)
{
    FpsAimSettings s = {FPS_AIM_MODE_HOLD, 0.10f, 0.15f, 1.0f};
    s.wheel_deadzone = 0.001f;
    TEST_CHECK_RESULT(ctx, fps_aim_tuning_validate(&s), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    s.wheel_deadzone = 0.10f;
    s.stage_blend_seconds = 0.001f;
    TEST_CHECK_RESULT(ctx, fps_aim_tuning_validate(&s), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    s.stage_blend_seconds = 0.15f;
    s.look_sensitivity_scale = 0.001f;
    TEST_CHECK_RESULT(ctx, fps_aim_tuning_validate(&s), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_scope_valid_invalid(TestCaseContext *ctx)
{
    FpsAimWeaponScope scope = {0};
    scope.enabled = false;
    TEST_CHECK_OK(ctx, fps_aim_scope_validate(&scope));

    scope.enabled = true;
    scope.stage_count = 2;
    scope.stages[0] = 1.35f;
    scope.stages[1] = 2.50f;
    scope.blend_seconds = 0.20f;
    scope.stage_blend_seconds = 0.10f;
    scope.scope_sensitivity = 1.0f;
    scope.kick_scale = 0.8f;
    scope.move_scale = 0.7f;
    scope.bob_scale = 0.15f;
    scope.spread_scale = 0.5f;
    scope.move_spread_degrees = 0.5f;
    TEST_CHECK_OK(ctx, fps_aim_scope_validate(&scope));

    scope.stage_count = 0;
    TEST_CHECK_RESULT(ctx, fps_aim_scope_validate(&scope), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    scope.stage_count = 2;
    scope.stages[0] = 0.5f;
    TEST_CHECK_RESULT(ctx, fps_aim_scope_validate(&scope), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_tuning_load_vfs(TestCaseContext *ctx)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(ctx, test_fps_gpu_fixture_init(&fixture, ctx->allocator));
    FpsAimSettings settings = {0};
    TEST_CHECK_OK(ctx, fps_aim_tuning_load(ctx->allocator, &fixture.vfs, &settings));
    TEST_CHECK_TRUE(ctx, settings.mode == FPS_AIM_MODE_HOLD);
    TEST_CHECK_TRUE(ctx, settings.wheel_deadzone > 0.05f);
    TEST_CHECK_RESULT(ctx, fps_aim_tuning_load(NULL, &fixture.vfs, &settings), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_aim_tuning_load(ctx->allocator, NULL, &settings), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_aim_tuning_load(ctx->allocator, &fixture.vfs, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    test_fps_gpu_fixture_cleanup(&fixture);
}

static const TestCaseDesc k_tuning_cases[] = {
    {TEST_FPS_AIM_TUNING_CASE_VALID, test_tuning_valid},
    {TEST_FPS_AIM_TUNING_CASE_INVALID, test_tuning_invalid},
    {TEST_FPS_AIM_TUNING_CASE_SCOPE, test_scope_valid_invalid},
    {TEST_FPS_AIM_TUNING_CASE_LOAD, test_tuning_load_vfs}
};

void test_fps_aim_tuning_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_FPS_AIM_TUNING_SUITE;
    suite.cases = k_tuning_cases;
    suite.case_count = sizeof(k_tuning_cases) / sizeof(k_tuning_cases[0]);
    test_runner_register_suite(runner, &suite);
}
