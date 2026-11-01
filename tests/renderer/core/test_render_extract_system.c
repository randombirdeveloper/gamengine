#include "renderer/core/test_render_extract_system.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "renderer/core/render_extract_system.h"
#include "renderer/core/test_render_extract_system_defs.h"

static void test_render_extract_system_guards_fn(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, render_extract_system_sprites(NULL, TEST_RENDER_EXTRACT_TYPE_ZERO, TEST_RENDER_EXTRACT_TYPE_ZERO, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, render_extract_system_meshes(NULL, TEST_RENDER_EXTRACT_TYPE_ZERO, TEST_RENDER_EXTRACT_TYPE_ZERO, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_render_extract_system_sprites_fn(TestCaseContext *ctx)
{
    EcsWorld ecs;
    TEST_CHECK_OK(ctx, ecs_world_init(&ecs, ctx->allocator, TEST_RENDER_EXTRACT_CAPACITY));

    ComponentDescriptor tf_desc = {
        .name = TEST_RENDER_EXTRACT_TF_NAME,
        .size = sizeof(Transform3D),
        .alignment = _Alignof(Transform3D)
    };
    ComponentTypeId tf_type = TEST_RENDER_EXTRACT_TYPE_ZERO;
    TEST_CHECK_OK(ctx, ecs_world_register_component(&ecs, &tf_desc, &tf_type));

    ComponentDescriptor sp_desc = {
        .name = TEST_RENDER_EXTRACT_SP_NAME,
        .size = sizeof(Sprite2DComponent),
        .alignment = _Alignof(Sprite2DComponent)
    };
    ComponentTypeId sp_type = TEST_RENDER_EXTRACT_TYPE_ONE;
    TEST_CHECK_OK(ctx, ecs_world_register_component(&ecs, &sp_desc, &sp_type));

    EntityId ent;
    TEST_CHECK_OK(ctx, ecs_world_spawn(&ecs, &ent));
    Transform3D tf = transform3d_identity();
    TEST_CHECK_OK(ctx, ecs_world_attach(&ecs, ent, tf_type, &tf));

    Sprite2DComponent sp;
    memset(&sp, 0, sizeof(sp));
    sp.visible = true;
    TEST_CHECK_OK(ctx, ecs_world_attach(&ecs, ent, sp_type, &sp));

    SpriteBatchPass pass = {0};
    pass.max_sprites = TEST_RENDER_EXTRACT_MAX_ITEMS;
    SpriteBatchItem items[TEST_RENDER_EXTRACT_MAX_ITEMS];
    pass.staged_items = items;
    TEST_CHECK_OK(ctx, render_extract_system_sprites(&ecs, tf_type, sp_type, &pass));
    TEST_CHECK_OK(ctx, render_extract_system_sprites_interpolated(&ecs, tf_type, sp_type, NULL, RENDER_EXTRACT_ALPHA_DEFAULT, &pass));
    TEST_CHECK_TRUE(ctx, pass.staged_count > TEST_RENDER_EXTRACT_STAGED_ZERO);

    ecs_world_cleanup(&ecs);
}

static void test_render_extract_system_meshes_fn(TestCaseContext *ctx)
{
    EcsWorld ecs;
    TEST_CHECK_OK(ctx, ecs_world_init(&ecs, ctx->allocator, TEST_RENDER_EXTRACT_CAPACITY));

    ComponentDescriptor tf_desc = {
        .name = TEST_RENDER_EXTRACT_TF_NAME,
        .size = sizeof(Transform3D),
        .alignment = _Alignof(Transform3D)
    };
    ComponentTypeId tf_type = TEST_RENDER_EXTRACT_TYPE_ZERO;
    TEST_CHECK_OK(ctx, ecs_world_register_component(&ecs, &tf_desc, &tf_type));

    ComponentDescriptor mesh_desc = {
        .name = TEST_RENDER_EXTRACT_MESH_NAME,
        .size = sizeof(StaticMesh3DComponent),
        .alignment = _Alignof(StaticMesh3DComponent)
    };
    ComponentTypeId mesh_type = TEST_RENDER_EXTRACT_TYPE_ONE;
    TEST_CHECK_OK(ctx, ecs_world_register_component(&ecs, &mesh_desc, &mesh_type));

    EntityId ent;
    TEST_CHECK_OK(ctx, ecs_world_spawn(&ecs, &ent));
    Transform3D tf = transform3d_identity();
    TEST_CHECK_OK(ctx, ecs_world_attach(&ecs, ent, tf_type, &tf));

    StaticMesh3DComponent mesh;
    memset(&mesh, 0, sizeof(mesh));
    mesh.visible = true;
    TEST_CHECK_OK(ctx, ecs_world_attach(&ecs, ent, mesh_type, &mesh));

    ForwardLitPass pass = {0};
    TEST_CHECK_OK(ctx, render_extract_system_meshes(&ecs, tf_type, mesh_type, &pass));
    TEST_CHECK_OK(ctx, render_extract_system_meshes_interpolated(&ecs, tf_type, mesh_type, NULL, RENDER_EXTRACT_ALPHA_DEFAULT, &pass));
    TEST_CHECK_TRUE(ctx, pass.staged_mesh_count > TEST_RENDER_EXTRACT_STAGED_ZERO);

    ecs_world_cleanup(&ecs);
}

static const TestCaseDesc EXTRACT_CASES[] = {
    { TEST_RENDER_EXTRACT_CASE_GUARDS, test_render_extract_system_guards_fn },
    { TEST_RENDER_EXTRACT_CASE_SPRITES, test_render_extract_system_sprites_fn },
    { TEST_RENDER_EXTRACT_CASE_MESHES, test_render_extract_system_meshes_fn }
};

void test_render_extract_system_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_RENDER_EXTRACT_SUITE_NAME;
    suite.cases = EXTRACT_CASES;
    suite.case_count = sizeof(EXTRACT_CASES) / sizeof(EXTRACT_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
