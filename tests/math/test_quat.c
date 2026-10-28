#include "math/test_quat.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "math/quat.h"
#include "math/vec3.h"
#include "math/scalar_ops.h"
#include "math/test_quat_defs.h"

static void test_axis_angle_and_rotation(TestCaseContext *ctx)
{
    Quat id = quat_identity();
    TEST_CHECK_TRUE(ctx, id.x == MATH_ZERO_F32);
    TEST_CHECK_TRUE(ctx, id.y == MATH_ZERO_F32);
    TEST_CHECK_TRUE(ctx, id.z == MATH_ZERO_F32);
    TEST_CHECK_TRUE(ctx, id.w == MATH_ONE_F32);

    Vec3 z_axis = vec3_create(MATH_ZERO_F32, MATH_ZERO_F32, MATH_ONE_F32);
    Quat rot_z90 = quat_from_axis_angle(z_axis, TEST_QUAT_ANGLE_90_DEG);

    Vec3 vx = vec3_create(MATH_ONE_F32, MATH_ZERO_F32, MATH_ZERO_F32);
    Vec3 vy = quat_rotate_vec3(rot_z90, vx);

    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(vy.x, MATH_ZERO_F32, TEST_QUAT_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(vy.y, MATH_ONE_F32, TEST_QUAT_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(vy.z, MATH_ZERO_F32, TEST_QUAT_TOLERANCE));

    Quat inv = quat_inverse(rot_z90);
    Quat prod = quat_mul(rot_z90, inv);
    TEST_CHECK_TRUE(ctx, quat_approx_eq(prod, id, TEST_QUAT_TOLERANCE));
}

static void test_slerp_and_antipodal_stability(TestCaseContext *ctx)
{
    Quat q1 = quat_identity();
    Vec3 y_axis = vec3_create(MATH_ZERO_F32, MATH_ONE_F32, MATH_ZERO_F32);
    Quat q2 = quat_from_axis_angle(y_axis, TEST_QUAT_ANGLE_90_DEG);

    Quat half_q = quat_slerp(q1, q2, TEST_QUAT_SLERP_HALF_T);
    Quat expected_half = quat_from_axis_angle(y_axis, TEST_QUAT_ANGLE_90_DEG * TEST_QUAT_SLERP_HALF_T);
    TEST_CHECK_TRUE(ctx, quat_approx_eq(half_q, expected_half, TEST_QUAT_TOLERANCE));

    Quat q2_neg = quat_create(-q2.x, -q2.y, -q2.z, -q2.w);
    Quat half_q_neg = quat_slerp(q1, q2_neg, TEST_QUAT_SLERP_HALF_T);
    TEST_CHECK_TRUE(ctx, quat_approx_eq(half_q_neg, expected_half, TEST_QUAT_TOLERANCE));
}

static const TestCaseDesc k_quat_cases[] = {
    {TEST_CASE_QUAT_AXIS_ANGLE_ROT, test_axis_angle_and_rotation},
    {TEST_CASE_QUAT_SLERP_ANTIPODAL, test_slerp_and_antipodal_stability}};

void test_quat_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_QUAT_SUITE_NAME;
    suite.cases = k_quat_cases;
    suite.case_count = sizeof(k_quat_cases) / sizeof(k_quat_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
