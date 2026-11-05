#include "game/test_fps_aim_optics.h"
#include <math.h>
#include "framework/test_assertions.h"
#include "game/fps_aim_optics.h"
#include "game/test_fps_aim_optics_defs.h"

static void test_optics_mag(TestCaseContext *ctx)
{
    FpsAimState state = {0};
    FpsAimWeaponScope scope = {0};
    scope.enabled = true;
    scope.stage_count = 2;
    scope.stages[0] = 4.0f;
    scope.stages[1] = 8.0f;

    state.blend = 0.0f;
    float mag0 = fps_aim_optics_magnification(&state, &scope);
    TEST_CHECK_TRUE(ctx, mag0 == 1.0f);

    state.blend = 1.0f;
    float mag1 = fps_aim_optics_magnification(&state, &scope);
    TEST_CHECK_TRUE(ctx, mag1 > 3.99f && mag1 < 4.01f);

    state.zoom_stage = 1;
    float mag2 = fps_aim_optics_magnification(&state, &scope);
    TEST_CHECK_TRUE(ctx, mag2 > 7.99f && mag2 < 8.01f);

    TEST_CHECK_TRUE(ctx, fps_aim_optics_magnification(NULL, &scope) == 1.0f);
}

static void test_optics_fov(TestCaseContext *ctx)
{
    float base_fov = 65.0f;
    float fov_1x = fps_aim_optics_effective_fov(base_fov, 1.0f);
    TEST_CHECK_TRUE(ctx, fov_1x > 64.9f && fov_1x < 65.1f);

    float fov_4x = fps_aim_optics_effective_fov(base_fov, 4.0f);
    TEST_CHECK_TRUE(ctx, fov_4x < base_fov);
    TEST_CHECK_TRUE(ctx, fov_4x > 15.0f && fov_4x < 22.0f);

    float fov_8x = fps_aim_optics_effective_fov(base_fov, 8.0f);
    TEST_CHECK_TRUE(ctx, fov_8x < fov_4x);
    TEST_CHECK_TRUE(ctx, fov_8x > 7.0f && fov_8x < 12.0f);

    TEST_CHECK_TRUE(ctx, fps_aim_optics_effective_fov(-1.0f, 1.0f) == -1.0f);
}

static void test_optics_sens(TestCaseContext *ctx)
{
    float scale_1x = fps_aim_optics_look_scale(1.0f, 1.0f);
    TEST_CHECK_TRUE(ctx, scale_1x == 1.0f);

    float scale_4x = fps_aim_optics_look_scale(4.0f, 1.0f);
    TEST_CHECK_TRUE(ctx, scale_4x > 0.24f && scale_4x < 0.26f);

    float scale_8x = fps_aim_optics_look_scale(8.0f, 1.0f);
    TEST_CHECK_TRUE(ctx, scale_8x > 0.12f && scale_8x < 0.13f);
}

static void test_optics_clamp(TestCaseContext *ctx)
{
    TEST_CHECK_TRUE(ctx, fps_aim_optics_clamp_fov(3.0f, 5.0f, 90.0f) == 5.0f);
    TEST_CHECK_TRUE(ctx, fps_aim_optics_clamp_fov(95.0f, 5.0f, 90.0f) == 90.0f);
    TEST_CHECK_TRUE(ctx, fps_aim_optics_clamp_fov(45.0f, 5.0f, 90.0f) == 45.0f);
}

static const TestCaseDesc k_optics_cases[] = {
    {TEST_FPS_AIM_OPTICS_CASE_MAG, test_optics_mag},
    {TEST_FPS_AIM_OPTICS_CASE_FOV, test_optics_fov},
    {TEST_FPS_AIM_OPTICS_CASE_SENS, test_optics_sens},
    {TEST_FPS_AIM_OPTICS_CASE_CLAMP, test_optics_clamp}
};

void test_fps_aim_optics_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_FPS_AIM_OPTICS_SUITE;
    suite.cases = k_optics_cases;
    suite.case_count = sizeof(k_optics_cases) / sizeof(k_optics_cases[0]);
    test_runner_register_suite(runner, &suite);
}
