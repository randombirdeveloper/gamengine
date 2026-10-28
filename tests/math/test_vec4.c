#include "math/test_vec4.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "math/vec4.h"
#include "math/scalar_ops.h"
#include "math/test_vec4_defs.h"

static void test_arithmetic_and_dot(TestCaseContext *ctx)
{
    Vec4 a = vec4_create(TEST_VEC4_AX, TEST_VEC4_AY, TEST_VEC4_AZ, TEST_VEC4_AW);
    Vec4 b = vec4_create(TEST_VEC4_BX, TEST_VEC4_BY, TEST_VEC4_BZ, TEST_VEC4_BW);
    Vec4 add_res = vec4_add(a, b);
    Vec4 sub_res = vec4_sub(a, b);
    float dot_res = vec4_dot(a, b);

    TEST_CHECK_TRUE(ctx, add_res.x == (TEST_VEC4_AX + TEST_VEC4_BX));
    TEST_CHECK_TRUE(ctx, add_res.y == (TEST_VEC4_AY + TEST_VEC4_BY));
    TEST_CHECK_TRUE(ctx, add_res.z == (TEST_VEC4_AZ + TEST_VEC4_BZ));
    TEST_CHECK_TRUE(ctx, add_res.w == (TEST_VEC4_AW + TEST_VEC4_BW));

    TEST_CHECK_TRUE(ctx, sub_res.x == (TEST_VEC4_AX - TEST_VEC4_BX));
    TEST_CHECK_TRUE(ctx, sub_res.y == (TEST_VEC4_AY - TEST_VEC4_BY));
    TEST_CHECK_TRUE(ctx, sub_res.z == (TEST_VEC4_AZ - TEST_VEC4_BZ));
    TEST_CHECK_TRUE(ctx, sub_res.w == (TEST_VEC4_AW - TEST_VEC4_BW));

    float expected_dot = TEST_VEC4_AX * TEST_VEC4_BX +
                         TEST_VEC4_AY * TEST_VEC4_BY +
                         TEST_VEC4_AZ * TEST_VEC4_BZ +
                         TEST_VEC4_AW * TEST_VEC4_BW;
    TEST_CHECK_TRUE(ctx, dot_res == expected_dot);
}

static void test_normalization_and_lerp(TestCaseContext *ctx)
{
    Vec4 a = vec4_create(TEST_VEC4_AX, TEST_VEC4_AY, TEST_VEC4_AZ, TEST_VEC4_AW);
    Vec4 b = vec4_create(TEST_VEC4_BX, TEST_VEC4_BY, TEST_VEC4_BZ, TEST_VEC4_BW);
    Vec4 zero_v = vec4_zero();
    Vec4 norm_a = vec4_normalize(a);
    Vec4 norm_zero = vec4_normalize(zero_v);
    Vec4 lerp_res = vec4_lerp(a, b, TEST_VEC4_LERP_HALF);

    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(vec4_length(norm_a), MATH_ONE_F32, TEST_VEC4_TOLERANCE));
    TEST_CHECK_TRUE(ctx, norm_zero.x == MATH_ZERO_F32 && norm_zero.w == MATH_ZERO_F32);
    TEST_CHECK_TRUE(ctx, lerp_res.x == (TEST_VEC4_AX + TEST_VEC4_BX) * TEST_VEC4_LERP_HALF);
    TEST_CHECK_TRUE(ctx, lerp_res.w == (TEST_VEC4_AW + TEST_VEC4_BW) * TEST_VEC4_LERP_HALF);
}

static const TestCaseDesc k_vec4_cases[] = {
    {TEST_CASE_VEC4_ARITHMETIC_AND_DOT, test_arithmetic_and_dot},
    {TEST_CASE_VEC4_NORM_AND_LERP, test_normalization_and_lerp}};

void test_vec4_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_VEC4_SUITE_NAME;
    suite.cases = k_vec4_cases;
    suite.case_count = sizeof(k_vec4_cases) / sizeof(k_vec4_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
