#include "physics/common/test_raycast_hit.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "math/math_defs.h"
#include "physics/common/raycast_hit.h"
#include "physics/common/test_raycast_hit_defs.h"

static void test_raycast_hit_lifecycle_and_sorting(TestCaseContext *ctx)
{
    PhysicsRayHit3D hit = {0};
    TEST_CHECK_OK(ctx, physics_ray_hit_init(&hit));
    TEST_CHECK_FALSE(ctx, physics_ray_hit_is_valid(&hit));

    EntityId e1 = { 1U, 1U };
    Vec3 pt = vec3_create(1.0f, 2.0f, 3.0f);
    Vec3 norm = vec3_create(0.0f, 1.0f, 0.0f);
    TEST_CHECK_OK(ctx, physics_ray_hit_create(e1, pt, norm, TEST_RH_DIST_1, 0.5f, 0U, false, &hit));
    TEST_CHECK_TRUE(ctx, physics_ray_hit_is_valid(&hit));
    TEST_CHECK_FLOAT_NEAR(ctx, hit.distance, TEST_RH_DIST_1, MATH_EPSILON_F32);

    EntityId e_inv = ENTITY_ID_INVALID;
    TEST_CHECK_RESULT(ctx, physics_ray_hit_create(e_inv, pt, norm, 1.0f, 0.1f, 0U, false, &hit), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    PhysicsRayHit3D hits[3];
    EntityId e2 = { 2U, 1U };
    EntityId e3 = { 3U, 1U };
    TEST_CHECK_OK(ctx, physics_ray_hit_create(e1, pt, norm, TEST_RH_DIST_1, 0.5f, 0U, false, &hits[0]));
    TEST_CHECK_OK(ctx, physics_ray_hit_create(e2, pt, norm, TEST_RH_DIST_2, 0.25f, 0U, false, &hits[1]));
    TEST_CHECK_OK(ctx, physics_ray_hit_create(e3, pt, norm, TEST_RH_DIST_3, 1.0f, 0U, false, &hits[2]));

    TEST_CHECK_OK(ctx, physics_ray_hit_sort_by_distance(hits, 3U));
    TEST_CHECK_FLOAT_NEAR(ctx, hits[0].distance, TEST_RH_DIST_2, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, hits[1].distance, TEST_RH_DIST_1, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, hits[2].distance, TEST_RH_DIST_3, MATH_EPSILON_F32);
}

static const TestCaseDesc RAYCAST_HIT_CASES[] = {
    { TEST_RH_CASE_LIFECYCLE, test_raycast_hit_lifecycle_and_sorting }
};

void test_raycast_hit_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_RAYCAST_HIT_SUITE,
        .cases = RAYCAST_HIT_CASES,
        .case_count = sizeof(RAYCAST_HIT_CASES) / sizeof(RAYCAST_HIT_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
