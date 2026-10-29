#include "scene/test_scene_commands.h"
#include <stdalign.h>
#include "framework/test_assertions.h"
#include "math/quat.h"
#include "math/transform3d.h"
#include "math/vec3.h"
#include "scene/scene_commands.h"
#include "scene/scene_defs.h"
#include "scene/test_scene_commands_defs.h"

static EngineResult setup_test_world(
    Allocator *allocator,
    EcsWorld *world,
    ComponentTypeId *out_transform_id,
    ComponentTypeId *out_hier_id)
{
    EngineResult res = ecs_world_init(world, allocator, TEST_SCN_CMD_INITIAL_CAP);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }

    ComponentDescriptor t_desc = {
        .size = sizeof(Transform3D),
        .alignment = alignof(Transform3D)
    };
    res = ecs_world_register_component(world, &t_desc, out_transform_id);
    if (res != ENGINE_RESULT_OK) {
        ecs_world_cleanup(world);
        return res;
    }

    ComponentDescriptor h_desc = {
        .size = sizeof(HierarchyComponent),
        .alignment = alignof(HierarchyComponent)
    };
    res = ecs_world_register_component(world, &h_desc, out_hier_id);
    if (res != ENGINE_RESULT_OK) {
        ecs_world_cleanup(world);
        return res;
    }

    return ENGINE_RESULT_OK;
}

static void test_scene_cmd_spawn_and_despawn(TestCaseContext *ctx)
{
    EcsWorld world;
    ComponentTypeId t_id = 0U;
    ComponentTypeId h_id = 0U;
    EngineResult res = setup_test_world(ctx->allocator, &world, &t_id, &h_id);
    TEST_CHECK_OK(ctx, res);

    EntityId ent = ENTITY_ID_INVALID;
    res = scene_cmd_spawn_entity(&world, t_id, NULL, &ent);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, entity_id_is_valid(ent));
    TEST_CHECK_TRUE(ctx, ecs_world_is_alive(&world, ent));

    res = scene_cmd_despawn_entity(&world, ent);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FALSE(ctx, ecs_world_is_alive(&world, ent));

    ecs_world_cleanup(&world);
}

static void test_scene_cmd_set_transform(TestCaseContext *ctx)
{
    EcsWorld world;
    ComponentTypeId t_id = 0U;
    ComponentTypeId h_id = 0U;
    EngineResult res = setup_test_world(ctx->allocator, &world, &t_id, &h_id);
    TEST_CHECK_OK(ctx, res);

    EntityId ent = ENTITY_ID_INVALID;
    res = scene_cmd_spawn_entity(&world, t_id, NULL, &ent);
    TEST_CHECK_OK(ctx, res);

    Transform3D new_t = transform3d_create(
        vec3_create(TEST_SCN_F_TEN, TEST_SCN_F_TWENTY, TEST_SCN_F_THIRTY),
        quat_identity(),
        vec3_create(TEST_SCN_F_TWO, TEST_SCN_F_TWO, TEST_SCN_F_TWO));

    Transform3D old_t = transform3d_identity();
    res = scene_cmd_set_transform(&world, t_id, ent, &new_t, &old_t);
    TEST_CHECK_OK(ctx, res);

    const Transform3D *cur_t = (const Transform3D *)ecs_world_get(&world, ent, t_id);
    TEST_CHECK_NOT_NULL(ctx, cur_t);
    TEST_CHECK_FLOAT_NEAR(ctx, cur_t->position.x, TEST_SCN_F_TEN, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, cur_t->position.y, TEST_SCN_F_TWENTY, MATH_EPSILON_F32);

    ecs_world_cleanup(&world);
}

static void test_scene_cmd_reparent(TestCaseContext *ctx)
{
    EcsWorld world;
    ComponentTypeId t_id = 0U;
    ComponentTypeId h_id = 0U;
    EngineResult res = setup_test_world(ctx->allocator, &world, &t_id, &h_id);
    TEST_CHECK_OK(ctx, res);

    EntityId p = ENTITY_ID_INVALID;
    EntityId c = ENTITY_ID_INVALID;
    TEST_CHECK_OK(ctx, scene_cmd_spawn_entity(&world, t_id, NULL, &p));
    TEST_CHECK_OK(ctx, scene_cmd_spawn_entity(&world, t_id, NULL, &c));

    EntityId old_p = ENTITY_ID_INVALID;
    res = scene_cmd_reparent(&world, h_id, c, p, &old_p);
    TEST_CHECK_OK(ctx, res);

    const HierarchyComponent *c_hier = (const HierarchyComponent *)ecs_world_get(&world, c, h_id);
    TEST_CHECK_NOT_NULL(ctx, c_hier);
    TEST_CHECK_TRUE(ctx, entity_id_equal(c_hier->parent, p));

    res = scene_cmd_reparent(&world, h_id, c, ENTITY_ID_INVALID, &old_p);
    TEST_CHECK_OK(ctx, res);

    ecs_world_cleanup(&world);
}

