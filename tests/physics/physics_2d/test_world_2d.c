#include "physics/physics_2d/test_world_2d.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "physics/physics_2d/test_world_2d_defs.h"
#include "physics/physics_2d/world_2d.h"

static void test_world_lifecycle_and_gravity_step(TestCaseContext *ctx)
{
    World2D world;
    TEST_CHECK_RESULT(ctx, world_2d_init(NULL, ctx->allocator, NULL, vec2_zero()), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, world_2d_init(&world, NULL, NULL, vec2_zero()), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    Vec2 gravity = vec2_create(PHYSICS_2D_FLOAT_ZERO, PHYSICS_2D_DEFAULT_GRAVITY_Y);
    TEST_CHECK_OK(ctx, world_2d_init(&world, ctx->allocator, NULL, gravity));

    RigidBody2DComponent body;
    TEST_CHECK_OK(ctx, rigidbody_2d_init(&body, BODY_TYPE_2D_DYNAMIC, TEST_W2D_MASS));
    body.position = vec2_create(PHYSICS_2D_FLOAT_ZERO, TEST_W2D_START_Y);

    Collider2DComponent collider;
    TEST_CHECK_OK(ctx, collider_2d_create_circle(&collider, TEST_W2D_RADIUS, PHYSICS_2D_U32_ZERO, false));

    uint32_t body_idx = PHYSICS_2D_U32_ZERO;
    TEST_CHECK_OK(ctx, world_2d_add_body(&world, &body, &collider, &body_idx));

    RigidBody2DComponent *retrieved = NULL;
    TEST_CHECK_OK(ctx, world_2d_get_body(&world, body_idx, &retrieved));
    TEST_CHECK_FLOAT_NEAR(ctx, retrieved->position.y, TEST_W2D_START_Y, PHYSICS_2D_EPSILON);

    for (uint32_t i = PHYSICS_2D_U32_ZERO; i < TEST_W2D_STEPS; ++i) {
        TEST_CHECK_OK(ctx, world_2d_step(&world, TEST_W2D_DT));
    }

    TEST_CHECK_TRUE(ctx, retrieved->position.y < TEST_W2D_START_Y);
    TEST_CHECK_TRUE(ctx, retrieved->linear_velocity.y < PHYSICS_2D_FLOAT_ZERO);

    TEST_CHECK_OK(ctx, world_2d_remove_body(&world, body_idx));
    TEST_CHECK_RESULT(ctx, world_2d_get_body(&world, body_idx, &retrieved), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, world_2d_add_body(&world, &body, &collider, &body_idx));
    TEST_CHECK_U32_EQ(ctx, body_idx, PHYSICS_2D_U32_ZERO);
    TEST_CHECK_OK(ctx, world_2d_cleanup(&world));
    TEST_CHECK_OK(ctx, world_2d_add_body(&world, &body, &collider, &body_idx));
    TEST_CHECK_U32_EQ(ctx, body_idx, PHYSICS_2D_U32_ZERO);
    TEST_CHECK_OK(ctx, world_2d_cleanup(&world));
}

static void test_world_raycast_and_triggers(TestCaseContext *ctx)
{
    World2D world;
    Vec2 gravity = vec2_zero();
    TEST_CHECK_OK(ctx, world_2d_init(&world, ctx->allocator, NULL, gravity));

    RigidBody2DComponent body_a;
    TEST_CHECK_OK(ctx, rigidbody_2d_init(&body_a, BODY_TYPE_2D_DYNAMIC, TEST_W2D_MASS));
    body_a.position = vec2_zero();
    body_a.entity = (EntityId){ .index = TEST_W2D_ENTITY_A, .generation = ECS_INITIAL_GENERATION };

    Collider2DComponent col_a;
    TEST_CHECK_OK(ctx, collider_2d_create_circle(&col_a, TEST_W2D_RADIUS, PHYSICS_2D_U32_ZERO, false));

    uint32_t idx_a = PHYSICS_2D_U32_ZERO;
    TEST_CHECK_OK(ctx, world_2d_add_body(&world, &body_a, &col_a, &idx_a));

    Ray3 ray = ray3_create(
        vec3_create(TEST_W2D_RAY_ORIGIN_X, PHYSICS_2D_FLOAT_ZERO, PHYSICS_2D_FLOAT_ZERO),
        vec3_create(PHYSICS_2D_FLOAT_ONE, PHYSICS_2D_FLOAT_ZERO, PHYSICS_2D_FLOAT_ZERO));

    PhysicsRayHit3D hit;
    TEST_CHECK_OK(ctx, world_2d_raycast(&world, ray, TEST_W2D_RAY_DIST, PHYSICS_LAYER_ALL, &hit));
    TEST_CHECK_TRUE(ctx, hit.has_hit);
    TEST_CHECK_U32_EQ(ctx, hit.entity.index, TEST_W2D_ENTITY_A);

    RigidBody2DComponent body_trig;
    TEST_CHECK_OK(ctx, rigidbody_2d_init(&body_trig, BODY_TYPE_2D_STATIC, PHYSICS_2D_FLOAT_ZERO));
    body_trig.position = vec2_zero();
    body_trig.entity = (EntityId){ .index = TEST_W2D_ENTITY_TRIG, .generation = ECS_INITIAL_GENERATION };

    Collider2DComponent col_trig;
    TEST_CHECK_OK(ctx, collider_2d_create_circle(&col_trig, TEST_W2D_RADIUS, PHYSICS_2D_U32_ZERO, true));

    uint32_t idx_trig = PHYSICS_2D_U32_ZERO;
    TEST_CHECK_OK(ctx, world_2d_add_body(&world, &body_trig, &col_trig, &idx_trig));

    TEST_CHECK_OK(ctx, world_2d_step(&world, TEST_W2D_DT));

    const TriggerEvent2D *triggers = NULL;
    uint32_t trigger_count = PHYSICS_2D_U32_ZERO;
    TEST_CHECK_OK(ctx, world_2d_get_triggers(&world, &triggers, &trigger_count));
    TEST_CHECK_TRUE(ctx, trigger_count > PHYSICS_2D_U32_ZERO);

    TEST_CHECK_OK(ctx, world_2d_cleanup(&world));
}

static const TestCaseDesc WORLD_2D_CASES[] = {
    { TEST_WORLD_2D_CASE_GRAVITY, test_world_lifecycle_and_gravity_step },
    { TEST_WORLD_2D_CASE_RAYCAST, test_world_raycast_and_triggers }
};

void test_world_2d_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_WORLD_2D_SUITE,
        .cases = WORLD_2D_CASES,
        .case_count = sizeof(WORLD_2D_CASES) / sizeof(WORLD_2D_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
