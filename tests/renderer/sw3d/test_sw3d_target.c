#include "renderer/sw3d/test_sw3d_target.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "renderer/sw3d/sw3d_defs.h"
#include "renderer/sw3d/sw3d_target.h"
#include "renderer/sw3d/test_sw3d_defs.h"

static void test_target_lifecycle(TestCaseContext *ctx)
{
    Sw3dTarget tgt = {0};
    TEST_CHECK_RESULT(ctx, sw3d_target_alloc(NULL, TEST_SW3D_WIDTH, TEST_SW3D_HEIGHT, &tgt), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sw3d_target_alloc(ctx->allocator, U32_ZERO, TEST_SW3D_HEIGHT, &tgt), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sw3d_target_alloc(ctx->allocator, TEST_SW3D_WIDTH, TEST_SW3D_HEIGHT, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, sw3d_target_alloc(ctx->allocator, TEST_SW3D_WIDTH, TEST_SW3D_HEIGHT, &tgt));
    TEST_CHECK_U32_EQ(ctx, sw3d_target_get_width(&tgt), TEST_SW3D_WIDTH);
    TEST_CHECK_U32_EQ(ctx, sw3d_target_get_height(&tgt), TEST_SW3D_HEIGHT);
    TEST_CHECK_NOT_NULL(ctx, sw3d_target_get_pixels(&tgt));
    TEST_CHECK_NOT_NULL(ctx, sw3d_target_get_depth_buffer(&tgt));

    TEST_CHECK_OK(ctx, sw3d_target_free(ctx->allocator, &tgt));
    TEST_CHECK_RESULT(ctx, sw3d_target_free(NULL, &tgt), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_target_clear_and_blit(TestCaseContext *ctx)
{
    Sw3dTarget tgt = {0};
    TEST_CHECK_OK(ctx, sw3d_target_alloc(ctx->allocator, TEST_SW3D_WIDTH, TEST_SW3D_HEIGHT, &tgt));

    float horizon = (float)TEST_SW3D_HEIGHT * TEST_SW3D_HALF;
    sw3d_target_clear(&tgt, horizon, TEST_SW3D_COLOR_RED, TEST_SW3D_COLOR_BLUE, TEST_SW3D_COLOR_GREEN);

    uint32_t *px = sw3d_target_get_pixels(&tgt);
    float *db = sw3d_target_get_depth_buffer(&tgt);
    TEST_CHECK_NOT_NULL(ctx, px);
    TEST_CHECK_NOT_NULL(ctx, db);

    TEST_CHECK_TRUE(ctx, db[INDEX_FIRST] == TEST_SW3D_ZERO);
    TEST_CHECK_TRUE(ctx, db[TEST_SW3D_WIDTH * TEST_SW3D_HEIGHT - TEST_SW3D_COUNT_ONE] == TEST_SW3D_ZERO);
    TEST_CHECK_U32_EQ(ctx, px[TEST_SW3D_WIDTH * (TEST_SW3D_HEIGHT - TEST_SW3D_COUNT_ONE)], TEST_SW3D_COLOR_GREEN);

    uint32_t dst_pixels[BYTE_BIT_COUNT] = {0};
    sw3d_target_blit_scaled(&tgt, dst_pixels, TEST_SW3D_BLIT_DIM, TEST_SW3D_BLIT_DIM);
    TEST_CHECK_TRUE(ctx, dst_pixels[INDEX_FIRST] != U32_ZERO);

    TEST_CHECK_OK(ctx, sw3d_target_free(ctx->allocator, &tgt));
}

static const TestCaseDesc k_cases[] = {
    {TEST_CASE_SW3D_TARGET_LIFECYCLE, test_target_lifecycle},
    {TEST_CASE_SW3D_TARGET_CLEAR, test_target_clear_and_blit}
};

static const TestSuiteDesc k_suite = {
    TEST_SW3D_TARGET_SUITE_NAME,
    k_cases,
    sizeof(k_cases) / sizeof(k_cases[INDEX_FIRST])
};

void test_sw3d_target_register_suite(TestRunner *runner)
{
    test_runner_register_suite(runner, &k_suite);
}
