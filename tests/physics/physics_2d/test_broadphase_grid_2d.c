#include "physics/physics_2d/test_broadphase_grid_2d.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "physics/physics_2d/broadphase_grid_2d.h"
#include "physics/physics_2d/test_broadphase_grid_2d_defs.h"

static void test_broadphase_init_and_clear(TestCaseContext *ctx)
{
    BroadphaseGrid2D grid;
    TEST_CHECK_RESULT(ctx, broadphase_grid_2d_init(NULL, TEST_BP_CELL_SIZE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, broadphase_grid_2d_init(&grid, -PHYSICS_2D_FLOAT_ONE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, broadphase_grid_2d_init(&grid, TEST_BP_CELL_SIZE));
    TEST_CHECK_U32_EQ(ctx, grid.proxy_count, PHYSICS_2D_U32_ZERO);
    TEST_CHECK_U32_EQ(ctx, grid.pair_count, PHYSICS_2D_U32_ZERO);

    AABB3 box = aabb3_create(
        vec3_create(-PHYSICS_2D_FLOAT_ONE, -PHYSICS_2D_FLOAT_ONE, PHYSICS_2D_FLOAT_ZERO),
        vec3_create(PHYSICS_2D_FLOAT_ONE, PHYSICS_2D_FLOAT_ONE, PHYSICS_2D_FLOAT_ZERO));

    TEST_CHECK_OK(ctx, broadphase_grid_2d_insert(&grid, TEST_BP_BODY_0, ENTITY_ID_INVALID, box, TEST_BP_LAYER_DEFAULT, false, true));
    TEST_CHECK_U32_EQ(ctx, grid.proxy_count, PHYSICS_2D_U32_ONE);

    TEST_CHECK_OK(ctx, broadphase_grid_2d_clear(&grid));
    TEST_CHECK_U32_EQ(ctx, grid.proxy_count, PHYSICS_2D_U32_ZERO);
}

static void test_broadphase_pair_generation(TestCaseContext *ctx)
{
    BroadphaseGrid2D grid;
    TEST_CHECK_OK(ctx, broadphase_grid_2d_init(&grid, TEST_BP_CELL_SIZE));

    AABB3 box_a = aabb3_create(
        vec3_create(-PHYSICS_2D_FLOAT_ONE, -PHYSICS_2D_FLOAT_ONE, PHYSICS_2D_FLOAT_ZERO),
        vec3_create(PHYSICS_2D_FLOAT_ONE, PHYSICS_2D_FLOAT_ONE, PHYSICS_2D_FLOAT_ZERO));

    AABB3 box_b = aabb3_create(
        vec3_create(PHYSICS_2D_FLOAT_HALF, -PHYSICS_2D_FLOAT_ONE, PHYSICS_2D_FLOAT_ZERO),
        vec3_create(PHYSICS_2D_FLOAT_TWO, PHYSICS_2D_FLOAT_ONE, PHYSICS_2D_FLOAT_ZERO));

    AABB3 box_c = aabb3_create(
        vec3_create(TEST_BP_FAR_MIN, TEST_BP_FAR_MIN, PHYSICS_2D_FLOAT_ZERO),
        vec3_create(TEST_BP_FAR_MAX, TEST_BP_FAR_MAX, PHYSICS_2D_FLOAT_ZERO));

    TEST_CHECK_OK(ctx, broadphase_grid_2d_insert(&grid, TEST_BP_BODY_0, ENTITY_ID_INVALID, box_a, TEST_BP_LAYER_DEFAULT, false, true));
    TEST_CHECK_OK(ctx, broadphase_grid_2d_insert(&grid, TEST_BP_BODY_1, ENTITY_ID_INVALID, box_b, TEST_BP_LAYER_DEFAULT, false, true));
    TEST_CHECK_OK(ctx, broadphase_grid_2d_insert(&grid, TEST_BP_BODY_2, ENTITY_ID_INVALID, box_c, TEST_BP_LAYER_DEFAULT, false, true));

    TEST_CHECK_OK(ctx, broadphase_grid_2d_find_pairs(&grid, NULL));

    const BroadphasePair2D *pairs = NULL;
    uint32_t count = PHYSICS_2D_U32_ZERO;
    TEST_CHECK_OK(ctx, broadphase_grid_2d_get_pairs(&grid, &pairs, &count));
    TEST_CHECK_U32_EQ(ctx, count, PHYSICS_2D_U32_ONE);
    TEST_CHECK_U32_EQ(ctx, pairs[PHYSICS_2D_IDX_ZERO].body_a, TEST_BP_BODY_0);
    TEST_CHECK_U32_EQ(ctx, pairs[PHYSICS_2D_IDX_ZERO].body_b, TEST_BP_BODY_1);
}

static const TestCaseDesc BROADPHASE_CASES[] = {
    { TEST_BROADPHASE_CASE_INIT, test_broadphase_init_and_clear },
    { TEST_BROADPHASE_CASE_PAIRS, test_broadphase_pair_generation }
};

void test_broadphase_grid_2d_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_BROADPHASE_SUITE,
        .cases = BROADPHASE_CASES,
        .case_count = sizeof(BROADPHASE_CASES) / sizeof(BROADPHASE_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
