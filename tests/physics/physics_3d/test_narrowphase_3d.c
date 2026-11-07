#include "physics/physics_3d/test_narrowphase_3d.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "math/quat.h"
#include "physics/physics_3d/narrowphase_3d.h"
#include "physics/physics_3d/test_narrowphase_3d_defs.h"

static void test_narrowphase_3d_shapes_collision(TestCaseContext *ctx)
{
    Vec3 p0 = vec3_create(PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ZERO);
    Vec3 p1 = vec3_create(TEST_NARROW_OFFSET_X, PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ZERO);
    ContactManifold3D m = {0};

    TEST_CHECK_OK(ctx, narrowphase_3d_sphere_vs_sphere(p0, TEST_NARROW_SPHERE_R, p1, TEST_NARROW_SPHERE_R, &m));
    TEST_CHECK_TRUE(ctx, m.penetration > PHYSICS_3D_FLOAT_ZERO);
    TEST_CHECK_FLOAT_NEAR(ctx, m.penetration, TEST_NARROW_PENETRATION_HALF, TEST_NARROW_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, m.normal.x, PHYSICS_3D_FLOAT_ONE, TEST_NARROW_EPSILON);

    Vec3 box_ext = vec3_create(TEST_NARROW_BOX_EXT, TEST_NARROW_BOX_EXT, TEST_NARROW_BOX_EXT);
    TEST_CHECK_OK(ctx, narrowphase_3d_sphere_vs_box(p0, TEST_NARROW_SPHERE_R, p1, box_ext, &m));
    TEST_CHECK_TRUE(ctx, m.penetration > PHYSICS_3D_FLOAT_ZERO);

    TEST_CHECK_OK(ctx, narrowphase_3d_box_vs_box(p0, box_ext, p1, box_ext, &m));
    TEST_CHECK_TRUE(ctx, m.penetration > PHYSICS_3D_FLOAT_ZERO);
    TEST_CHECK_FLOAT_NEAR(ctx, m.penetration, TEST_NARROW_PENETRATION_HALF, TEST_NARROW_EPSILON);

    Collider3DComponent col_a = {0};
    Collider3DComponent col_b = {0};
    Collider3DComponent col_cap = {0};
    TEST_CHECK_OK(ctx, collider_3d_init_sphere(&col_a, TEST_NARROW_SPHERE_R));
    TEST_CHECK_OK(ctx, collider_3d_init_box(&col_b, box_ext));
    TEST_CHECK_OK(ctx, collider_3d_init_capsule(&col_cap, TEST_NARROW_CAPSULE_R, TEST_NARROW_CAPSULE_HALF_H));

    Transform3D trans_a = transform3d_identity();
    Transform3D trans_b = transform3d_identity();
    trans_b.position = p1;

    TEST_CHECK_OK(ctx, narrowphase_3d_collide(&col_a, &trans_a, &col_b, &trans_b, &m));
    TEST_CHECK_TRUE(ctx, m.penetration > PHYSICS_3D_FLOAT_ZERO);

    TEST_CHECK_OK(ctx, narrowphase_3d_collide(&col_a, &trans_a, &col_cap, &trans_a, &m));
    TEST_CHECK_TRUE(ctx, m.penetration > PHYSICS_3D_FLOAT_ZERO);

    TEST_CHECK_OK(ctx, narrowphase_3d_collide(&col_cap, &trans_a, &col_b, &trans_a, &m));
    TEST_CHECK_TRUE(ctx, m.penetration > PHYSICS_3D_FLOAT_ZERO);

    TEST_CHECK_OK(ctx, narrowphase_3d_collide(&col_cap, &trans_a, &col_b, &trans_b, &m));
    TEST_CHECK_TRUE(ctx, m.penetration >= PHYSICS_3D_FLOAT_ZERO);

    Vec3 deep_pos = vec3_create(TEST_NARROW_PENETRATION_HALF, PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ZERO);
    TEST_CHECK_OK(ctx, narrowphase_3d_sphere_vs_box(deep_pos, TEST_NARROW_SPHERE_R, p0, box_ext, &m));
    TEST_CHECK_TRUE(ctx, m.penetration > TEST_NARROW_SPHERE_R);

    TEST_CHECK_OK(ctx, narrowphase_3d_collide(&col_cap, &trans_a, &col_cap, &trans_a, &m));
    TEST_CHECK_TRUE(ctx, m.penetration > PHYSICS_3D_FLOAT_ZERO);
}

