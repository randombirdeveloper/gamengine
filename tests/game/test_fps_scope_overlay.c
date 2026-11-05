#include "game/test_fps_scope_overlay.h"
#include <math.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_defs.h"
#include "game/fps_scope_overlay.h"
#include "game/test_fps_scope_overlay_defs.h"

static void test_geometry_coverage(TestCaseContext *ctx)
{
    static const uint32_t widths[TEST_SCOPE_RES_COUNT] = {
        TEST_SCOPE_RES_640_W, TEST_SCOPE_RES_720_W, TEST_SCOPE_RES_1080_W,
        TEST_SCOPE_RES_1440_W, TEST_SCOPE_RES_UW_W, TEST_SCOPE_RES_43_W, TEST_SCOPE_RES_ODD_W
    };
    static const uint32_t heights[TEST_SCOPE_RES_COUNT] = {
        TEST_SCOPE_RES_640_H, TEST_SCOPE_RES_720_H, TEST_SCOPE_RES_1080_H,
        TEST_SCOPE_RES_1440_H, TEST_SCOPE_RES_UW_H, TEST_SCOPE_RES_43_H, TEST_SCOPE_RES_ODD_H
    };

    for (size_t index = INDEX_FIRST; index < TEST_SCOPE_RES_COUNT; index += INDEX_STEP) {
        uint32_t w = widths[index];
        uint32_t h = heights[index];
        FpsScopeGeometry geom = {0};
        TEST_CHECK_RESULT(ctx, fps_scope_overlay_calculate(true, TEST_SCOPE_BLEND_FULL, w, h,
            vec2_zero(), FPS_SCOPE_LENS_RATIO_DEFAULT, &geom), ENGINE_RESULT_OK);

        TEST_CHECK_TRUE(ctx, geom.active);
        TEST_CHECK_TRUE(ctx, geom.alpha == FPS_F32_ONE);
        TEST_CHECK_TRUE(ctx, geom.hide_viewmodel);

        FpsScopeRect left = geom.black_rects[FPS_SCOPE_RECT_LEFT];
        FpsScopeRect right = geom.black_rects[FPS_SCOPE_RECT_RIGHT];
        FpsScopeRect top = geom.black_rects[FPS_SCOPE_RECT_TOP];
        FpsScopeRect bottom = geom.black_rects[FPS_SCOPE_RECT_BOTTOM];
        FpsScopeRect lens = geom.lens_rect;

        TEST_CHECK_TRUE(ctx, fabsf(left.width - lens.x) < TEST_SCOPE_TOLERANCE);
        TEST_CHECK_TRUE(ctx, fabsf(top.height - lens.y) < TEST_SCOPE_TOLERANCE);
        TEST_CHECK_TRUE(ctx, fabsf(left.width + lens.width + right.width - (float)w) < TEST_SCOPE_TOLERANCE);
        TEST_CHECK_TRUE(ctx, fabsf(top.height + lens.height + bottom.height - (float)h) < TEST_SCOPE_TOLERANCE);

        TEST_CHECK_TRUE(ctx, fabsf(top.x - lens.x) < TEST_SCOPE_TOLERANCE);
        TEST_CHECK_TRUE(ctx, fabsf(bottom.x - lens.x) < TEST_SCOPE_TOLERANCE);
        TEST_CHECK_TRUE(ctx, fabsf(top.width - lens.width) < TEST_SCOPE_TOLERANCE);
        TEST_CHECK_TRUE(ctx, fabsf(bottom.width - lens.width) < TEST_SCOPE_TOLERANCE);
    }
}

static void test_transitions(TestCaseContext *ctx)
{
    FpsScopeGeometry geom = {0};
    TEST_CHECK_RESULT(ctx, fps_scope_overlay_calculate(true, TEST_SCOPE_BLEND_BELOW,
        TEST_SCOPE_RES_720_W, TEST_SCOPE_RES_720_H, vec2_zero(),
        FPS_SCOPE_LENS_RATIO_DEFAULT, &geom), ENGINE_RESULT_OK);
    TEST_CHECK_FALSE(ctx, geom.active);
    TEST_CHECK_TRUE(ctx, geom.alpha == FLOAT_ZERO);
    TEST_CHECK_FALSE(ctx, geom.hide_viewmodel);

    TEST_CHECK_RESULT(ctx, fps_scope_overlay_calculate(true, FPS_SCOPE_VIEWMODEL_HIDE_BLEND,
        TEST_SCOPE_RES_720_W, TEST_SCOPE_RES_720_H, vec2_zero(),
        FPS_SCOPE_LENS_RATIO_DEFAULT, &geom), ENGINE_RESULT_OK);
    TEST_CHECK_TRUE(ctx, geom.active);
    TEST_CHECK_TRUE(ctx, geom.alpha > FLOAT_ZERO && geom.alpha < FPS_F32_ONE);
    TEST_CHECK_TRUE(ctx, geom.hide_viewmodel);

    TEST_CHECK_RESULT(ctx, fps_scope_overlay_calculate(false, TEST_SCOPE_BLEND_FULL,
        TEST_SCOPE_RES_720_W, TEST_SCOPE_RES_720_H, vec2_zero(),
        FPS_SCOPE_LENS_RATIO_DEFAULT, &geom), ENGINE_RESULT_OK);
    TEST_CHECK_FALSE(ctx, geom.active);
}

