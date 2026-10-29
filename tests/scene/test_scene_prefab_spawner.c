#include "scene/test_scene_prefab_spawner.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "math/quat.h"
#include "math/transform3d.h"
#include "scene/scene_prefab_spawner.h"
#include "scene/test_scene_prefab_spawner_defs.h"

static void test_prefab_spawner_guards_fn(TestCaseContext *ctx)
{
    EntityId ent;
    PrefabSpawnDesc desc;
    memset(&desc, PREFAB_SPAWNER_MEMSET_ZERO, sizeof(PrefabSpawnDesc));
    TEST_CHECK_RESULT(ctx, scene_prefab_spawner_spawn(NULL, TEST_PREFAB_SPAWNER_TYPE_ZERO, TEST_PREFAB_SPAWNER_TYPE_ZERO, TEST_PREFAB_SPAWNER_TYPE_ZERO, &desc, &ent), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, scene_prefab_spawner_spawn_batch(NULL, TEST_PREFAB_SPAWNER_TYPE_ZERO, TEST_PREFAB_SPAWNER_TYPE_ZERO, TEST_PREFAB_SPAWNER_TYPE_ZERO, &desc, COUNT_ONE, &ent), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_prefab_spawner_spawn_fn(TestCaseContext *ctx)
{
    EcsWorld ecs;
    TEST_CHECK_OK(ctx, ecs_world_init(&ecs, ctx->allocator, TEST_PREFAB_SPAWNER_CAPACITY));

    ComponentDescriptor tf_desc = {
        .name = TEST_PREFAB_SPAWNER_NAME_TF,
        .size = sizeof(Transform3D),
        .alignment = _Alignof(Transform3D)
    };
    ComponentTypeId tf_type = TEST_PREFAB_SPAWNER_TYPE_ZERO;
    TEST_CHECK_OK(ctx, ecs_world_register_component(&ecs, &tf_desc, &tf_type));

    ComponentDescriptor sp_desc = {
        .name = TEST_PREFAB_SPAWNER_NAME_SP,
        .size = sizeof(Sprite2DComponent),
        .alignment = _Alignof(Sprite2DComponent)
    };
    ComponentTypeId sp_type = TEST_PREFAB_SPAWNER_TYPE_ONE;
    TEST_CHECK_OK(ctx, ecs_world_register_component(&ecs, &sp_desc, &sp_type));

    ComponentDescriptor mesh_desc = {
        .name = TEST_PREFAB_SPAWNER_NAME_MESH,
        .size = sizeof(StaticMesh3DComponent),
        .alignment = _Alignof(StaticMesh3DComponent)
    };
    ComponentTypeId mesh_type = TEST_PREFAB_SPAWNER_TYPE_TWO;
    TEST_CHECK_OK(ctx, ecs_world_register_component(&ecs, &mesh_desc, &mesh_type));

    PrefabSpawnDesc desc;
    memset(&desc, PREFAB_SPAWNER_MEMSET_ZERO, sizeof(PrefabSpawnDesc));
    desc.position = vec3_create(TEST_PREFAB_SPAWNER_POS_X, TEST_PREFAB_SPAWNER_POS_Y, TEST_PREFAB_SPAWNER_POS_Z);
    desc.rotation = quat_identity();
    desc.scale = vec3_one();
    desc.has_sprite = true;
    desc.has_mesh = true;

    EntityId ent;
    TEST_CHECK_OK(ctx, scene_prefab_spawner_spawn(&ecs, tf_type, sp_type, mesh_type, &desc, &ent));
    TEST_CHECK_TRUE(ctx, ecs_world_is_alive(&ecs, ent));
    TEST_CHECK_TRUE(ctx, ecs_world_has(&ecs, ent, tf_type));
    TEST_CHECK_TRUE(ctx, ecs_world_has(&ecs, ent, sp_type));
    TEST_CHECK_TRUE(ctx, ecs_world_has(&ecs, ent, mesh_type));

    const Transform3D *got_tf = (const Transform3D *)ecs_world_get(&ecs, ent, tf_type);
    TEST_CHECK_NOT_NULL(ctx, got_tf);
    TEST_CHECK_FLOAT_NEAR(ctx, got_tf->position.x, TEST_PREFAB_SPAWNER_POS_X, MATH_EPSILON_F32);

    PrefabSpawnDesc batch_descs[TEST_PREFAB_SPAWNER_BATCH_COUNT];
    batch_descs[INDEX_FIRST] = desc;
    batch_descs[INDEX_STEP] = desc;
    EntityId batch_ents[TEST_PREFAB_SPAWNER_BATCH_COUNT];
    TEST_CHECK_OK(ctx, scene_prefab_spawner_spawn_batch(&ecs, tf_type, sp_type, mesh_type, batch_descs, TEST_PREFAB_SPAWNER_BATCH_COUNT, batch_ents));
    TEST_CHECK_TRUE(ctx, ecs_world_is_alive(&ecs, batch_ents[INDEX_FIRST]));

    ecs_world_cleanup(&ecs);
}

static const TestCaseDesc k_prefab_cases[] = {
    {TEST_PREFAB_SPAWNER_CASE_GUARDS, test_prefab_spawner_guards_fn},
    {TEST_PREFAB_SPAWNER_CASE_SPAWN, test_prefab_spawner_spawn_fn}
};

void test_scene_prefab_spawner_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_PREFAB_SPAWNER_SUITE_NAME;
    suite.cases = k_prefab_cases;
    suite.case_count = sizeof(k_prefab_cases) / sizeof(k_prefab_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
