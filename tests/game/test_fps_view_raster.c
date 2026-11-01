#include "game/test_fps_view_raster.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_view_raster.h"
#include "game/test_fps_view_raster_defs.h"

static void test_fps_view_raster_ops_case(TestCaseContext *ctx)
{
    uint32_t pixels[TEST_RASTER_TEST_PIXELS] = {0};
    float depth[TEST_RASTER_TEST_PIXELS] = {0};
    fps_view_raster_clear(pixels, depth, TEST_RASTER_TEST_DIM, TEST_RASTER_TEST_DIM, FPS_VIEW_F32_ZERO);
    TEST_CHECK_TRUE(ctx, pixels[INDEX_FIRST] != U32_ZERO);

    FpsViewCamera cam = {0};
    cam.position = vec3_zero();
    cam.width = TEST_RASTER_TEST_DIM;
    cam.height = TEST_RASTER_TEST_DIM;
    cam.focal_length = TEST_RASTER_FOCAL;
    cam.aspect_ratio = FPS_VIEW_F32_ONE;
    cam.fov_degrees = TEST_RASTER_FOV;

    Vec3 p = {FPS_VIEW_F32_ZERO, FPS_VIEW_F32_ZERO, TEST_RASTER_P_Z};
    FpsViewProjVertex v = fps_view_raster_project(&cam, p);
    TEST_CHECK_TRUE(ctx, v.valid);

    Vec3 box_c = {FPS_VIEW_F32_ZERO, FPS_VIEW_F32_ZERO, TEST_RASTER_P_Z};
    Vec3 box_s = {FPS_VIEW_F32_ONE, FPS_VIEW_F32_ONE, FPS_VIEW_F32_ONE};
    fps_view_raster_draw_box(pixels, depth, &cam, box_c, box_s, TEST_RASTER_SAMPLE_COLOR);
    fps_view_raster_draw_shadow(pixels, depth, &cam, box_c, FPS_VIEW_F32_ONE, FPS_VIEW_F32_ONE);
}

static void test_fps_view_raster_null_guards_case(TestCaseContext *ctx)
{
    fps_view_raster_clear(NULL, NULL, U32_ZERO, U32_ZERO, FPS_VIEW_F32_ZERO);
    FpsViewProjVertex v = fps_view_raster_project(NULL, vec3_zero());
    TEST_CHECK_FALSE(ctx, v.valid);
    fps_view_raster_draw_quad_depth(NULL, NULL, U32_ZERO, U32_ZERO, NULL, NULL, NULL, NULL, U32_ZERO, FPS_VIEW_F32_ZERO);
    fps_view_raster_draw_box(NULL, NULL, NULL, vec3_zero(), vec3_zero(), U32_ZERO);
    fps_view_raster_draw_shadow(NULL, NULL, NULL, vec3_zero(), FPS_VIEW_F32_ZERO, FPS_VIEW_F32_ZERO);
}

static const TestCaseDesc k_fps_view_raster_cases[] = {
    {TEST_CASE_RASTER_OPS, test_fps_view_raster_ops_case},
    {TEST_CASE_RASTER_GUARDS, test_fps_view_raster_null_guards_case}
};

static const TestSuiteDesc k_fps_view_raster_suite = {
    TEST_FPS_VIEW_RASTER_SUITE_NAME,
    k_fps_view_raster_cases,
    sizeof(k_fps_view_raster_cases) / sizeof(k_fps_view_raster_cases[INDEX_FIRST])
};

void test_fps_view_raster_register_suite(TestRunner *runner)
{
    test_runner_register_suite(runner, &k_fps_view_raster_suite);
}