#include "scene/test_scene_template.h"
#include <stdalign.h>
#include "framework/test_assertions.h"
#include "math/transform3d.h"
#include "scene/scene_defs.h"
#include "scene/scene_template.h"
#include "scene/test_scene_template_defs.h"

static EngineResult setup_template_world(
    Allocator *allocator,
    EcsWorld *world,
    ComponentTypeId *out_transform_id,
    ComponentTypeId *out_hier_id)
{
    EngineResult res = ecs_world_init(world, allocator, TEST_SCN_TPL_INITIAL_CAP);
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

static void test_scene_template_empty(TestCaseContext *ctx)
{
    EcsWorld world;
    ComponentTypeId t_id = 0U;
    ComponentTypeId h_id = 0U;
    EngineResult res = setup_template_world(ctx->allocator, &world, &t_id, &h_id);
    TEST_CHECK_OK(ctx, res);

    size_t count = 0U;
    res = scene_template_generate(&world, t_id, h_id, SCENE_TEMPLATE_EMPTY, &count);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_SIZE_EQ(ctx, count, TEST_SCN_TPL_EMPTY_COUNT);

    ecs_world_cleanup(&world);
}

static void test_scene_template_2d_topdown(TestCaseContext *ctx)
{
    EcsWorld world;
    ComponentTypeId t_id = 0U;
    ComponentTypeId h_id = 0U;
    EngineResult res = setup_template_world(ctx->allocator, &world, &t_id, &h_id);
    TEST_CHECK_OK(ctx, res);

    size_t count = 0U;
    res = scene_template_generate(&world, t_id, h_id, SCENE_TEMPLATE_2D_TOPDOWN, &count);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_SIZE_EQ(ctx, count, TEST_SCN_TPL_TOPDOWN_COUNT);

    ecs_world_cleanup(&world);
}

static void test_scene_template_2d_platformer(TestCaseContext *ctx)
{
    EcsWorld world;
    ComponentTypeId t_id = 0U;
    ComponentTypeId h_id = 0U;
    EngineResult res = setup_template_world(ctx->allocator, &world, &t_id, &h_id);
    TEST_CHECK_OK(ctx, res);

    size_t count = 0U;
    res = scene_template_generate(&world, t_id, h_id, SCENE_TEMPLATE_2D_PLATFORMER, &count);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_SIZE_EQ(ctx, count, TEST_SCN_TPL_PLATFORMER_COUNT);

    ecs_world_cleanup(&world);
}

static void test_scene_template_3d_sandbox(TestCaseContext *ctx)
{
    EcsWorld world;
    ComponentTypeId t_id = 0U;
    ComponentTypeId h_id = 0U;
    EngineResult res = setup_template_world(ctx->allocator, &world, &t_id, &h_id);
    TEST_CHECK_OK(ctx, res);

    size_t count = 0U;
    res = scene_template_generate(&world, t_id, h_id, SCENE_TEMPLATE_3D_SANDBOX, &count);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_SIZE_EQ(ctx, count, TEST_SCN_TPL_SANDBOX_COUNT);

    ecs_world_cleanup(&world);
}

static void test_scene_template_invalid_arguments(TestCaseContext *ctx)
{
    EcsWorld world;
    ComponentTypeId t_id = 0U;
    ComponentTypeId h_id = 0U;
    EngineResult res = setup_template_world(ctx->allocator, &world, &t_id, &h_id);
    TEST_CHECK_OK(ctx, res);

    size_t count = 0U;
    TEST_CHECK_RESULT(ctx, scene_template_generate(NULL, t_id, h_id, SCENE_TEMPLATE_EMPTY, &count), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, scene_template_generate(&world, t_id, h_id, SCENE_TEMPLATE_EMPTY, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, scene_template_generate(&world, t_id, h_id, TEST_SCN_TPL_INVALID_TYPE, &count), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    ecs_world_cleanup(&world);
}

static const TestCaseDesc TEMPLATE_TEST_CASES[] = {
    { TEST_CASE_SCN_TPL_EMPTY, test_scene_template_empty },
    { TEST_CASE_SCN_TPL_TOPDOWN, test_scene_template_2d_topdown },
    { TEST_CASE_SCN_TPL_PLATFORMER, test_scene_template_2d_platformer },
    { TEST_CASE_SCN_TPL_SANDBOX, test_scene_template_3d_sandbox },
    { TEST_CASE_SCN_TPL_INVALID, test_scene_template_invalid_arguments }
};

void test_scene_template_register_suite(TestRunner *runner)
{
    const TestSuiteDesc suite = {
        .suite_name = TEST_SCENE_TEMPLATE_SUITE_NAME,
        .cases = TEMPLATE_TEST_CASES,
        .case_count = (size_t)(sizeof(TEMPLATE_TEST_CASES) / sizeof(TEMPLATE_TEST_CASES[0]))
    };
    test_runner_register_suite(runner, &suite);
}
