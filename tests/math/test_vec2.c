#include "math/test_vec2.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "math/vec2.h"
#include "math/scalar_ops.h"
#include "math/test_vec2_defs.h"

static void test_arithmetic_and_dot_length(TestCaseContext *ctx)
{
    Vec2 a = vec2_create(TEST_VEC2_AX, TEST_VEC2_AY);
    Vec2 b = vec2_create(TEST_VEC2_BX, TEST_VEC2_BY);
    Vec2 add_res = vec2_add(a, b);
    Vec2 sub_res = vec2_sub(a, b);
    Vec2 mul_res = vec2_mul(a, b);
    Vec2 scale_res = vec2_scale(a, TEST_VEC2_SCALE);
    float dot_res = vec2_dot(a, b);
    float len_sq = vec2_length_sq(a);
    float len = vec2_length(a);

    TEST_CHECK_TRUE(ctx, add_res.x == (TEST_VEC2_AX + TEST_VEC2_BX));
    TEST_CHECK_TRUE(ctx, add_res.y == (TEST_VEC2_AY + TEST_VEC2_BY));
    TEST_CHECK_TRUE(ctx, sub_res.x == (TEST_VEC2_AX - TEST_VEC2_BX));
    TEST_CHECK_TRUE(ctx, sub_res.y == (TEST_VEC2_AY - TEST_VEC2_BY));
    TEST_CHECK_TRUE(ctx, mul_res.x == (TEST_VEC2_AX * TEST_VEC2_BX));
    TEST_CHECK_TRUE(ctx, mul_res.y == (TEST_VEC2_AY * TEST_VEC2_BY));
    TEST_CHECK_TRUE(ctx, scale_res.x == (TEST_VEC2_AX * TEST_VEC2_SCALE));
    TEST_CHECK_TRUE(ctx, scale_res.y == (TEST_VEC2_AY * TEST_VEC2_SCALE));
    TEST_CHECK_TRUE(ctx, dot_res == (TEST_VEC2_AX * TEST_VEC2_BX + TEST_VEC2_AY * TEST_VEC2_BY));
    TEST_CHECK_TRUE(ctx, len_sq == TEST_VEC2_LEN_SQ_25);
    TEST_CHECK_TRUE(ctx, len == TEST_VEC2_LEN_5);
}

static void test_normalization_and_reflection(TestCaseContext *ctx)
{
    Vec2 a = vec2_create(TEST_VEC2_AX, TEST_VEC2_AY);
    Vec2 zero_v = vec2_zero();
    Vec2 norm_a = vec2_normalize(a);
    Vec2 norm_zero = vec2_normalize(zero_v);
    Vec2 perp = vec2_perpendicular(a);
    Vec2 vel = vec2_create(MATH_ZERO_F32, TEST_VEC2_REFLECT_VY);
    Vec2 norm = vec2_create(MATH_ZERO_F32, TEST_VEC2_NORM_Y);
    Vec2 refl = vec2_reflect(vel, norm);

    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(vec2_length(norm_a), MATH_ONE_F32, TEST_VEC2_TOLERANCE));
    TEST_CHECK_TRUE(ctx, norm_zero.x == MATH_ZERO_F32 && norm_zero.y == MATH_ZERO_F32);
    TEST_CHECK_TRUE(ctx, vec2_dot(a, perp) == MATH_ZERO_F32);
    TEST_CHECK_TRUE(ctx, refl.y == -TEST_VEC2_REFLECT_VY);
}

static const TestCaseDesc k_vec2_cases[] = {
    {TEST_CASE_VEC2_ARITHMETIC_AND_DOT, test_arithmetic_and_dot_length},
    {TEST_CASE_VEC2_NORMALIZATION_AND_REFLECT, test_normalization_and_reflection}};

void test_vec2_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_VEC2_SUITE_NAME;
    suite.cases = k_vec2_cases;
    suite.case_count = sizeof(k_vec2_cases) / sizeof(k_vec2_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
