#include "math/test_vec3.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "math/vec3.h"
#include "math/scalar_ops.h"
#include "math/test_vec3_defs.h"

static void test_cross_product_and_ortho(TestCaseContext *ctx)
{
    Vec3 a = vec3_create(TEST_VEC3_AX, TEST_VEC3_AY, TEST_VEC3_AZ);
    Vec3 b = vec3_create(TEST_VEC3_BX, TEST_VEC3_BY, TEST_VEC3_BZ);
    Vec3 cross_ab = vec3_cross(a, b);
    Vec3 cross_ba = vec3_cross(b, a);

    TEST_CHECK_TRUE(ctx, cross_ab.x == MATH_ZERO_F32);
    TEST_CHECK_TRUE(ctx, cross_ab.y == MATH_ZERO_F32);
    TEST_CHECK_TRUE(ctx, cross_ab.z == MATH_ONE_F32);

    TEST_CHECK_TRUE(ctx, cross_ba.x == MATH_ZERO_F32);
    TEST_CHECK_TRUE(ctx, cross_ba.y == MATH_ZERO_F32);
    TEST_CHECK_TRUE(ctx, cross_ba.z == MATH_NEGATIVE_ONE_F32);

    TEST_CHECK_TRUE(ctx, vec3_dot(a, cross_ab) == MATH_ZERO_F32);
    TEST_CHECK_TRUE(ctx, vec3_dot(b, cross_ab) == MATH_ZERO_F32);
}

static void test_normalization_and_distance(TestCaseContext *ctx)
{
    Vec3 c = vec3_create(TEST_VEC3_CX, TEST_VEC3_CY, TEST_VEC3_CZ);
    Vec3 zero_v = vec3_zero();
    Vec3 norm_c = vec3_normalize(c);
    Vec3 norm_zero = vec3_normalize(zero_v);
    float len = vec3_length(c);
    float dist = vec3_distance(c, zero_v);

    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(len, TEST_VEC3_LEN_7, TEST_VEC3_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(dist, TEST_VEC3_LEN_7, TEST_VEC3_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(vec3_length(norm_c), MATH_ONE_F32, TEST_VEC3_TOLERANCE));
    TEST_CHECK_TRUE(ctx, norm_zero.x == MATH_ZERO_F32 && norm_zero.y == MATH_ZERO_F32 && norm_zero.z == MATH_ZERO_F32);
}

static const TestCaseDesc k_vec3_cases[] = {
    {TEST_CASE_VEC3_CROSS_AND_ORTHO, test_cross_product_and_ortho},
    {TEST_CASE_VEC3_NORM_AND_DISTANCE, test_normalization_and_distance}};

void test_vec3_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_VEC3_SUITE_NAME;
    suite.cases = k_vec3_cases;
    suite.case_count = sizeof(k_vec3_cases) / sizeof(k_vec3_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
