#include "physics/common/test_physics_ecs_bridge.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "math/vec2.h"
#include "math/vec3.h"
#include "physics/common/physics_ecs_bridge.h"
#include "physics/common/test_physics_ecs_bridge_defs.h"

static void test_physics_ecs_bridge_guards_fn(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, physics_ecs_bridge_step_2d(NULL, NULL, TEST_PHYSICS_BRIDGE_TYPE_ZERO, TEST_PHYSICS_BRIDGE_FLOAT_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, physics_ecs_bridge_step_3d(NULL, NULL, TEST_PHYSICS_BRIDGE_TYPE_ZERO, TEST_PHYSICS_BRIDGE_FLOAT_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_physics_ecs_bridge_step_2d_fn(TestCaseContext *ctx)
{
    EcsWorld ecs;
    TEST_CHECK_OK(ctx, ecs_world_init(&ecs, ctx->allocator, TEST_PHYSICS_BRIDGE_CAPACITY));

    ComponentDescriptor desc = {
        .name = TEST_PHYSICS_BRIDGE_TF_NAME,
        .size = sizeof(Transform3D),
        .alignment = _Alignof(Transform3D)
    };
    ComponentTypeId tf_type = TEST_PHYSICS_BRIDGE_TYPE_ZERO;
    TEST_CHECK_OK(ctx, ecs_world_register_component(&ecs, &desc, &tf_type));

    EntityId ent;
    TEST_CHECK_OK(ctx, ecs_world_spawn(&ecs, &ent));
    Transform3D tf = transform3d_identity();
    TEST_CHECK_OK(ctx, ecs_world_attach(&ecs, ent, tf_type, &tf));

    World2D world2d;
    TEST_CHECK_OK(ctx, world_2d_init(&world2d, ctx->allocator, NULL, vec2_zero()));

    RigidBody2DComponent body = {
        .entity = ent,
        .position = vec2_zero(),
        .rotation = TEST_PHYSICS_BRIDGE_FLOAT_ZERO,
        .linear_velocity = vec2_create(TEST_PHYSICS_BRIDGE_FLOAT_ONE, TEST_PHYSICS_BRIDGE_FLOAT_ZERO),
        .inv_mass = TEST_PHYSICS_BRIDGE_FLOAT_ONE,
        .gravity_scale = TEST_PHYSICS_BRIDGE_FLOAT_ZERO,
        .type = BODY_TYPE_2D_DYNAMIC
    };
    Collider2DComponent col;
    TEST_CHECK_OK(ctx, collider_2d_create_circle(&col, TEST_PHYSICS_BRIDGE_RADIUS, TEST_PHYSICS_BRIDGE_TYPE_ZERO, false));
    uint32_t b_idx = TEST_PHYSICS_BRIDGE_TYPE_ZERO;
    TEST_CHECK_OK(ctx, world_2d_add_body(&world2d, &body, &col, &b_idx));

    TEST_CHECK_OK(ctx, physics_ecs_bridge_step_2d(&world2d, &ecs, tf_type, TEST_PHYSICS_BRIDGE_DT));

    const Transform3D *after_tf = (const Transform3D *)ecs_world_get(&ecs, ent, tf_type);
    TEST_CHECK_NOT_NULL(ctx, after_tf);

    TEST_CHECK_OK(ctx, world_2d_cleanup(&world2d));
    ecs_world_cleanup(&ecs);
}

static void test_physics_ecs_bridge_step_3d_fn(TestCaseContext *ctx)
{
    EcsWorld ecs;
    TEST_CHECK_OK(ctx, ecs_world_init(&ecs, ctx->allocator, TEST_PHYSICS_BRIDGE_CAPACITY));

    ComponentDescriptor desc = {
        .name = TEST_PHYSICS_BRIDGE_TF_NAME,
        .size = sizeof(Transform3D),
        .alignment = _Alignof(Transform3D)
    };
    ComponentTypeId tf_type = TEST_PHYSICS_BRIDGE_TYPE_ZERO;
    TEST_CHECK_OK(ctx, ecs_world_register_component(&ecs, &desc, &tf_type));

    EntityId ent;
    TEST_CHECK_OK(ctx, ecs_world_spawn(&ecs, &ent));
    Transform3D tf = transform3d_identity();
    tf.position = vec3_create(TEST_PHYSICS_BRIDGE_FLOAT_ZERO, TEST_PHYSICS_BRIDGE_POS_Y, TEST_PHYSICS_BRIDGE_FLOAT_ZERO);
    TEST_CHECK_OK(ctx, ecs_world_attach(&ecs, ent, tf_type, &tf));

    World3D world3d;
    TEST_CHECK_OK(ctx, world_3d_init(&world3d, ctx->allocator, vec3_create(TEST_PHYSICS_BRIDGE_FLOAT_ZERO, TEST_PHYSICS_BRIDGE_GRAVITY_Y, TEST_PHYSICS_BRIDGE_FLOAT_ZERO)));

    RigidBody3DComponent body;
    TEST_CHECK_OK(ctx, rigidbody_3d_init(&body, BODY_TYPE_3D_DYNAMIC, TEST_PHYSICS_BRIDGE_MASS));
    Collider3DComponent col;
    TEST_CHECK_OK(ctx, collider_3d_init_sphere(&col, TEST_PHYSICS_BRIDGE_RADIUS));

    uint32_t b_idx = TEST_PHYSICS_BRIDGE_TYPE_ZERO;
    TEST_CHECK_OK(ctx, world_3d_add_body(&world3d, ent, &body, &col, &tf, &b_idx));

    TEST_CHECK_OK(ctx, physics_ecs_bridge_step_3d(&world3d, &ecs, tf_type, TEST_PHYSICS_BRIDGE_DT));

    const Transform3D *after_tf = (const Transform3D *)ecs_world_get(&ecs, ent, tf_type);
    TEST_CHECK_NOT_NULL(ctx, after_tf);

    TEST_CHECK_OK(ctx, world_3d_cleanup(&world3d));
    ecs_world_cleanup(&ecs);
}

static const TestCaseDesc BRIDGE_CASES[] = {
    { TEST_PHYSICS_BRIDGE_CASE_GUARDS, test_physics_ecs_bridge_guards_fn },
    { TEST_PHYSICS_BRIDGE_CASE_STEP2D, test_physics_ecs_bridge_step_2d_fn },
    { TEST_PHYSICS_BRIDGE_CASE_STEP3D, test_physics_ecs_bridge_step_3d_fn }
};

void test_physics_ecs_bridge_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_PHYSICS_BRIDGE_SUITE_NAME;
    suite.cases = BRIDGE_CASES;
    suite.case_count = sizeof(BRIDGE_CASES) / sizeof(BRIDGE_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
