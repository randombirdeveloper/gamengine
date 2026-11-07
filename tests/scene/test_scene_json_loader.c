#include "scene/test_scene_json_loader.h"
#include <stdalign.h>
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "math/transform3d.h"
#include "physics/physics_2d/collider_2d_component.h"
#include "renderer/core/camera_defs.h"
#include "renderer/passes_2d/sprite_component.h"
#include "scene/property_reflection.h"
#include "scene/scene_json_loader.h"
#include "scene/scene_json_writer.h"
#include "scene/test_scene_json_loader_defs.h"
#include "vfs/vfs_backend_mock.h"
#include "vfs/vfs_context.h"

static EngineResult setup_test_ecs_world(
    Allocator *allocator,
    EcsWorld *world,
    ComponentTypeId *out_transform_id,
    ComponentTypeId *out_sprite_id)
{
    EngineResult res = ecs_world_init(world, allocator, TEST_SCN_JSON_INITIAL_CAP);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    ComponentDescriptor t_desc = {
        .name = "Transform3D",
        .size = sizeof(Transform3D),
        .alignment = alignof(Transform3D)
    };
    res = ecs_world_register_component(world, &t_desc, out_transform_id);
    if (res != ENGINE_RESULT_OK) {
        ecs_world_cleanup(world);
        return res;
    }
    ComponentDescriptor s_desc = {
        .name = "Sprite2DComponent",
        .size = sizeof(Sprite2DComponent),
        .alignment = alignof(Sprite2DComponent)
    };
    res = ecs_world_register_component(world, &s_desc, out_sprite_id);
    if (res != ENGINE_RESULT_OK) {
        ecs_world_cleanup(world);
        return res;
    }
    ComponentTypeId rb_id = 0U;
    ComponentDescriptor rb_desc = {
        .name = SCENE_JSON_COMP_RB2D,
        .size = sizeof(RigidBody2DComponent),
        .alignment = alignof(RigidBody2DComponent)
    };
    res = ecs_world_register_component(world, &rb_desc, &rb_id);
    if (res != ENGINE_RESULT_OK) {
        ecs_world_cleanup(world);
        return res;
    }
    ComponentTypeId col_id = 0U;
    ComponentDescriptor col_desc = {
        .name = SCENE_JSON_COMP_COL2D,
        .size = sizeof(Collider2DComponent),
        .alignment = alignof(Collider2DComponent)
    };
    res = ecs_world_register_component(world, &col_desc, &col_id);
    if (res != ENGINE_RESULT_OK) {
        ecs_world_cleanup(world);
        return res;
    }
    ComponentTypeId cam_id = 0U;
    ComponentDescriptor cam_desc = {
        .name = SCENE_JSON_COMP_CAMERA,
        .size = sizeof(CameraComponent),
        .alignment = alignof(CameraComponent)
    };
    res = ecs_world_register_component(world, &cam_desc, &cam_id);
    if (res != ENGINE_RESULT_OK) {
        ecs_world_cleanup(world);
        return res;
    }
    return ENGINE_RESULT_OK;
}

