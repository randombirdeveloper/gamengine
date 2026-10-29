#include "physics/physics_3d/test_collider_3d_component.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "physics/physics_3d/collider_3d_component.h"
#include "physics/physics_3d/test_collider_3d_component_defs.h"

static void test_rigidbody_3d_lifecycle_and_impulses(TestCaseContext *ctx)
{
    RigidBody3DComponent body = {0};
    TEST_CHECK_OK(ctx, rigidbody_3d_init(&body, BODY_TYPE_3D_DYNAMIC, TEST_BODY_MASS));
    TEST_CHECK_FLOAT_NEAR(ctx, body.mass, TEST_BODY_MASS, TEST_EPSILON_VAL);
    TEST_CHECK_FLOAT_NEAR(ctx, body.inv_mass, PHYSICS_3D_FLOAT_ONE / TEST_BODY_MASS, TEST_EPSILON_VAL);
    TEST_CHECK_TRUE(ctx, body.use_gravity);

    Vec3 force = vec3_create(TEST_FORCE_VAL, PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ZERO);
    TEST_CHECK_OK(ctx, rigidbody_3d_apply_force(&body, force));
    TEST_CHECK_FLOAT_NEAR(ctx, body.force_accumulator.x, TEST_FORCE_VAL, TEST_EPSILON_VAL);

    Vec3 impulse = vec3_create(PHYSICS_3D_FLOAT_ZERO, TEST_IMPULSE_VAL, PHYSICS_3D_FLOAT_ZERO);
    TEST_CHECK_OK(ctx, rigidbody_3d_apply_impulse(&body, impulse));
    TEST_CHECK_FLOAT_NEAR(ctx, body.linear_velocity.y, TEST_IMPULSE_VAL / TEST_BODY_MASS, TEST_EPSILON_VAL);

    RigidBody3DComponent static_body = {0};
    TEST_CHECK_OK(ctx, rigidbody_3d_init(&static_body, BODY_TYPE_3D_STATIC, TEST_BODY_MASS));
    TEST_CHECK_FLOAT_NEAR(ctx, static_body.inv_mass, PHYSICS_3D_FLOAT_ZERO, TEST_EPSILON_VAL);
    TEST_CHECK_FALSE(ctx, static_body.use_gravity);
    TEST_CHECK_RESULT(ctx, rigidbody_3d_apply_force(&static_body, force), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, rigidbody_3d_apply_impulse(&static_body, impulse), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_collider_3d_shapes_and_bounds(TestCaseContext *ctx)
{
    Collider3DComponent col_s = {0};
    TEST_CHECK_OK(ctx, collider_3d_init_sphere(&col_s, TEST_SPHERE_RADIUS));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)col_s.shape, (uint32_t)COLLIDER_SHAPE_3D_SPHERE);
    TEST_CHECK_FLOAT_NEAR(ctx, col_s.radius, TEST_SPHERE_RADIUS, TEST_EPSILON_VAL);

    Collider3DComponent col_b = {0};
    Vec3 half_ext = vec3_create(TEST_BOX_HALF_X, TEST_BOX_HALF_Y, TEST_BOX_HALF_Z);
    TEST_CHECK_OK(ctx, collider_3d_init_box(&col_b, half_ext));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)col_b.shape, (uint32_t)COLLIDER_SHAPE_3D_BOX);
    TEST_CHECK_FLOAT_NEAR(ctx, col_b.half_extents.x, TEST_BOX_HALF_X, TEST_EPSILON_VAL);

    Collider3DComponent col_c = {0};
    TEST_CHECK_OK(ctx, collider_3d_init_capsule(&col_c, TEST_CAPSULE_RADIUS, TEST_CAPSULE_HEIGHT));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)col_c.shape, (uint32_t)COLLIDER_SHAPE_3D_CAPSULE);
    TEST_CHECK_FLOAT_NEAR(ctx, col_c.height, TEST_CAPSULE_HEIGHT, TEST_EPSILON_VAL);

    Transform3D trans = transform3d_identity();
    TEST_CHECK_OK(ctx, collider_3d_update_bounds(&col_s, &trans));
    TEST_CHECK_FLOAT_NEAR(ctx, col_s.cached_world_bounds.max.x, TEST_SPHERE_RADIUS, TEST_EPSILON_VAL);

    TEST_CHECK_OK(ctx, collider_3d_update_bounds(&col_b, &trans));
    TEST_CHECK_FLOAT_NEAR(ctx, col_b.cached_world_bounds.max.z, TEST_BOX_HALF_Z, TEST_EPSILON_VAL);

    TEST_CHECK_RESULT(ctx, rigidbody_3d_init(NULL, BODY_TYPE_3D_DYNAMIC, TEST_BODY_MASS), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, collider_3d_init_sphere(NULL, TEST_SPHERE_RADIUS), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, collider_3d_init_sphere(&col_s, TEST_BAD_MASS_NEG), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, collider_3d_init_box(NULL, half_ext), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, collider_3d_init_capsule(NULL, TEST_CAPSULE_RADIUS, TEST_CAPSULE_HEIGHT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, collider_3d_update_bounds(NULL, &trans), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc COL_3D_CASES[] = {
    { TEST_COL_3D_CASE_RIGIDBODY, test_rigidbody_3d_lifecycle_and_impulses },
    { TEST_COL_3D_CASE_COLLIDER, test_collider_3d_shapes_and_bounds }
};

void test_collider_3d_component_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_COL_3D_SUITE_NAME;
    suite.cases = COL_3D_CASES;
    suite.case_count = sizeof(COL_3D_CASES) / sizeof(COL_3D_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
