#include "math/test_transform3d.h"
#include <math.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "math/transform3d.h"
#include "math/vec3.h"
#include "math/quat.h"
#include "math/mat4.h"
#include "math/scalar_ops.h"
#include "math/test_transform3d_defs.h"

static void test_point_and_direction(TestCaseContext *ctx)
{
    Vec3 pos = vec3_create(TEST_TRANSFORM3D_POS_X, TEST_TRANSFORM3D_POS_Y, TEST_TRANSFORM3D_POS_Z);
    Quat rot = quat_identity();
    Vec3 scale = vec3_create(TEST_TRANSFORM3D_SCALE, TEST_TRANSFORM3D_SCALE, TEST_TRANSFORM3D_SCALE);

    Transform3D t = transform3d_create(pos, rot, scale);

    Vec3 p = vec3_create(MATH_ONE_F32, MATH_ZERO_F32, MATH_ZERO_F32);
    Vec3 p_transformed = transform3d_transform_point(&t, p);

    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(p_transformed.x, TEST_TRANSFORM3D_POS_X + TEST_TRANSFORM3D_SCALE, TEST_TRANSFORM3D_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(p_transformed.y, TEST_TRANSFORM3D_POS_Y, TEST_TRANSFORM3D_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(p_transformed.z, TEST_TRANSFORM3D_POS_Z, TEST_TRANSFORM3D_TOLERANCE));

    Vec3 d_transformed = transform3d_transform_direction(&t, p);
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(d_transformed.x, TEST_TRANSFORM3D_SCALE, TEST_TRANSFORM3D_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(d_transformed.y, MATH_ZERO_F32, TEST_TRANSFORM3D_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(d_transformed.z, MATH_ZERO_F32, TEST_TRANSFORM3D_TOLERANCE));
}

static void test_combine_hierarchy(TestCaseContext *ctx)
{
    Vec3 parent_pos = vec3_create(TEST_TRANSFORM3D_POS_X, MATH_ZERO_F32, MATH_ZERO_F32);
    Vec3 parent_scale = vec3_create(TEST_TRANSFORM3D_SCALE, TEST_TRANSFORM3D_SCALE, TEST_TRANSFORM3D_SCALE);
    Transform3D parent = transform3d_create(parent_pos, quat_identity(), parent_scale);

    Vec3 child_pos = vec3_create(TEST_TRANSFORM3D_CHILD_X, MATH_ZERO_F32, MATH_ZERO_F32);
    Transform3D child = transform3d_create(child_pos, quat_identity(), vec3_one());

    Transform3D combined = transform3d_combine(&parent, &child);
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(combined.position.x, TEST_TRANSFORM3D_EXPECTED_COMBINED_X, TEST_TRANSFORM3D_TOLERANCE));
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(combined.scale.x, TEST_TRANSFORM3D_SCALE, TEST_TRANSFORM3D_TOLERANCE));

    Mat4 m = transform3d_to_mat4(&combined);
    Vec3 origin = vec3_zero();
    Vec3 m_origin = mat4_transform_vec3(m, origin);
    TEST_CHECK_TRUE(ctx, math_approx_eq_f32(m_origin.x, TEST_TRANSFORM3D_EXPECTED_COMBINED_X, TEST_TRANSFORM3D_TOLERANCE));
}

static void test_decompose(TestCaseContext *ctx)
{
    Vec3 axes[] = {{MATH_ONE_F32, MATH_ZERO_F32, MATH_ZERO_F32}, {MATH_ZERO_F32, MATH_ONE_F32, MATH_ZERO_F32},
        {MATH_ZERO_F32, MATH_ZERO_F32, MATH_ONE_F32}};
    for (size_t axis = INDEX_FIRST; axis < TEST_TRANSFORM3D_AXIS_COUNT; axis += INDEX_STEP) {
        Transform3D original = transform3d_create(vec3_create(TEST_TRANSFORM3D_POS_X, TEST_TRANSFORM3D_POS_Y, TEST_TRANSFORM3D_POS_Z),
            quat_from_axis_angle(axes[axis], MATH_PI_F32), vec3_create(-TEST_TRANSFORM3D_SCALE, MATH_ONE_F32, TEST_TRANSFORM3D_SCALE));
        Mat4 matrix = transform3d_to_mat4(&original);
        Transform3D decoded = {0};
        TEST_CHECK_TRUE(ctx, transform3d_from_mat4(matrix, &decoded));
        Mat4 roundtrip = transform3d_to_mat4(&decoded);
        for (size_t index = INDEX_FIRST; index < MAT4_SIZE; index += INDEX_STEP) {
            TEST_CHECK_FLOAT_NEAR(ctx, roundtrip.m[index], matrix.m[index], TEST_TRANSFORM3D_TOLERANCE);
        }
    }
    Mat4 identity = mat4_identity();
    Transform3D decoded = {0};
    TEST_CHECK_TRUE(ctx, transform3d_from_mat4(identity, &decoded));
    TEST_CHECK_FALSE(ctx, transform3d_from_mat4(identity, NULL));
    identity.m[MAT4_IDX_4] = MATH_HALF_F32;
    TEST_CHECK_FALSE(ctx, transform3d_from_mat4(identity, &decoded));
    TEST_CHECK_FALSE(ctx, transform3d_from_mat4(mat4_zero(), &decoded));
    identity = mat4_identity();
    identity.m[MAT4_IDX_3] = MATH_ONE_F32;
    TEST_CHECK_FALSE(ctx, transform3d_from_mat4(identity, &decoded));
    identity.m[MAT4_IDX_3] = NAN;
    TEST_CHECK_FALSE(ctx, transform3d_from_mat4(identity, &decoded));
}
static const TestCaseDesc k_transform3d_cases[] = {
    {TEST_CASE_TRANSFORM3D_POINT_DIR, test_point_and_direction},
    {TEST_CASE_TRANSFORM3D_COMBINE, test_combine_hierarchy},
    {TEST_CASE_TRANSFORM3D_DECOMPOSE, test_decompose}};

void test_transform3d_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_TRANSFORM3D_SUITE_NAME;
    suite.cases = k_transform3d_cases;
    suite.case_count = sizeof(k_transform3d_cases) / sizeof(k_transform3d_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
