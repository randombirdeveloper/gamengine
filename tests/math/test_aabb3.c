#include "math/test_aabb3.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "math/aabb3.h"
#include "math/vec3.h"
#include "math/mat4.h"
#include "math/scalar_ops.h"
#include "math/test_aabb3_defs.h"

static void test_containment_and_intersect(TestCaseContext *ctx)
{
    Vec3 min = vec3_create(TEST_AABB3_MIN_X, TEST_AABB3_MIN_Y, TEST_AABB3_MIN_Z);
    Vec3 max = vec3_create(TEST_AABB3_MAX_X, TEST_AABB3_MAX_Y, TEST_AABB3_MAX_Z);
    AABB3 box = aabb3_create(min, max);

    Vec3 inside = vec3_create(TEST_AABB3_POINT_INSIDE_X, TEST_AABB3_POINT_INSIDE_Y, TEST_AABB3_POINT_INSIDE_Z);
    Vec3 outside = vec3_create(TEST_AABB3_POINT_OUTSIDE_X, TEST_AABB3_POINT_OUTSIDE_Y, TEST_AABB3_POINT_OUTSIDE_Z);

    TEST_CHECK_TRUE(ctx, aabb3_contains_point(box, inside));
    TEST_CHECK_TRUE(ctx, !aabb3_contains_point(box, outside));

    AABB3 small_box = aabb3_from_center_extents(inside, vec3_create(MATH_ONE_F32, MATH_ONE_F32, MATH_ONE_F32));
    TEST_CHECK_TRUE(ctx, aabb3_contains_aabb(box, small_box));
    TEST_CHECK_TRUE(ctx, aabb3_intersects(box, small_box));

    Vec3 disjoint_min = vec3_create(TEST_AABB3_DISJOINT_OFFSET, TEST_AABB3_DISJOINT_OFFSET, TEST_AABB3_DISJOINT_OFFSET);
    Vec3 disjoint_max = vec3_create(
        TEST_AABB3_DISJOINT_OFFSET + MATH_TWO_F32,
        TEST_AABB3_DISJOINT_OFFSET + MATH_TWO_F32,
        TEST_AABB3_DISJOINT_OFFSET + MATH_TWO_F32);
    AABB3 disjoint_box = aabb3_create(disjoint_min, disjoint_max);

    TEST_CHECK_TRUE(ctx, !aabb3_intersects(box, disjoint_box));
}

static void test_transform_and_merge(TestCaseContext *ctx)
{
    Vec3 min = vec3_create(TEST_AABB3_MIN_X, TEST_AABB3_MIN_Y, TEST_AABB3_MIN_Z);
    Vec3 max = vec3_create(TEST_AABB3_MAX_X, TEST_AABB3_MAX_Y, TEST_AABB3_MAX_Z);
    AABB3 box = aabb3_create(min, max);

    Vec3 trans = vec3_create(TEST_AABB3_TRANSLATE_X, MATH_ZERO_F32, MATH_ZERO_F32);
    Mat4 m = mat4_from_translation(trans);
    AABB3 moved = aabb3_transform(box, m);

    Vec3 expected_center = vec3_create(TEST_AABB3_TRANSLATE_X, MATH_ZERO_F32, MATH_ZERO_F32);
    Vec3 center = aabb3_center(moved);
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(center.x, expected_center.x, TEST_AABB3_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(center.y, expected_center.y, TEST_AABB3_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(center.z, expected_center.z, TEST_AABB3_TOLERANCE));

    AABB3 merged = aabb3_merge(box, moved);
    TEST_CHECK_TRUE(ctx, aabb3_contains_aabb(merged, box));
    TEST_CHECK_TRUE(ctx, aabb3_contains_aabb(merged, moved));
}

static const TestCaseDesc k_aabb3_cases[] = {
    {TEST_CASE_AABB3_CONTAINMENT_INTERSECT, test_containment_and_intersect},
    {TEST_CASE_AABB3_TRANSFORM_MERGE, test_transform_and_merge}};

void test_aabb3_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_AABB3_SUITE_NAME;
    suite.cases = k_aabb3_cases;
    suite.case_count = sizeof(k_aabb3_cases) / sizeof(k_aabb3_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
