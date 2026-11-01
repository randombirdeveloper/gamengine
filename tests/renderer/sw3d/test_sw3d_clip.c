#include "renderer/sw3d/test_sw3d_clip.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "renderer/sw3d/sw3d_clip.h"
#include "renderer/sw3d/test_sw3d_defs.h"

static void test_clip_all_in(TestCaseContext *ctx)
{
    Vec3 pts[SW3D_VERT_PER_TRI] = {
        {TEST_SW3D_ZERO, TEST_SW3D_NEAR_Z, TEST_SW3D_Z_FRONT},
        {-TEST_SW3D_NEAR_Z, -TEST_SW3D_NEAR_Z, TEST_SW3D_Z_FRONT},
        {TEST_SW3D_NEAR_Z, -TEST_SW3D_NEAR_Z, TEST_SW3D_Z_FRONT}
    };
    Vec3 out_tris[SW3D_MAX_CLIPPED_TRIS][SW3D_VERT_PER_TRI];
    uint32_t count = TEST_SW3D_COUNT_ZERO;
    sw3d_clip_triangle_near_plane(pts, TEST_SW3D_NEAR_Z, out_tris, &count);
    TEST_CHECK_U32_EQ(ctx, count, TEST_SW3D_COUNT_ONE);
    TEST_CHECK_TRUE(ctx, out_tris[SW3D_INDEX_0][SW3D_INDEX_0].z >= TEST_SW3D_NEAR_Z);
    TEST_CHECK_TRUE(ctx, out_tris[SW3D_INDEX_0][SW3D_INDEX_1].z >= TEST_SW3D_NEAR_Z);
    TEST_CHECK_TRUE(ctx, out_tris[SW3D_INDEX_0][SW3D_INDEX_2].z >= TEST_SW3D_NEAR_Z);
}

static void test_clip_all_out(TestCaseContext *ctx)
{
    Vec3 pts[SW3D_VERT_PER_TRI] = {
        {TEST_SW3D_ZERO, TEST_SW3D_NEAR_Z, TEST_SW3D_Z_BEHIND},
        {-TEST_SW3D_NEAR_Z, -TEST_SW3D_NEAR_Z, TEST_SW3D_Z_BEHIND},
        {TEST_SW3D_NEAR_Z, -TEST_SW3D_NEAR_Z, TEST_SW3D_Z_BEHIND}
    };
    Vec3 out_tris[SW3D_MAX_CLIPPED_TRIS][SW3D_VERT_PER_TRI];
    uint32_t count = TEST_SW3D_INIT_COUNT;
    sw3d_clip_triangle_near_plane(pts, TEST_SW3D_NEAR_Z, out_tris, &count);
    TEST_CHECK_U32_EQ(ctx, count, TEST_SW3D_COUNT_ZERO);
}

static void test_clip_one_in(TestCaseContext *ctx)
{
    Vec3 pts[SW3D_VERT_PER_TRI] = {
        {TEST_SW3D_ZERO, TEST_SW3D_BOX_SIZE, TEST_SW3D_Z_FRONT},
        {-TEST_SW3D_BOX_SIZE, -TEST_SW3D_BOX_SIZE, TEST_SW3D_Z_BEHIND},
        {TEST_SW3D_BOX_SIZE, -TEST_SW3D_BOX_SIZE, TEST_SW3D_Z_BEHIND}
    };
    Vec3 out_tris[SW3D_MAX_CLIPPED_TRIS][SW3D_VERT_PER_TRI];
    uint32_t count = TEST_SW3D_COUNT_ZERO;
    sw3d_clip_triangle_near_plane(pts, TEST_SW3D_NEAR_Z, out_tris, &count);
    TEST_CHECK_U32_EQ(ctx, count, TEST_SW3D_COUNT_ONE);
    TEST_CHECK_TRUE(ctx, out_tris[SW3D_INDEX_0][SW3D_INDEX_0].z >= TEST_SW3D_NEAR_Z);
    TEST_CHECK_TRUE(ctx, out_tris[SW3D_INDEX_0][SW3D_INDEX_1].z >= TEST_SW3D_NEAR_Z);
    TEST_CHECK_TRUE(ctx, out_tris[SW3D_INDEX_0][SW3D_INDEX_2].z >= TEST_SW3D_NEAR_Z);
}

static void test_clip_two_in(TestCaseContext *ctx)
{
    Vec3 pts[SW3D_VERT_PER_TRI] = {
        {TEST_SW3D_ZERO, TEST_SW3D_BOX_SIZE, TEST_SW3D_Z_BEHIND},
        {-TEST_SW3D_BOX_SIZE, -TEST_SW3D_BOX_SIZE, TEST_SW3D_Z_FRONT},
        {TEST_SW3D_BOX_SIZE, -TEST_SW3D_BOX_SIZE, TEST_SW3D_Z_FRONT}
    };
    Vec3 out_tris[SW3D_MAX_CLIPPED_TRIS][SW3D_VERT_PER_TRI];
    uint32_t count = TEST_SW3D_COUNT_ZERO;
    sw3d_clip_triangle_near_plane(pts, TEST_SW3D_NEAR_Z, out_tris, &count);
    TEST_CHECK_U32_EQ(ctx, count, TEST_SW3D_COUNT_TWO);
    for (uint32_t i = U32_ZERO; i < count; i += U32_ONE) {
        TEST_CHECK_TRUE(ctx, out_tris[i][SW3D_INDEX_0].z >= TEST_SW3D_NEAR_Z);
        TEST_CHECK_TRUE(ctx, out_tris[i][SW3D_INDEX_1].z >= TEST_SW3D_NEAR_Z);
        TEST_CHECK_TRUE(ctx, out_tris[i][SW3D_INDEX_2].z >= TEST_SW3D_NEAR_Z);
    }
}

static const TestCaseDesc k_cases[] = {
    {TEST_CASE_SW3D_CLIP_ALL_IN, test_clip_all_in},
    {TEST_CASE_SW3D_CLIP_ALL_OUT, test_clip_all_out},
    {TEST_CASE_SW3D_CLIP_ONE_IN, test_clip_one_in},
    {TEST_CASE_SW3D_CLIP_TWO_IN, test_clip_two_in}
};

static const TestSuiteDesc k_suite = {
    TEST_SW3D_CLIP_SUITE_NAME,
    k_cases,
    sizeof(k_cases) / sizeof(k_cases[INDEX_FIRST])
};

void test_sw3d_clip_register_suite(TestRunner *runner)
{
    test_runner_register_suite(runner, &k_suite);
}