static void test_scene_json_loader_invalid_args(TestCaseContext *ctx)
{
    EcsWorld world = {0};
    ComponentTypeId tf_id = 0U;
    ComponentTypeId sp_id = 0U;
    EngineResult res = setup_test_ecs_world(ctx->allocator, &world, &tf_id, &sp_id);
    TEST_CHECK_OK(ctx, res);

    TEST_CHECK_TRUE(ctx, scene_json_loader_populate_ecs(NULL, tf_id, sp_id, TEST_SCN_JSON_EMPTY_ENTITIES, strlen(TEST_SCN_JSON_EMPTY_ENTITIES)) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(ctx, scene_json_loader_populate_ecs(&world, tf_id, sp_id, NULL, strlen(TEST_SCN_JSON_EMPTY_ENTITIES)) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(ctx, scene_json_loader_populate_ecs(&world, tf_id, sp_id, TEST_SCN_JSON_EMPTY_ENTITIES, SCENE_JSON_ZERO_SZ) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    VfsContext vfs = {0};
    StringView uri = string_view_from_cstr(TEST_SCN_JSON_VFS_FILE_PATH);
    TEST_CHECK_TRUE(ctx, scene_json_loader_load_vfs(NULL, tf_id, sp_id, &vfs, uri, ctx->allocator) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(ctx, scene_json_loader_load_vfs(&world, tf_id, sp_id, NULL, uri, ctx->allocator) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(ctx, scene_json_loader_load_vfs(&world, tf_id, sp_id, &vfs, uri, NULL) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    ecs_world_cleanup(&world);
}

static void test_scene_json_loader_empty(TestCaseContext *ctx)
{
    EcsWorld world = {0};
    ComponentTypeId tf_id = 0U;
    ComponentTypeId sp_id = 0U;
    EngineResult res = setup_test_ecs_world(ctx->allocator, &world, &tf_id, &sp_id);
    TEST_CHECK_OK(ctx, res);

    const char *empty_json = TEST_SCN_JSON_EMPTY_ENTITIES;
    res = scene_json_loader_populate_ecs(&world, tf_id, sp_id, empty_json, strlen(empty_json));
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_SIZE_EQ(ctx, world.entity_pool.active_count, SCENE_JSON_ZERO_SZ);

    ecs_world_cleanup(&world);
}

static void test_scene_json_loader_entities(TestCaseContext *ctx)
{
    EcsWorld world = {0};
    ComponentTypeId tf_id = 0U;
    ComponentTypeId sp_id = 0U;
    EngineResult res = setup_test_ecs_world(ctx->allocator, &world, &tf_id, &sp_id);
    TEST_CHECK_OK(ctx, res);

    const char *sample_json = TEST_SCN_JSON_SAMPLE_ENTITIES;
    res = scene_json_loader_populate_ecs(&world, tf_id, sp_id, sample_json, strlen(sample_json));
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_SIZE_EQ(ctx, world.entity_pool.active_count, TEST_SCN_JSON_EXPECTED_COUNT);

    ecs_world_cleanup(&world);
}

static void test_scene_json_loader_vfs(TestCaseContext *ctx)
{
    EcsWorld world = {0};
    ComponentTypeId tf_id = 0U;
    ComponentTypeId sp_id = 0U;
    EngineResult res = setup_test_ecs_world(ctx->allocator, &world, &tf_id, &sp_id);
    TEST_CHECK_OK(ctx, res);

    VfsContext vfs = {0};
    res = vfs_context_create(ctx->allocator, &vfs);
    TEST_CHECK_OK(ctx, res);

    VfsBackendMock *mock = NULL;
    res = vfs_backend_mock_create(ctx->allocator, false, &mock);
    TEST_CHECK_OK(ctx, res);

    res = vfs_context_mount(&vfs, string_view_from_cstr("memory"), 0U, vfs_backend_mock_as_backend(mock), true);
    TEST_CHECK_OK(ctx, res);

    const char *sample_json = TEST_SCN_JSON_SAMPLE_ENTITIES;
    size_t sample_len = strlen(sample_json);
    ByteSpan span = byte_span_from_parts((const uint8_t *)sample_json, sample_len);
    res = vfs_context_write_atomic(&vfs, string_view_from_cstr(TEST_SCN_JSON_VFS_FILE_PATH), span);
    TEST_CHECK_OK(ctx, res);

    res = scene_json_loader_load_vfs(&world, tf_id, sp_id, &vfs, string_view_from_cstr(TEST_SCN_JSON_VFS_FILE_PATH), ctx->allocator);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_SIZE_EQ(ctx, world.entity_pool.active_count, TEST_SCN_JSON_EXPECTED_COUNT);

    engine_result_ignore(vfs_context_destroy(&vfs));
    ecs_world_cleanup(&world);
}

static void test_scene_json_loader_nested(TestCaseContext *ctx)
{
    EcsWorld world = {0};
    ComponentTypeId tf_id = 0U, sp_id = 0U;
    TEST_CHECK_OK(ctx, setup_test_ecs_world(ctx->allocator, &world, &tf_id, &sp_id));
    TEST_CHECK_OK(ctx, scene_json_loader_populate_ecs(&world, tf_id, sp_id, TEST_SCN_JSON_NESTED, strlen(TEST_SCN_JSON_NESTED)));
    TEST_CHECK_SIZE_EQ(ctx, world.entity_pool.active_count, TEST_SCN_JSON_NESTED_COUNT);
    const EcsSparseSet *transforms = ecs_world_get_sparse_set(&world, tf_id);
    const Transform3D *child = (const Transform3D *)ecs_world_get(&world, transforms->dense_entities[TEST_SCN_JSON_CHILD_INDEX], tf_id);
    TEST_CHECK_TRUE(ctx, child != NULL);
    TEST_CHECK_FLOAT_NEAR(ctx, child->position.x, TEST_SCN_JSON_CHILD_WORLD_X, TEST_SCN_JSON_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, child->position.y, TEST_SCN_JSON_CHILD_WORLD_Y, TEST_SCN_JSON_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, child->position.z, TEST_SCN_JSON_CHILD_WORLD_Z, TEST_SCN_JSON_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, child->scale.x, TEST_SCN_JSON_CHILD_SCALE_X, TEST_SCN_JSON_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, child->scale.y, TEST_SCN_JSON_CHILD_SCALE_Y, TEST_SCN_JSON_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, child->scale.z, TEST_SCN_JSON_CHILD_SCALE_Z, TEST_SCN_JSON_EPSILON);
    ecs_world_cleanup(&world);
}

static void test_scene_json_loader_canonical(TestCaseContext *ctx)
{
    EcsWorld world = {0};
    ComponentTypeId tf_id = 0U, sp_id = 0U;
    TEST_CHECK_OK(ctx, setup_test_ecs_world(ctx->allocator, &world, &tf_id, &sp_id));

    PropertyReflectionRegistry refl = {0};
    TEST_CHECK_OK(ctx, property_reflection_registry_init(&refl, ctx->allocator));
    ComponentReflectionDesc t_rdesc = {
        .component_type_name = "Transform3D",
        .schema_version = 1U,
        .component_size_bytes = sizeof(Transform3D),
        .component_alignment_bytes = alignof(Transform3D)
    };
    TEST_CHECK_OK(ctx, property_reflection_register(&refl, tf_id, &t_rdesc));

    SceneOpaqueComponentStore opaque = {0};
    TEST_CHECK_OK(ctx, scene_opaque_store_init(&opaque));

    SceneValidationReport report = {0};
    SceneLoadOptions opts = {
        .allow_partial_load = true,
        .preserve_unknown_components = true,
        .expected_schema_version = 3U
    };

    const char *canon_json = TEST_SCN_JSON_CANONICAL_V3;
    TEST_CHECK_OK(ctx, scene_json_loader_load_canonical(
        &world, &refl, &opaque, &report, &opts, canon_json, strlen(canon_json)));

    TEST_CHECK_U32_EQ(ctx, report.entities_processed, 2U);
    TEST_CHECK_U32_EQ(ctx, report.unknown_component_count, 1U);
    TEST_CHECK_U32_EQ(ctx, report.missing_parent_count, 1U);
    TEST_CHECK_U32_EQ(ctx, scene_opaque_store_count(&opaque), 1U);
    TEST_CHECK_SIZE_EQ(ctx, world.entity_pool.active_count, 2U);

    char *written_json = NULL;
    size_t written_len = SCENE_JSON_ZERO_SZ;
    TEST_CHECK_OK(ctx, scene_json_writer_write_buffer(
        &world, &refl, &opaque, NULL, ctx->allocator, &written_json, &written_len));
    TEST_CHECK_NOT_NULL(ctx, written_json);

    EcsWorld world2 = {0};
    ComponentTypeId tf2 = 0U, sp2 = 0U;
    SceneOpaqueComponentStore opaque2 = {0};
    SceneValidationReport report2 = {0};
    TEST_CHECK_OK(ctx, setup_test_ecs_world(ctx->allocator, &world2, &tf2, &sp2));
    TEST_CHECK_OK(ctx, scene_opaque_store_init(&opaque2));
    TEST_CHECK_OK(ctx, scene_json_loader_load_canonical(
        &world2, &refl, &opaque2, &report2, &opts, written_json, written_len));
    TEST_CHECK_U32_EQ(ctx, report2.entities_processed, 2U);
    TEST_CHECK_U32_EQ(ctx, scene_opaque_store_count(&opaque2), 1U);

    engine_result_ignore(allocator_free(ctx->allocator, written_json, written_len + SCENE_JSON_ONE_SZ));
    ecs_world_cleanup(&world2);
    property_reflection_registry_shutdown(&refl);
    ecs_world_cleanup(&world);
}

static const TestCaseDesc JSON_LOADER_TEST_CASES[] = {
    { TEST_CASE_SCN_JSON_INVALID_ARGS, test_scene_json_loader_invalid_args },
    { TEST_CASE_SCN_JSON_EMPTY, test_scene_json_loader_empty },
    { TEST_CASE_SCN_JSON_ENTITIES, test_scene_json_loader_entities },
    { TEST_CASE_SCN_JSON_VFS, test_scene_json_loader_vfs },
    { TEST_CASE_SCN_JSON_NESTED, test_scene_json_loader_nested },
    { TEST_CASE_SCN_JSON_CANONICAL, test_scene_json_loader_canonical }
};

void test_scene_json_loader_register_suite(TestRunner *runner)
{
    const TestSuiteDesc suite = {
        .suite_name = TEST_SCENE_JSON_SUITE_NAME,
        .cases = JSON_LOADER_TEST_CASES,
        .case_count = (size_t)(sizeof(JSON_LOADER_TEST_CASES) / sizeof(JSON_LOADER_TEST_CASES[0]))
    };
    test_runner_register_suite(runner, &suite);
}
