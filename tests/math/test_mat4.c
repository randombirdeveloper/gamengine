#include "math/test_mat4.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "math/mat4.h"
#include "math/quat.h"
#include "math/vec3.h"
#include "math/scalar_ops.h"
#include "math/test_mat4_defs.h"

static void test_inversion_and_trs(TestCaseContext *ctx)
{
    Vec3 pos = vec3_create(TEST_MAT4_POS_X, TEST_MAT4_POS_Y, TEST_MAT4_POS_Z);
    Vec3 z_axis = vec3_create(MATH_ZERO_F32, MATH_ZERO_F32, MATH_ONE_F32);
    Quat rot = quat_from_axis_angle(z_axis, MATH_HALF_PI_F32);
    Vec3 scale = vec3_create(TEST_MAT4_SCALE_X, TEST_MAT4_SCALE_Y, TEST_MAT4_SCALE_Z);

    Mat4 m = mat4_from_trs(pos, rot, scale);
    Mat4 inv = {0};
    bool inv_ok = mat4_inverse(m, &inv);
    TEST_CHECK_TRUE(ctx, inv_ok);

    Mat4 prod = mat4_mul(m, inv);
    Mat4 id = mat4_identity();

    for (size_t i = INDEX_FIRST; i < MAT4_SIZE; i += INDEX_STEP) {
        TEST_CHECK_TRUE(ctx, math_approx_eq_f32(prod.m[i], id.m[i], TEST_MAT4_TOLERANCE));
    }

    Mat4 singular = mat4_zero();
    TEST_CHECK_TRUE(ctx, !mat4_inverse(singular, &inv));
}

static void test_projections_zero_to_one(TestCaseContext *ctx)
{
    Mat4 ortho = mat4_ortho_rh_zo(
        TEST_MAT4_ORTHO_LEFT,
        TEST_MAT4_ORTHO_RIGHT,
        TEST_MAT4_ORTHO_BOTTOM,
        TEST_MAT4_ORTHO_TOP,
        TEST_MAT4_NEAR_Z,
        TEST_MAT4_FAR_Z);

    Vec3 p_near = vec3_create(MATH_ZERO_F32, MATH_ZERO_F32, -TEST_MAT4_NEAR_Z);
    Vec3 p_far = vec3_create(MATH_ZERO_F32, MATH_ZERO_F32, -TEST_MAT4_FAR_Z);

    Vec3 clip_near = mat4_transform_vec3(ortho, p_near);
    Vec3 clip_far = mat4_transform_vec3(ortho, p_far);

    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(clip_near.z, MATH_ZERO_F32, TEST_MAT4_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(clip_far.z, MATH_ONE_F32, TEST_MAT4_TOLERANCE));

    Mat4 persp = mat4_perspective_rh_zo(
        TEST_MAT4_FOVY,
        TEST_MAT4_ASPECT,
        TEST_MAT4_NEAR_Z,
        TEST_MAT4_FAR_Z);

    Vec3 persp_near = mat4_transform_vec3(persp, p_near);
    Vec3 persp_far = mat4_transform_vec3(persp, p_far);

    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(persp_near.z, MATH_ZERO_F32, TEST_MAT4_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(persp_far.z, MATH_ONE_F32, TEST_MAT4_TOLERANCE));
}

static const TestCaseDesc k_mat4_cases[] = {
    {TEST_CASE_MAT4_INVERSION_TRS, test_inversion_and_trs},
    {TEST_CASE_MAT4_PROJECTIONS_ZO, test_projections_zero_to_one}};

void test_mat4_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_MAT4_SUITE_NAME;
    suite.cases = k_mat4_cases;
    suite.case_count = sizeof(k_mat4_cases) / sizeof(k_mat4_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
