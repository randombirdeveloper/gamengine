#include "math/test_scalar_ops.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "math/scalar_ops.h"
#include "math/test_scalar_ops_defs.h"

static void test_min_max_clamp_lerp(TestCaseContext *ctx)
{
    float min_res = math_min_f32(TEST_SCALAR_VAL_A, TEST_SCALAR_VAL_B);
    float max_res = math_max_f32(TEST_SCALAR_VAL_A, TEST_SCALAR_VAL_B);
    float clamp_low = math_clamp_f32(TEST_SCALAR_VAL_LOW, TEST_SCALAR_VAL_A, TEST_SCALAR_VAL_B);
    float clamp_high = math_clamp_f32(TEST_SCALAR_VAL_HIGH, TEST_SCALAR_VAL_A, TEST_SCALAR_VAL_B);
    float clamp_mid = math_clamp_f32(TEST_SCALAR_VAL_MID, TEST_SCALAR_VAL_A, TEST_SCALAR_VAL_B);
    float lerp_res = math_lerp_f32(TEST_SCALAR_VAL_A, TEST_SCALAR_VAL_B, TEST_SCALAR_LERP_HALF);

    TEST_CHECK_TRUE(ctx, min_res == TEST_SCALAR_VAL_A);
    TEST_CHECK_TRUE(ctx, max_res == TEST_SCALAR_VAL_B);
    TEST_CHECK_TRUE(ctx, clamp_low == TEST_SCALAR_VAL_A);
    TEST_CHECK_TRUE(ctx, clamp_high == TEST_SCALAR_VAL_B);
    TEST_CHECK_TRUE(ctx, clamp_mid == TEST_SCALAR_VAL_MID);
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(lerp_res, TEST_SCALAR_LERP_EXPECTED, TEST_SCALAR_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_sign_f32(TEST_SCALAR_VAL_A) == MATH_ONE_F32);
    TEST_CHECK_TRUE(ctx, math_sign_f32(-TEST_SCALAR_VAL_A) == MATH_NEGATIVE_ONE_F32);
    TEST_CHECK_TRUE(ctx, math_sign_f32(MATH_ZERO_F32) == MATH_ZERO_F32);
    TEST_CHECK_TRUE(ctx, math_abs_f32(-TEST_SCALAR_VAL_A) == TEST_SCALAR_VAL_A);
    TEST_CHECK_TRUE(ctx, math_sqrt_f32(MATH_ZERO_F32) == MATH_ZERO_F32);
}

static void test_angles_and_smoothstep(TestCaseContext *ctx)
{
    float rad180 = math_deg_to_rad_f32(TEST_SCALAR_DEG_180);
    float deg180 = math_rad_to_deg_f32(rad180);
    float smooth = math_smoothstep_f32(
        TEST_SCALAR_SMOOTH_EDGE0,
        TEST_SCALAR_SMOOTH_EDGE1,
        TEST_SCALAR_SMOOTH_X);
    float wrapped = math_wrap_angle_f32(MATH_TWO_PI_F32 + MATH_HALF_PI_F32);

    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(rad180, MATH_PI_F32, TEST_SCALAR_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(deg180, TEST_SCALAR_DEG_180, TEST_SCALAR_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(smooth, TEST_SCALAR_SMOOTH_EXPECTED, TEST_SCALAR_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(wrapped, MATH_HALF_PI_F32, TEST_SCALAR_TOLERANCE));
}

static const TestCaseDesc k_scalar_ops_cases[] = {
    {TEST_CASE_SCALAR_OPS_MIN_MAX_CLAMP, test_min_max_clamp_lerp},
    {TEST_CASE_SCALAR_OPS_ANGLES_AND_SMOOTH, test_angles_and_smoothstep}};

void test_scalar_ops_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_SCALAR_OPS_SUITE_NAME;
    suite.cases = k_scalar_ops_cases;
    suite.case_count = sizeof(k_scalar_ops_cases) / sizeof(k_scalar_ops_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