static void test_crosshair(TestCaseContext *ctx)
{
    float a_sniper_hip = fps_scope_overlay_crosshair_alpha(FPS_WEAPON_SNIPER, FLOAT_ZERO);
    TEST_CHECK_TRUE(ctx, fabsf(a_sniper_hip - FPS_F32_ONE) < TEST_SCOPE_TOLERANCE);

    float a_sniper_aim = fps_scope_overlay_crosshair_alpha(FPS_WEAPON_SNIPER, FPS_F32_ONE);
    TEST_CHECK_TRUE(ctx, fabsf(a_sniper_aim - FPS_SCOPE_ALPHA_SNIPER) < TEST_SCOPE_TOLERANCE);

    float a_ak_aim = fps_scope_overlay_crosshair_alpha(FPS_WEAPON_AK47, FPS_F32_ONE);
    TEST_CHECK_TRUE(ctx, fabsf(a_ak_aim - FPS_SCOPE_ALPHA_AK47) < TEST_SCOPE_TOLERANCE);

    float a_p90_aim = fps_scope_overlay_crosshair_alpha(FPS_WEAPON_P90, FPS_F32_ONE);
    TEST_CHECK_TRUE(ctx, fabsf(a_p90_aim - FPS_SCOPE_ALPHA_P90) < TEST_SCOPE_TOLERANCE);

    float a_glock_aim = fps_scope_overlay_crosshair_alpha(FPS_WEAPON_GLOCK, FPS_F32_ONE);
    TEST_CHECK_TRUE(ctx, fabsf(a_glock_aim - FPS_SCOPE_ALPHA_GLOCK) < TEST_SCOPE_TOLERANCE);

    float a_knife_aim = fps_scope_overlay_crosshair_alpha(FPS_WEAPON_KNIFE, FPS_F32_ONE);
    TEST_CHECK_TRUE(ctx, fabsf(a_knife_aim - FPS_SCOPE_ALPHA_DEFAULT) < TEST_SCOPE_TOLERANCE);
}

static void test_invalid(TestCaseContext *ctx)
{
    FpsScopeGeometry geom = {0};
    TEST_CHECK_RESULT(ctx, fps_scope_overlay_calculate(true, TEST_SCOPE_BLEND_FULL,
        TEST_SCOPE_RES_720_W, TEST_SCOPE_RES_720_H, vec2_zero(),
        FPS_SCOPE_LENS_RATIO_DEFAULT, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_scope_overlay_calculate(true, TEST_SCOPE_BLEND_FULL,
        U32_ZERO, TEST_SCOPE_RES_720_H, vec2_zero(),
        FPS_SCOPE_LENS_RATIO_DEFAULT, &geom), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_scope_overlay_calculate(true, TEST_SCOPE_BLEND_FULL,
        TEST_SCOPE_RES_720_W, U32_ZERO, vec2_zero(),
        FPS_SCOPE_LENS_RATIO_DEFAULT, &geom), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_scope_overlay_calculate(true, TEST_SCOPE_BLEND_FULL,
        TEST_SCOPE_RES_720_W, TEST_SCOPE_RES_720_H, vec2_zero(),
        FLOAT_ZERO, &geom), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_scope_overlay_build_widgets(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_scope_cases[] = {
    {TEST_FPS_SCOPE_OVERLAY_CASE_GEOM, test_geometry_coverage},
    {TEST_FPS_SCOPE_OVERLAY_CASE_TRANS, test_transitions},
    {TEST_FPS_SCOPE_OVERLAY_CASE_CROSSHAIR, test_crosshair},
    {TEST_FPS_SCOPE_OVERLAY_CASE_INVALID, test_invalid}
};

void test_fps_scope_overlay_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_FPS_SCOPE_OVERLAY_SUITE;
    suite.cases = k_scope_cases;
    suite.case_count = sizeof(k_scope_cases) / sizeof(k_scope_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
