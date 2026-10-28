#include "math/test_frustum.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "math/frustum.h"
#include "math/mat4.h"
#include "math/vec3.h"
#include "math/aabb3.h"
#include "math/test_frustum_defs.h"

static void test_frustum_point_and_sphere(TestCaseContext *ctx)
{
    Mat4 proj = mat4_ortho_rh_zo(
        -TEST_FRUSTUM_ORTHO_EXTENT,
        TEST_FRUSTUM_ORTHO_EXTENT,
        -TEST_FRUSTUM_ORTHO_EXTENT,
        TEST_FRUSTUM_ORTHO_EXTENT,
        TEST_FRUSTUM_NEAR,
        TEST_FRUSTUM_FAR);

    Frustum frustum = frustum_from_view_proj(proj);

    Vec3 inside = vec3_create(MATH_ZERO_F32, MATH_ZERO_F32, TEST_FRUSTUM_INSIDE_Z);
    Vec3 outside = vec3_create(MATH_ZERO_F32, MATH_ZERO_F32, TEST_FRUSTUM_OUTSIDE_Z);

    TEST_CHECK_TRUE(ctx, frustum_contains_point(&frustum, inside));
    TEST_CHECK_TRUE(ctx, !frustum_contains_point(&frustum, outside));

    TEST_CHECK_TRUE(ctx, frustum_contains_sphere(&frustum, inside, TEST_FRUSTUM_SPHERE_RADIUS));
    TEST_CHECK_TRUE(ctx, !frustum_contains_sphere(&frustum, outside, TEST_FRUSTUM_SPHERE_RADIUS));
    TEST_CHECK_TRUE(ctx, !frustum_contains_point(NULL, inside));
}

static void test_frustum_aabb(TestCaseContext *ctx)
{
    Mat4 proj = mat4_ortho_rh_zo(
        -TEST_FRUSTUM_ORTHO_EXTENT,
        TEST_FRUSTUM_ORTHO_EXTENT,
        -TEST_FRUSTUM_ORTHO_EXTENT,
        TEST_FRUSTUM_ORTHO_EXTENT,
        TEST_FRUSTUM_NEAR,
        TEST_FRUSTUM_FAR);

    Frustum frustum = frustum_from_view_proj(proj);

    Vec3 inside_center = vec3_create(MATH_ZERO_F32, MATH_ZERO_F32, TEST_FRUSTUM_INSIDE_Z);
    AABB3 inside_box = aabb3_from_center_extents(inside_center, vec3_create(MATH_ONE_F32, MATH_ONE_F32, MATH_ONE_F32));
    TEST_CHECK_TRUE(ctx, frustum_contains_aabb(&frustum, inside_box));

    Vec3 outside_center = vec3_create(MATH_ZERO_F32, MATH_ZERO_F32, TEST_FRUSTUM_OUTSIDE_Z);
    AABB3 outside_box = aabb3_from_center_extents(outside_center, vec3_create(MATH_ONE_F32, MATH_ONE_F32, MATH_ONE_F32));
    TEST_CHECK_TRUE(ctx, !frustum_contains_aabb(&frustum, outside_box));
    TEST_CHECK_TRUE(ctx, !frustum_contains_aabb(NULL, inside_box));
}

static const TestCaseDesc k_frustum_cases[] = {
    {TEST_CASE_FRUSTUM_POINT_SPHERE, test_frustum_point_and_sphere},
    {TEST_CASE_FRUSTUM_AABB, test_frustum_aabb}};

void test_frustum_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_FRUSTUM_SUITE_NAME;
    suite.cases = k_frustum_cases;
    suite.case_count = sizeof(k_frustum_cases) / sizeof(k_frustum_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
