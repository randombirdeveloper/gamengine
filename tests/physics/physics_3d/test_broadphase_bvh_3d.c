#include "physics/physics_3d/test_broadphase_bvh_3d.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "physics/physics_3d/broadphase_bvh_3d.h"
#include "physics/physics_3d/test_broadphase_bvh_3d_defs.h"

static void test_bvh_3d_insert_and_pairs(TestCaseContext *ctx)
{
    BroadphaseBvh3D bvh = {0};
    TEST_CHECK_OK(ctx, broadphase_bvh_3d_init(&bvh));

    AABB3 box0 = aabb3_create(
        vec3_create(TEST_BOX0_MIN, TEST_BOX0_MIN, TEST_BOX0_MIN),
        vec3_create(TEST_BOX0_MAX, TEST_BOX0_MAX, TEST_BOX0_MAX));

    AABB3 box1 = aabb3_create(
        vec3_create(TEST_BOX1_MIN, TEST_BOX1_MIN, TEST_BOX1_MIN),
        vec3_create(TEST_BOX1_MAX, TEST_BOX1_MAX, TEST_BOX1_MAX));

    AABB3 box2 = aabb3_create(
        vec3_create(TEST_BOX2_MIN, TEST_BOX2_MIN, TEST_BOX2_MIN),
        vec3_create(TEST_BOX2_MAX, TEST_BOX2_MAX, TEST_BOX2_MAX));

    TEST_CHECK_OK(ctx, broadphase_bvh_3d_insert(&bvh, TEST_COL_IDX_ZERO, box0));
    TEST_CHECK_OK(ctx, broadphase_bvh_3d_insert(&bvh, TEST_COL_IDX_ONE, box1));
    TEST_CHECK_OK(ctx, broadphase_bvh_3d_insert(&bvh, TEST_COL_IDX_TWO, box2));

    CollisionPair3D pairs[TEST_BVH_MAX_PAIRS];
    uint32_t pair_count = PHYSICS_3D_U32_ZERO;
    TEST_CHECK_OK(ctx, broadphase_bvh_3d_generate_pairs(&bvh, pairs, TEST_BVH_MAX_PAIRS, &pair_count));
    TEST_CHECK_U32_EQ(ctx, pair_count, PHYSICS_3D_U32_ONE);
    TEST_CHECK_U32_EQ(ctx, pairs[PHYSICS_3D_U32_ZERO].collider_a, TEST_COL_IDX_ZERO);
    TEST_CHECK_U32_EQ(ctx, pairs[PHYSICS_3D_U32_ZERO].collider_b, TEST_COL_IDX_ONE);

    TEST_CHECK_OK(ctx, broadphase_bvh_3d_clear(&bvh));
    TEST_CHECK_U32_EQ(ctx, bvh.node_count, PHYSICS_3D_U32_ZERO);
}

static void test_bvh_3d_query_ray_and_guards(TestCaseContext *ctx)
{
    BroadphaseBvh3D bvh = {0};
    TEST_CHECK_OK(ctx, broadphase_bvh_3d_init(&bvh));

    AABB3 box0 = aabb3_create(
        vec3_create(TEST_BOX0_MIN, TEST_BOX0_MIN, TEST_BOX0_MIN),
        vec3_create(TEST_BOX0_MAX, TEST_BOX0_MAX, TEST_BOX0_MAX));

    AABB3 box2 = aabb3_create(
        vec3_create(TEST_BOX2_MIN, TEST_BOX2_MIN, TEST_BOX2_MIN),
        vec3_create(TEST_BOX2_MAX, TEST_BOX2_MAX, TEST_BOX2_MAX));

    TEST_CHECK_OK(ctx, broadphase_bvh_3d_insert(&bvh, TEST_COL_IDX_ZERO, box0));
    TEST_CHECK_OK(ctx, broadphase_bvh_3d_insert(&bvh, TEST_COL_IDX_TWO, box2));

    Ray3 ray = ray3_create(vec3_create(1.0f, -5.0f, 1.0f), vec3_create(0.0f, 1.0f, 0.0f));
    uint32_t hits[TEST_BVH_MAX_HITS];
    uint32_t hit_count = PHYSICS_3D_U32_ZERO;

    TEST_CHECK_OK(ctx, broadphase_bvh_3d_query_ray(&bvh, ray, hits, TEST_BVH_MAX_HITS, &hit_count));
    TEST_CHECK_U32_EQ(ctx, hit_count, PHYSICS_3D_U32_ONE);
    TEST_CHECK_U32_EQ(ctx, hits[PHYSICS_3D_U32_ZERO], TEST_COL_IDX_ZERO);

    CollisionPair3D pairs[TEST_BVH_MAX_PAIRS];
    uint32_t pair_count = PHYSICS_3D_U32_ZERO;
    TEST_CHECK_RESULT(ctx, broadphase_bvh_3d_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, broadphase_bvh_3d_clear(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, broadphase_bvh_3d_insert(NULL, TEST_COL_IDX_ZERO, box0), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, broadphase_bvh_3d_generate_pairs(NULL, pairs, TEST_BVH_MAX_PAIRS, &pair_count), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, broadphase_bvh_3d_query_ray(NULL, ray, hits, TEST_BVH_MAX_HITS, &hit_count), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc BVH_3D_CASES[] = {
    { TEST_BVH_3D_CASE_PAIRS, test_bvh_3d_insert_and_pairs },
    { TEST_BVH_3D_CASE_RAY, test_bvh_3d_query_ray_and_guards }
};

void test_broadphase_bvh_3d_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_BVH_3D_SUITE_NAME;
    suite.cases = BVH_3D_CASES;
    suite.case_count = sizeof(BVH_3D_CASES) / sizeof(BVH_3D_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
