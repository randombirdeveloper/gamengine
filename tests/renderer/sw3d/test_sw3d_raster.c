#include "renderer/sw3d/test_sw3d_raster.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "renderer/sw3d/sw3d_defs.h"
#include "renderer/sw3d/sw3d_raster.h"
#include "renderer/sw3d/test_sw3d_defs.h"

static void test_raster_triangle(TestCaseContext *ctx)
{
    Sw3dTarget tgt = {0};
    TEST_CHECK_OK(ctx, sw3d_target_alloc(ctx->allocator, TEST_SW3D_WIDTH, TEST_SW3D_HEIGHT, &tgt));
    sw3d_target_clear(&tgt, (float)TEST_SW3D_HEIGHT * TEST_SW3D_HALF, U32_ZERO, U32_ZERO, U32_ZERO);

    Sw3dVertex v0 = {{TEST_SW3D_ZERO, TEST_SW3D_ZERO, TEST_SW3D_BOX_SIZE}, TEST_SW3D_HALF, 32.0f, 10.0f};
    Sw3dVertex v1 = {{TEST_SW3D_ZERO, TEST_SW3D_ZERO, TEST_SW3D_BOX_SIZE}, TEST_SW3D_HALF, 50.0f, 40.0f};
    Sw3dVertex v2 = {{TEST_SW3D_ZERO, TEST_SW3D_ZERO, TEST_SW3D_BOX_SIZE}, TEST_SW3D_HALF, 14.0f, 40.0f};

    sw3d_raster_draw_triangle(&tgt, &v0, &v1, &v2, TEST_SW3D_COLOR_RED);

    uint32_t *px = sw3d_target_get_pixels(&tgt);
    float *db = sw3d_target_get_depth_buffer(&tgt);
    uint32_t center_idx = TEST_SW3D_CENTER_Y * TEST_SW3D_WIDTH + TEST_SW3D_CENTER_X;
    TEST_CHECK_U32_EQ(ctx, px[center_idx], TEST_SW3D_COLOR_RED);
    TEST_CHECK_TRUE(ctx, db[center_idx] > TEST_SW3D_DEPTH_MIN_THRESH);

    Sw3dVertex far0 = {{TEST_SW3D_ZERO, TEST_SW3D_ZERO, TEST_SW3D_Z_FRONT}, 0.1f, 32.0f, 10.0f};
    Sw3dVertex far1 = {{TEST_SW3D_ZERO, TEST_SW3D_ZERO, TEST_SW3D_Z_FRONT}, 0.1f, 50.0f, 40.0f};
    Sw3dVertex far2 = {{TEST_SW3D_ZERO, TEST_SW3D_ZERO, TEST_SW3D_Z_FRONT}, 0.1f, 14.0f, 40.0f};
    sw3d_raster_draw_triangle(&tgt, &far0, &far1, &far2, TEST_SW3D_COLOR_BLUE);

    TEST_CHECK_U32_EQ(ctx, px[center_idx], TEST_SW3D_COLOR_RED);

    TEST_CHECK_OK(ctx, sw3d_target_free(ctx->allocator, &tgt));
}

static void test_raster_box_and_shadow(TestCaseContext *ctx)
{
    Sw3dTarget tgt = {0};
    TEST_CHECK_OK(ctx, sw3d_target_alloc(ctx->allocator, TEST_SW3D_WIDTH, TEST_SW3D_HEIGHT, &tgt));
    sw3d_target_clear(&tgt, (float)TEST_SW3D_HEIGHT * TEST_SW3D_HALF, U32_ZERO, U32_ZERO, U32_ZERO);

    Sw3dCamera cam;
    sw3d_camera_init(&cam, vec3_create(TEST_SW3D_ZERO, TEST_SW3D_CAM_Y, TEST_SW3D_CAM_Z), TEST_SW3D_ZERO, TEST_SW3D_ZERO, TEST_SW3D_FOV, TEST_SW3D_WIDTH, TEST_SW3D_HEIGHT);

    Vec3 box_center = vec3_create(TEST_SW3D_ZERO, TEST_SW3D_BOX_Y, TEST_SW3D_ZERO);
    Vec3 box_size = vec3_create(TEST_SW3D_BOX_SIZE, TEST_SW3D_BOX_SIZE, TEST_SW3D_BOX_SIZE);
    Vec3 light = vec3_normalize(vec3_create(TEST_SW3D_LIGHT_X, TEST_SW3D_LIGHT_Y, TEST_SW3D_LIGHT_Z));

    sw3d_raster_draw_box_3d(&tgt, &cam, box_center, box_size, TEST_SW3D_COLOR_GREEN, light);
    sw3d_raster_draw_shadow_3d(&tgt, &cam, box_center, TEST_SW3D_SHADOW_RAD, TEST_SW3D_SHADOW_RAD);

    uint32_t *px = sw3d_target_get_pixels(&tgt);
    bool has_drawn = false;
    for (uint32_t i = U32_ZERO; i < TEST_SW3D_WIDTH * TEST_SW3D_HEIGHT; i += U32_ONE) {
        if (px[i] != U32_ZERO) {
            has_drawn = true;
            break;
        }
    }
    TEST_CHECK_TRUE(ctx, has_drawn);

    TEST_CHECK_OK(ctx, sw3d_target_free(ctx->allocator, &tgt));
}

static const TestCaseDesc k_cases[] = {
    {TEST_CASE_SW3D_RASTER_TRIANGLE, test_raster_triangle},
    {TEST_CASE_SW3D_RASTER_BOX, test_raster_box_and_shadow}
};

static const TestSuiteDesc k_suite = {
    TEST_SW3D_RASTER_SUITE_NAME,
    k_cases,
    sizeof(k_cases) / sizeof(k_cases[INDEX_FIRST])
};

void test_sw3d_raster_register_suite(TestRunner *runner)
{
    test_runner_register_suite(runner, &k_suite);
}