static void test_scene_cmd_duplicate(TestCaseContext *ctx)
{
    EcsWorld world;
    ComponentTypeId t_id = 0U;
    ComponentTypeId h_id = 0U;
    EngineResult res = setup_test_world(ctx->allocator, &world, &t_id, &h_id);
    TEST_CHECK_OK(ctx, res);

    EntityId src = ENTITY_ID_INVALID;
    Transform3D src_t = transform3d_create(
        vec3_create(TEST_SCN_F_TEN, TEST_SCN_F_TWENTY, TEST_SCN_F_THIRTY),
        quat_identity(),
        vec3_create(TEST_SCN_F_TWO, TEST_SCN_F_TWO, TEST_SCN_F_TWO));
    TEST_CHECK_OK(ctx, scene_cmd_spawn_entity(&world, t_id, &src_t, &src));

    EntityId dup = ENTITY_ID_INVALID;
    res = scene_cmd_duplicate(&world, t_id, h_id, src, &dup);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, entity_id_is_valid(dup));
    TEST_CHECK_FALSE(ctx, entity_id_equal(src, dup));

    const Transform3D *dup_t = (const Transform3D *)ecs_world_get(&world, dup, t_id);
    TEST_CHECK_NOT_NULL(ctx, dup_t);
    TEST_CHECK_FLOAT_NEAR(ctx, dup_t->position.x, TEST_SCN_F_TEN, MATH_EPSILON_F32);

    ecs_world_cleanup(&world);
}

static void test_scene_cmd_invalid_arguments(TestCaseContext *ctx)
{
    EcsWorld world;
    ComponentTypeId t_id = 0U;
    ComponentTypeId h_id = 0U;
    EngineResult res = setup_test_world(ctx->allocator, &world, &t_id, &h_id);
    TEST_CHECK_OK(ctx, res);

    EntityId ent = ENTITY_ID_INVALID;
    Transform3D t = transform3d_identity();

    TEST_CHECK_RESULT(ctx, scene_cmd_spawn_entity(NULL, t_id, &t, &ent), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, scene_cmd_spawn_entity(&world, t_id, &t, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, scene_cmd_despawn_entity(NULL, ent), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, scene_cmd_despawn_entity(&world, ENTITY_ID_INVALID), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, scene_cmd_set_transform(NULL, t_id, ent, &t, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, scene_cmd_set_transform(&world, t_id, ENTITY_ID_INVALID, &t, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, scene_cmd_set_transform(&world, t_id, ent, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, scene_cmd_reparent(NULL, h_id, ent, ent, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, scene_cmd_reparent(&world, h_id, ENTITY_ID_INVALID, ent, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, scene_cmd_duplicate(NULL, t_id, h_id, ent, &ent), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, scene_cmd_duplicate(&world, t_id, h_id, ENTITY_ID_INVALID, &ent), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    ecs_world_cleanup(&world);
}

static const TestCaseDesc COMMANDS_TEST_CASES[] = {
    { TEST_CASE_SCN_CMD_SPAWN_DESPAWN, test_scene_cmd_spawn_and_despawn },
    { TEST_CASE_SCN_CMD_TRANSFORM, test_scene_cmd_set_transform },
    { TEST_CASE_SCN_CMD_REPARENT, test_scene_cmd_reparent },
    { TEST_CASE_SCN_CMD_DUPLICATE, test_scene_cmd_duplicate },
    { TEST_CASE_SCN_CMD_INVALID, test_scene_cmd_invalid_arguments }
};

void test_scene_commands_register_suite(TestRunner *runner)
{
    const TestSuiteDesc suite = {
        .suite_name = TEST_SCENE_COMMANDS_SUITE_NAME,
        .cases = COMMANDS_TEST_CASES,
        .case_count = (size_t)(sizeof(COMMANDS_TEST_CASES) / sizeof(COMMANDS_TEST_CASES[0]))
    };
    test_runner_register_suite(runner, &suite);
}
