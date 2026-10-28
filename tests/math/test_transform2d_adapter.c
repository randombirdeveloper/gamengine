#include "math/test_transform2d_adapter.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "math/transform2d_adapter.h"
#include "math/transform3d.h"
#include "math/vec2.h"
#include "math/vec3.h"
#include "math/mat4.h"
#include "math/scalar_ops.h"
#include "math/test_transform2d_adapter_defs.h"

static void test_pose2d_roundtrip(TestCaseContext *ctx)
{
    Vec2 pos = vec2_create(TEST_TRANSFORM2D_POS_X, TEST_TRANSFORM2D_POS_Y);
    Vec2 scale = vec2_create(TEST_TRANSFORM2D_SCALE_X, TEST_TRANSFORM2D_SCALE_Y);
    Pose2D original = pose2d_create(pos, TEST_TRANSFORM2D_ROT_RAD, scale, TEST_TRANSFORM2D_Z_ORDER);

    Transform3D t3d = pose2d_to_transform3d(&original);
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(t3d.position.x, TEST_TRANSFORM2D_POS_X, TEST_TRANSFORM2D_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(t3d.position.y, TEST_TRANSFORM2D_POS_Y, TEST_TRANSFORM2D_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(t3d.position.z, TEST_TRANSFORM2D_Z_ORDER, TEST_TRANSFORM2D_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(t3d.scale.x, TEST_TRANSFORM2D_SCALE_X, TEST_TRANSFORM2D_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(t3d.scale.y, TEST_TRANSFORM2D_SCALE_Y, TEST_TRANSFORM2D_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(t3d.scale.z, MATH_ONE_F32, TEST_TRANSFORM2D_TOLERANCE));

    Pose2D roundtrip = pose2d_from_transform3d(&t3d);
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(roundtrip.position.x, original.position.x, TEST_TRANSFORM2D_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(roundtrip.position.y, original.position.y, TEST_TRANSFORM2D_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(roundtrip.rotation_rad, original.rotation_rad, TEST_TRANSFORM2D_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(roundtrip.scale.x, original.scale.x, TEST_TRANSFORM2D_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(roundtrip.scale.y, original.scale.y, TEST_TRANSFORM2D_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(roundtrip.z_order, original.z_order, TEST_TRANSFORM2D_TOLERANCE));
}

static void test_pose2d_to_mat4(TestCaseContext *ctx)
{
    Vec2 pos = vec2_create(TEST_TRANSFORM2D_POS_X, TEST_TRANSFORM2D_POS_Y);
    Vec2 scale = vec2_create(MATH_ONE_F32, MATH_ONE_F32);
    Pose2D pose = pose2d_create(pos, MATH_ZERO_F32, scale, TEST_TRANSFORM2D_Z_ORDER);

    Mat4 m = pose2d_to_mat4(&pose);
    Vec3 origin = vec3_zero();
    Vec3 transformed = mat4_transform_vec3(m, origin);

    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(transformed.x, TEST_TRANSFORM2D_POS_X, TEST_TRANSFORM2D_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(transformed.y, TEST_TRANSFORM2D_POS_Y, TEST_TRANSFORM2D_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(transformed.z, TEST_TRANSFORM2D_Z_ORDER, TEST_TRANSFORM2D_TOLERANCE));
}

static const TestCaseDesc k_transform2d_cases[] = {
    {TEST_CASE_TRANSFORM2D_ROUNDTRIP, test_pose2d_roundtrip},
    {TEST_CASE_TRANSFORM2D_MAT4, test_pose2d_to_mat4}};

void test_transform2d_adapter_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_TRANSFORM2D_SUITE_NAME;
    suite.cases = k_transform2d_cases;
    suite.case_count = sizeof(k_transform2d_cases) / sizeof(k_transform2d_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
