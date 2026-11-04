#include "game/test_fps_decal_geometry.h"
#include <math.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_decal_geometry.h"
#include "game/fps_defs.h"
#include "game/test_fps_decal_geometry_defs.h"

static AABB3 make_test_bounds(void)
{
    return aabb3_create(
        vec3_create(TEST_DECAL_BOUNDS_MIN_X, TEST_DECAL_BOUNDS_MIN_Y, TEST_DECAL_BOUNDS_MIN_Z),
        vec3_create(TEST_DECAL_BOUNDS_MAX_X, TEST_DECAL_BOUNDS_MAX_Y, TEST_DECAL_BOUNDS_MAX_Z));
}

static void test_center_in_bounds(TestCaseContext *ctx)
{
    AABB3 bounds = make_test_bounds();
    Vec3 pos = vec3_create(FPS_F32_ONE, FPS_F32_ONE, TEST_DECAL_BOUNDS_MAX_Z);
    Vec3 norm = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE);
    float size = TEST_DECAL_START_SIZE;
    bool ok = fps_decal_clip_footprint(bounds, pos, norm, &size);
    TEST_CHECK_TRUE(ctx, ok);
    TEST_CHECK_FLOAT_NEAR(ctx, size, TEST_DECAL_START_SIZE, MATH_EPSILON_F32);
}

static void test_outside_face_bounds(TestCaseContext *ctx)
{
    AABB3 bounds = make_test_bounds();
    Vec3 pos = vec3_create(TEST_DECAL_BOUNDS_MAX_X + FPS_F32_ONE, FPS_F32_ONE, TEST_DECAL_BOUNDS_MAX_Z);
    Vec3 norm = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE);
    float size = TEST_DECAL_START_SIZE;
    bool ok = fps_decal_clip_footprint(bounds, pos, norm, &size);
    TEST_CHECK_FALSE(ctx, ok);
}

static void test_clipping_near_edge(TestCaseContext *ctx)
{
    AABB3 bounds = make_test_bounds();
    Vec3 pos = vec3_create(TEST_DECAL_NEAR_EDGE_X, FPS_F32_ONE, TEST_DECAL_BOUNDS_MAX_Z);
    Vec3 norm = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE);
    float size = TEST_DECAL_START_SIZE;
    bool ok = fps_decal_clip_footprint(bounds, pos, norm, &size);
    TEST_CHECK_TRUE(ctx, ok);
    TEST_CHECK_FLOAT_NEAR(ctx, size, TEST_DECAL_EXPECTED_CLIPPED_SIZE, MATH_EPSILON_F32);
}

static void test_too_close_rejected(TestCaseContext *ctx)
{
    AABB3 bounds = make_test_bounds();
    Vec3 pos = vec3_create(TEST_DECAL_TOO_CLOSE_X, FPS_F32_ONE, TEST_DECAL_BOUNDS_MAX_Z);
    Vec3 norm = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE);
    float size = TEST_DECAL_START_SIZE;
    bool ok = fps_decal_clip_footprint(bounds, pos, norm, &size);
    TEST_CHECK_FALSE(ctx, ok);
}

static void test_nonuniform_scale_normal(TestCaseContext *ctx)
{
    Mat4 scale = mat4_from_scale(vec3_create(TEST_DECAL_SCALE_X, TEST_DECAL_SCALE_Y, TEST_DECAL_SCALE_Z));
    Vec3 local_norm = vec3_normalize(vec3_create(FPS_F32_ONE, FPS_F32_ONE, FPS_F32_ZERO));
    Vec3 world_norm = fps_decal_transform_normal_local_to_world(scale, local_norm);
    Vec3 local_tangent = vec3_normalize(vec3_create(FPS_F32_ONE, -FPS_F32_ONE, FPS_F32_ZERO));
    Vec3 world_tangent = vec3_normalize(mat4_transform_vec3_dir(scale, local_tangent));
    float dot_prod = vec3_dot(world_norm, world_tangent);
    TEST_CHECK_FLOAT_NEAR(ctx, dot_prod, FPS_F32_ZERO, MATH_EPSILON_F32);
    Vec3 back_local = fps_decal_transform_normal_world_to_local(scale, world_norm);
    TEST_CHECK_FLOAT_NEAR(ctx, vec3_dot(back_local, local_tangent), FPS_F32_ZERO, MATH_EPSILON_F32);
}

static void test_tangent_orthonormality(TestCaseContext *ctx)
{
    Vec3 normals[] = {
        vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE),
        vec3_create(FPS_F32_ONE, FPS_F32_ZERO, FPS_F32_ZERO),
        vec3_create(FPS_F32_ZERO, FPS_F32_ONE, FPS_F32_ZERO),
        vec3_normalize(vec3_create(FPS_F32_ONE, FPS_F32_ONE, FPS_F32_ONE))
    };
    for (size_t i = SIZE_ZERO; i < sizeof(normals) / sizeof(normals[INDEX_FIRST]); i += SIZE_ONE) {
        Vec3 t = {0};
        Vec3 b = {0};
        fps_decal_build_tangent_frame(normals[i], &t, &b);
        TEST_CHECK_FLOAT_NEAR(ctx, vec3_dot(t, normals[i]), FPS_F32_ZERO, MATH_EPSILON_F32);
        TEST_CHECK_FLOAT_NEAR(ctx, vec3_dot(b, normals[i]), FPS_F32_ZERO, MATH_EPSILON_F32);
        TEST_CHECK_FLOAT_NEAR(ctx, vec3_dot(t, b), FPS_F32_ZERO, MATH_EPSILON_F32);
        TEST_CHECK_FLOAT_NEAR(ctx, vec3_length(t), FPS_F32_ONE, MATH_EPSILON_F32);
        TEST_CHECK_FLOAT_NEAR(ctx, vec3_length(b), FPS_F32_ONE, MATH_EPSILON_F32);
    }
}

void test_fps_decal_geometry_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_FPS_DECAL_GEOM_CASE_CENTER, test_center_in_bounds},
        {TEST_FPS_DECAL_GEOM_CASE_OUTSIDE, test_outside_face_bounds},
        {TEST_FPS_DECAL_GEOM_CASE_CLIPPING, test_clipping_near_edge},
        {TEST_FPS_DECAL_GEOM_CASE_TOO_CLOSE, test_too_close_rejected},
        {TEST_FPS_DECAL_GEOM_CASE_NONUNIFORM, test_nonuniform_scale_normal},
        {TEST_FPS_DECAL_GEOM_CASE_TANGENT, test_tangent_orthonormality}
    };
    TestSuiteDesc suite = {TEST_FPS_DECAL_GEOM_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
