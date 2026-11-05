#include "game/test_fps_viewmodel_ads.h"
#include <math.h>
#include "game/fps_viewmodel_ads.h"
#include "core/core_defs.h"
#include "game/fps_defs.h"
#include "framework/test_assertions.h"
#include "game/test_fps_viewmodel_ads_defs.h"

static void test_ads_zero_blend(TestCaseContext *ctx)
{
    Vec3 base = vec3_create(TEST_ADS_BASE_X, TEST_ADS_BASE_Y, TEST_ADS_BASE_Z);
    Vec3 sight = vec3_create(FLOAT_ZERO, TEST_ADS_SIGHT_Y, FLOAT_ZERO);
    Vec3 out = vec3_zero();
    TEST_CHECK_RESULT(ctx, fps_viewmodel_ads_offset(FPS_WEAPON_AK47, FLOAT_ZERO, false, base, sight, TEST_ADS_SCALE, &out), ENGINE_RESULT_OK);
    TEST_CHECK_TRUE(ctx, fabsf(out.x - base.x) < TEST_ADS_TOLERANCE);
    TEST_CHECK_TRUE(ctx, fabsf(out.y - base.y) < TEST_ADS_TOLERANCE);
    TEST_CHECK_TRUE(ctx, fabsf(out.z - base.z) < TEST_ADS_TOLERANCE);
}

static void test_ads_full_blend_iron(TestCaseContext *ctx)
{
    Vec3 base = vec3_create(TEST_ADS_BASE_X, TEST_ADS_BASE_Y, TEST_ADS_BASE_Z);
    Vec3 sight = vec3_create(FLOAT_ZERO, TEST_ADS_SIGHT_Y, FLOAT_ZERO);
    Vec3 out = vec3_zero();
    TEST_CHECK_RESULT(ctx, fps_viewmodel_ads_offset(FPS_WEAPON_AK47, FPS_F32_ONE, false, base, sight, TEST_ADS_SCALE, &out), ENGINE_RESULT_OK);
    TEST_CHECK_TRUE(ctx, fabsf(out.x) < TEST_ADS_TOLERANCE);
    float expected_y = -TEST_ADS_SIGHT_Y * TEST_ADS_SCALE;
    TEST_CHECK_TRUE(ctx, fabsf(out.y - expected_y) < TEST_ADS_TOLERANCE);
    TEST_CHECK_TRUE(ctx, fabsf(out.z - base.z) < TEST_ADS_TOLERANCE);
}

static void test_ads_overlay_lower(TestCaseContext *ctx)
{
    Vec3 base = vec3_create(TEST_ADS_BASE_X, TEST_ADS_BASE_Y, TEST_ADS_BASE_Z);
    Vec3 sight = vec3_create(FLOAT_ZERO, TEST_ADS_SIGHT_Y, FLOAT_ZERO);
    Vec3 out = vec3_zero();
    TEST_CHECK_RESULT(ctx, fps_viewmodel_ads_offset(FPS_WEAPON_SNIPER, FPS_F32_ONE, true, base, sight, TEST_ADS_SCALE, &out), ENGINE_RESULT_OK);
    TEST_CHECK_TRUE(ctx, out.y < base.y);
}

static void test_ads_invalid(TestCaseContext *ctx)
{
    Vec3 base = vec3_create(TEST_ADS_BASE_X, TEST_ADS_BASE_Y, TEST_ADS_BASE_Z);
    Vec3 sight = vec3_create(FLOAT_ZERO, TEST_ADS_SIGHT_Y, FLOAT_ZERO);
    Vec3 out = vec3_zero();
    TEST_CHECK_RESULT(ctx, fps_viewmodel_ads_offset(FPS_WEAPON_COUNT, FPS_F32_ONE, false, base, sight, TEST_ADS_SCALE, &out), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_viewmodel_ads_offset(FPS_WEAPON_AK47, FPS_F32_ONE, false, base, sight, -FPS_F32_ONE, &out), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_viewmodel_ads_offset(FPS_WEAPON_AK47, FPS_F32_ONE, false, base, sight, TEST_ADS_SCALE, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_ads_cases[] = {
    {TEST_FPS_VIEWMODEL_ADS_CASE_ZERO, test_ads_zero_blend},
    {TEST_FPS_VIEWMODEL_ADS_CASE_FULL, test_ads_full_blend_iron},
    {TEST_FPS_VIEWMODEL_ADS_CASE_OVERLAY, test_ads_overlay_lower},
    {TEST_FPS_VIEWMODEL_ADS_CASE_INVALID, test_ads_invalid}
};

void test_fps_viewmodel_ads_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_FPS_VIEWMODEL_ADS_SUITE;
    suite.cases = k_ads_cases;
    suite.case_count = sizeof(k_ads_cases) / sizeof(k_ads_cases[0]);
    test_runner_register_suite(runner, &suite);
}