static void test_narrowphase_3d_raycasts_and_guards(TestCaseContext *ctx)
{
    Vec3 p0 = vec3_create(PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ZERO, TEST_NARROW_RAY_Z);
    Ray3 ray = ray3_create(
        vec3_create(PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ZERO),
        vec3_create(PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ONE));
    PhysicsRayHit3D hit = {0};

    TEST_CHECK_OK(ctx, narrowphase_3d_raycast_sphere(ray, p0, TEST_NARROW_SPHERE_R, TEST_NARROW_RAY_DIST, &hit));
    TEST_CHECK_TRUE(ctx, hit.has_hit);
    TEST_CHECK_FLOAT_NEAR(ctx, hit.distance, TEST_NARROW_EXPECTED_HIT_DIST, TEST_NARROW_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, hit.normal.z, -PHYSICS_3D_FLOAT_ONE, TEST_NARROW_EPSILON);

    Vec3 box_ext = vec3_create(TEST_NARROW_BOX_EXT, TEST_NARROW_BOX_EXT, TEST_NARROW_BOX_EXT);
    TEST_CHECK_OK(ctx, narrowphase_3d_raycast_box(ray, p0, box_ext, TEST_NARROW_RAY_DIST, &hit));
    TEST_CHECK_TRUE(ctx, hit.has_hit);
    TEST_CHECK_FLOAT_NEAR(ctx, hit.distance, TEST_NARROW_EXPECTED_HIT_DIST, TEST_NARROW_EPSILON);

    TEST_CHECK_RESULT(ctx, narrowphase_3d_sphere_vs_sphere(p0, TEST_NARROW_SPHERE_R, p0, TEST_NARROW_SPHERE_R, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, narrowphase_3d_sphere_vs_box(p0, TEST_NARROW_SPHERE_R, p0, box_ext, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, narrowphase_3d_box_vs_box(p0, box_ext, p0, box_ext, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, narrowphase_3d_raycast_sphere(ray, p0, TEST_NARROW_SPHERE_R, TEST_NARROW_RAY_DIST, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, narrowphase_3d_raycast_box(ray, p0, box_ext, TEST_NARROW_RAY_DIST, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_narrowphase_3d_skewed_capsule_vs_obb(TestCaseContext *ctx)
{
    Vec3 box_ext = vec3_create(TEST_NARROW_BOX_EXT, TEST_NARROW_BOX_EXT, TEST_NARROW_BOX_EXT);
    Collider3DComponent col_box = {0};
    Collider3DComponent col_cap = {0};
    TEST_CHECK_OK(ctx, collider_3d_init_box(&col_box, box_ext));
    TEST_CHECK_OK(ctx, collider_3d_init_capsule(&col_cap, TEST_NARROW_SKEW_CAPSULE_R, TEST_NARROW_SKEW_CAPSULE_H));

    Transform3D trans_box = transform3d_identity();
    Transform3D trans_cap = transform3d_identity();
    trans_cap.position = vec3_create(TEST_NARROW_SKEW_POS_X, TEST_NARROW_SKEW_POS_Y, TEST_NARROW_SKEW_POS_Z);
    trans_cap.rotation = quat_from_euler(TEST_NARROW_SKEW_ROT_X, PHYSICS_3D_FLOAT_ZERO, TEST_NARROW_SKEW_ROT_Z);

    ContactManifold3D m_ab = {0};
    ContactManifold3D m_ba = {0};
    TEST_CHECK_OK(ctx, narrowphase_3d_collide(&col_cap, &trans_cap, &col_box, &trans_box, &m_ab));
    TEST_CHECK_OK(ctx, narrowphase_3d_collide(&col_box, &trans_box, &col_cap, &trans_cap, &m_ba));
    TEST_CHECK_FLOAT_NEAR(ctx, m_ab.penetration, TEST_NARROW_SKEW_EXPECTED_PEN, TEST_NARROW_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, m_ab.penetration, m_ba.penetration, TEST_NARROW_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, m_ab.normal.x, -m_ba.normal.x, TEST_NARROW_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, m_ab.normal.y, -m_ba.normal.y, TEST_NARROW_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, m_ab.normal.z, -m_ba.normal.z, TEST_NARROW_EPSILON);

    col_cap.height = PHYSICS_3D_FLOAT_ZERO;
    trans_box.rotation = quat_from_euler(PHYSICS_3D_FLOAT_ZERO, TEST_NARROW_SKEW_ROT_Y, PHYSICS_3D_FLOAT_ZERO);
    trans_cap.position = vec3_create(TEST_NARROW_BOX_EXT, PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ZERO);
    TEST_CHECK_OK(ctx, narrowphase_3d_collide(&col_cap, &trans_cap, &col_box, &trans_box, &m_ab));
    TEST_CHECK_TRUE(ctx, m_ab.penetration > PHYSICS_3D_FLOAT_ZERO);
}

static const TestCaseDesc NARROW_3D_CASES[] = {
    { TEST_NARROW_3D_CASE_SHAPES, test_narrowphase_3d_shapes_collision },
    { TEST_NARROW_3D_CASE_RAYCAST, test_narrowphase_3d_raycasts_and_guards },
    { TEST_NARROW_3D_CASE_CAPSULE_OBB, test_narrowphase_3d_skewed_capsule_vs_obb }
};

void test_narrowphase_3d_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_NARROW_3D_SUITE_NAME;
    suite.cases = NARROW_3D_CASES;
    suite.case_count = sizeof(NARROW_3D_CASES) / sizeof(NARROW_3D_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
