#include "gameplay/test_gameplay_api.h"
#include <string.h>
#include "core/core_defs.h"
#include "ecs/ecs_world.h"
#include "framework/test_assertions.h"
#include "gameplay/gameplay_api.h"
#include "gameplay/test_gameplay_api_defs.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"

static void test_gameplay_api_transforms(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    EcsWorld world = {0};
    TEST_CHECK_OK(ctx, ecs_world_init(&world, tracked, 16));

    ComponentDescriptor desc = {0};
    desc.name = "Transform3D";
    desc.size = sizeof(Transform3D);
    desc.alignment = _Alignof(Transform3D);

    ComponentTypeId tf_type = 0;
    TEST_CHECK_OK(ctx, ecs_world_register_component(&world, &desc, &tf_type));

    EntityId ent = {0};
    TEST_CHECK_OK(ctx, ecs_world_spawn(&world, &ent));

    Transform3D initial_tf = {0};
    initial_tf.scale = (Vec3){ 1.0f, 1.0f, 1.0f };
    TEST_CHECK_OK(ctx, ecs_world_attach(&world, ent, tf_type, &initial_tf));

    Vec3 new_pos = { TEST_GAMEPLAY_POS_X, TEST_GAMEPLAY_POS_Y, TEST_GAMEPLAY_POS_Z };
    TEST_CHECK_OK(ctx, gameplay_entity_set_position(&world, tf_type, ent, new_pos));

    Vec3 read_pos = {0};
    TEST_CHECK_OK(ctx, gameplay_entity_get_position(&world, tf_type, ent, &read_pos));
    TEST_CHECK_FLOAT_NEAR(ctx, read_pos.x, TEST_GAMEPLAY_POS_X, 0.001f);
    TEST_CHECK_FLOAT_NEAR(ctx, read_pos.y, TEST_GAMEPLAY_POS_Y, 0.001f);
    TEST_CHECK_FLOAT_NEAR(ctx, read_pos.z, TEST_GAMEPLAY_POS_Z, 0.001f);

    Vec3 delta = { TEST_GAMEPLAY_DELTA_X, TEST_GAMEPLAY_DELTA_Y, 0.0f };
    TEST_CHECK_OK(ctx, gameplay_entity_translate(&world, tf_type, ent, delta));

    TEST_CHECK_OK(ctx, gameplay_entity_get_position(&world, tf_type, ent, &read_pos));
    TEST_CHECK_FLOAT_NEAR(ctx, read_pos.x, TEST_GAMEPLAY_POS_X + TEST_GAMEPLAY_DELTA_X, 0.001f);
    TEST_CHECK_FLOAT_NEAR(ctx, read_pos.y, TEST_GAMEPLAY_POS_Y + TEST_GAMEPLAY_DELTA_Y, 0.001f);

    float d = gameplay_distance((Vec3){ 0.0f, 0.0f, 0.0f }, (Vec3){ 3.0f, 4.0f, 0.0f });
    TEST_CHECK_FLOAT_NEAR(ctx, d, 5.0f, 0.001f);

    ecs_world_cleanup(&world);
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_gameplay_api_raycast(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    EcsWorld world = {0};
    TEST_CHECK_OK(ctx, ecs_world_init(&world, tracked, 16));

    ComponentDescriptor desc = {0};
    desc.name = "Transform3D";
    desc.size = sizeof(Transform3D);
    desc.alignment = _Alignof(Transform3D);

    ComponentTypeId tf_type = 0;
    TEST_CHECK_OK(ctx, ecs_world_register_component(&world, &desc, &tf_type));

    EntityId ent = {0};
    TEST_CHECK_OK(ctx, ecs_world_spawn(&world, &ent));

    Transform3D tf = {0};
    tf.position = (Vec3){ 0.0f, 0.0f, 10.0f };
    tf.scale = (Vec3){ 1.0f, 1.0f, 1.0f };
    TEST_CHECK_OK(ctx, ecs_world_attach(&world, ent, tf_type, &tf));

    GameplayRaycastResult hit_result = {0};
    Vec3 ray_origin = { 0.0f, 0.0f, 0.0f };
    Vec3 ray_dir = { 0.0f, 0.0f, 1.0f };

    TEST_CHECK_OK(ctx, gameplay_raycast_simple(&world, tf_type, ray_origin, ray_dir, 100.0f, &hit_result));
    TEST_CHECK_TRUE(ctx, hit_result.has_hit);
    TEST_CHECK_TRUE(ctx, entity_id_equal(hit_result.entity, ent));
    TEST_CHECK_FLOAT_NEAR(ctx, hit_result.distance, 10.0f, 0.01f);

    Vec3 miss_dir = { 1.0f, 0.0f, 0.0f };
    TEST_CHECK_OK(ctx, gameplay_raycast_simple(&world, tf_type, ray_origin, miss_dir, 100.0f, &hit_result));
    TEST_CHECK_TRUE(ctx, !hit_result.has_hit);

    ecs_world_cleanup(&world);
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_gameplay_api_guards(TestCaseContext *ctx)
{
    Vec3 pos = {0};
    GameplayRaycastResult res = {0};
    EntityId invalid_ent = ENTITY_ID_INVALID;

    TEST_CHECK_RESULT(ctx, gameplay_entity_set_position(NULL, 0, invalid_ent, pos), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, gameplay_entity_get_position(NULL, 0, invalid_ent, &pos), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, gameplay_entity_translate(NULL, 0, invalid_ent, pos), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, gameplay_raycast_simple(NULL, 0, pos, pos, 10.0f, &res), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc GAMEPLAY_API_CASES[] = {
    { TEST_GAMEPLAY_API_CASE_TRANSFORMS, test_gameplay_api_transforms },
    { TEST_GAMEPLAY_API_CASE_RAYCAST, test_gameplay_api_raycast },
    { TEST_GAMEPLAY_API_CASE_GUARDS, test_gameplay_api_guards }
};

void test_gameplay_api_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_GAMEPLAY_API_SUITE_NAME;
    suite.cases = GAMEPLAY_API_CASES;
    suite.case_count = sizeof(GAMEPLAY_API_CASES) / sizeof(GAMEPLAY_API_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
