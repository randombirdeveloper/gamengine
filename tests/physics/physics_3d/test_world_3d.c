#include "physics/physics_3d/test_world_3d.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"
#include "physics/physics_3d/test_world_3d_defs.h"
#include "physics/physics_3d/world_3d.h"

static void test_world_3d_lifecycle_and_gravity_step(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    Vec3 gravity = vec3_create(0.0f, TEST_WORLD_GRAVITY_Y, 0.0f);
    World3D world = {0};
    TEST_CHECK_OK(ctx, world_3d_init(&world, tracked, gravity));

    RigidBody3DComponent ground_body = {0};
    TEST_CHECK_OK(ctx, rigidbody_3d_init(&ground_body, BODY_TYPE_3D_STATIC, 0.0f));
    Collider3DComponent ground_col = {0};
    Vec3 ground_ext = vec3_create(50.0f, 1.0f, 50.0f);
    TEST_CHECK_OK(ctx, collider_3d_init_box(&ground_col, ground_ext));
    Transform3D ground_trans = transform3d_identity();
    ground_trans.position = vec3_create(0.0f, -1.0f, 0.0f);

    EntityId ground_entity = { 1U, 1U };
    uint32_t ground_idx = 0U;
    TEST_CHECK_OK(ctx, world_3d_add_body(&world, ground_entity, &ground_body, &ground_col, &ground_trans, &ground_idx));

    RigidBody3DComponent sphere_body = {0};
    TEST_CHECK_OK(ctx, rigidbody_3d_init(&sphere_body, BODY_TYPE_3D_DYNAMIC, TEST_WORLD_BODY_MASS));
    Collider3DComponent sphere_col = {0};
    TEST_CHECK_OK(ctx, collider_3d_init_sphere(&sphere_col, TEST_WORLD_SPHERE_RADIUS));
    Transform3D sphere_trans = transform3d_identity();
    sphere_trans.position = vec3_create(0.0f, TEST_WORLD_START_Y, 0.0f);

    EntityId sphere_entity = { 2U, 1U };
    uint32_t sphere_idx = 0U;
    TEST_CHECK_OK(ctx, world_3d_add_body(&world, sphere_entity, &sphere_body, &sphere_col, &sphere_trans, &sphere_idx));

    for (uint32_t f = 0U; f < 60U; f += 1U) {
        TEST_CHECK_OK(ctx, world_3d_step(&world, TEST_WORLD_DELTA_T));
    }

    Transform3D final_trans = {0};
    TEST_CHECK_OK(ctx, world_3d_get_transform(&world, sphere_idx, &final_trans));
    TEST_CHECK_TRUE(ctx, final_trans.position.y < TEST_WORLD_START_Y);
    TEST_CHECK_TRUE(ctx, final_trans.position.y >= 0.9f);
    TEST_CHECK_TRUE(ctx, world_3d_get_contact_count(&world) > 0U);

    TEST_CHECK_OK(ctx, world_3d_cleanup(&world));
    TEST_CHECK_OK(ctx, world_3d_add_body(&world, sphere_entity, &sphere_body, &sphere_col, &sphere_trans, &sphere_idx));
    TEST_CHECK_OK(ctx, world_3d_step(&world, TEST_WORLD_DELTA_T));
    TEST_CHECK_OK(ctx, world_3d_cleanup(&world));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_world_3d_raycast_and_guards(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    Vec3 gravity = vec3_create(0.0f, TEST_WORLD_GRAVITY_Y, 0.0f);
    World3D world = {0};
    TEST_CHECK_OK(ctx, world_3d_init(&world, tracked, gravity));

    RigidBody3DComponent sphere_body = {0};
    TEST_CHECK_OK(ctx, rigidbody_3d_init(&sphere_body, BODY_TYPE_3D_STATIC, 0.0f));
    Collider3DComponent sphere_col = {0};
    TEST_CHECK_OK(ctx, collider_3d_init_sphere(&sphere_col, TEST_WORLD_SPHERE_RADIUS));
    Transform3D sphere_trans = transform3d_identity();
    sphere_trans.position = vec3_create(0.0f, 5.0f, 0.0f);

    EntityId ray_entity = { 42U, 1U };
    uint32_t sphere_idx = 0U;
    TEST_CHECK_OK(ctx, world_3d_add_body(&world, ray_entity, &sphere_body, &sphere_col, &sphere_trans, &sphere_idx));
    TEST_CHECK_OK(ctx, world_3d_step(&world, TEST_WORLD_DELTA_T));

    Ray3 ray = ray3_create(vec3_create(0.0f, 10.0f, 0.0f), vec3_create(0.0f, -1.0f, 0.0f));
    PhysicsRayHit3D hit = {0};
    TEST_CHECK_OK(ctx, world_3d_raycast(&world, ray, TEST_WORLD_RAY_DIST, PHYSICS_LAYER_ALL, &hit));
    TEST_CHECK_TRUE(ctx, hit.has_hit);
    TEST_CHECK_U32_EQ(ctx, hit.entity.index, 42U);
    TEST_CHECK_FLOAT_NEAR(ctx, hit.distance, 4.0f, TEST_WORLD_EPSILON);

    TEST_CHECK_RESULT(ctx, world_3d_init(NULL, tracked, gravity), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, world_3d_step(NULL, TEST_WORLD_DELTA_T), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, world_3d_raycast(NULL, ray, TEST_WORLD_RAY_DIST, PHYSICS_LAYER_ALL, &hit), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, world_3d_cleanup(&world));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static const TestCaseDesc WORLD_3D_CASES[] = {
    { TEST_WORLD_3D_CASE_LIFECYCLE, test_world_3d_lifecycle_and_gravity_step },
    { TEST_WORLD_3D_CASE_RAYCAST, test_world_3d_raycast_and_guards }
};

void test_world_3d_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_WORLD_3D_SUITE_NAME;
    suite.cases = WORLD_3D_CASES;
    suite.case_count = sizeof(WORLD_3D_CASES) / sizeof(WORLD_3D_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
