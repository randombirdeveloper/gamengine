#include "scene/test_scene_manager.h"
#include "scene/test_scene_manager_defs.h"
#include "ecs/ecs_world.h"
#include "framework/test_assertions.h"
#include "math/scalar_ops.h"
#include "math/transform3d.h"
#include "scene/scene_manager.h"
#include "vfs/vfs_backend_mock.h"
#include "vfs/vfs_context.h"

static void test_scene_manager_lifecycle_and_vfs(TestCaseContext *ctx)
{
    VfsContext vfs = {0};
    EngineResult res = vfs_context_create(ctx->allocator, &vfs);
    TEST_CHECK_OK(ctx, res);

    VfsBackendMock *mock = NULL;
    res = vfs_backend_mock_create(ctx->allocator, false, &mock);
    TEST_CHECK_OK(ctx, res);

    StringView scenes_scheme = string_view_from_cstr("scenes");
    res = vfs_context_mount(&vfs, scenes_scheme, 0, vfs_backend_mock_as_backend(mock), true);
    TEST_CHECK_OK(ctx, res);

    SceneManager mgr = {0};
    res = scene_manager_init(&mgr, ctx->allocator, &vfs);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, !scene_manager_is_loaded(&mgr));

    EcsWorld world = {0};
    res = ecs_world_init(&world, ctx->allocator, TEST_MGR_ENTITY_CAPACITY);
    TEST_CHECK_OK(ctx, res);

    ComponentDescriptor tf_desc = {
        SCENE_COMPONENT_TRANSFORM3D_NAME, sizeof(Transform3D), _Alignof(Transform3D)
    };
    ComponentTypeId tf_tid = 0U;
    TEST_CHECK_OK(ctx, ecs_world_register_component(&world, &tf_desc, &tf_tid));

    static const PropertyFieldDesc tf_fields[] = {
        { TEST_MGR_FIELD_POS, PROPERTY_FIELD_VEC3, offsetof(Transform3D, position), sizeof(Vec3) },
        { TEST_MGR_FIELD_ROT, PROPERTY_FIELD_QUAT, offsetof(Transform3D, rotation), sizeof(Quat) },
        { TEST_MGR_FIELD_SCALE, PROPERTY_FIELD_VEC3, offsetof(Transform3D, scale), sizeof(Vec3) }
    };
    ComponentReflectionDesc tf_refl = {
        SCENE_COMPONENT_TRANSFORM3D_NAME,
        TEST_MGR_SCHEMA_VERSION,
        sizeof(Transform3D),
        _Alignof(Transform3D),
        tf_fields,
        3U
    };
    TEST_CHECK_OK(ctx, scene_manager_register_component(&mgr, tf_tid, &tf_refl));

    EntityId entity = {0};
    TEST_CHECK_OK(ctx, ecs_world_spawn(&world, &entity));

    Transform3D tf = transform3d_identity();
    tf.position.x = TEST_MGR_POS_X;
    tf.position.y = TEST_MGR_POS_Y;
    tf.position.z = TEST_MGR_POS_Z;
    TEST_CHECK_OK(ctx, ecs_world_attach(&world, entity, tf_tid, &tf));

    res = scene_manager_save_scene(&mgr, &world, TEST_MGR_SCENE_NAME, TEST_MGR_SCENE_PATH);
    TEST_CHECK_OK(ctx, res);

    res = scene_manager_unload_scene(&mgr, &world);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, !scene_manager_is_loaded(&mgr));
    TEST_CHECK_SIZE_EQ(ctx, ecs_world_entity_count(&world), 0U);

    res = scene_manager_load_scene(&mgr, &world, TEST_MGR_SCENE_PATH);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, scene_manager_is_loaded(&mgr));
    TEST_CHECK_SIZE_EQ(ctx, ecs_world_entity_count(&world), 1U);

    EntityId restored = {0};
    for (size_t i = SCENE_INDEX_ZERO; i < world.entity_pool.capacity; i += SCENE_STEP_ONE) {
        if (world.entity_pool.alive_flags[i] == ECS_FLAG_ALIVE) {
            restored.index = (uint32_t)i;
            restored.generation = world.entity_pool.generations[i];
            break;
        }
    }
    const Transform3D *restored_tf = (const Transform3D *)ecs_world_get(&world, restored, tf_tid);
    TEST_CHECK_NOT_NULL(ctx, restored_tf);
    TEST_CHECK_TRUE(ctx, math_abs_f32(restored_tf->position.x - TEST_MGR_POS_X) < TEST_MGR_EPSILON);
    TEST_CHECK_TRUE(ctx, math_abs_f32(restored_tf->position.y - TEST_MGR_POS_Y) < TEST_MGR_EPSILON);
    TEST_CHECK_TRUE(ctx, math_abs_f32(restored_tf->position.z - TEST_MGR_POS_Z) < TEST_MGR_EPSILON);

    TEST_CHECK_NOT_NULL(ctx, scene_manager_get_reflection_registry(&mgr));

    scene_manager_shutdown(&mgr);
    ecs_world_cleanup(&world);
    engine_result_ignore(vfs_context_destroy(&vfs));
}

static void test_scene_manager_guards(TestCaseContext *ctx)
{
    EngineResult res = scene_manager_init(NULL, ctx->allocator, NULL);
    TEST_CHECK_TRUE(ctx, res != ENGINE_RESULT_OK);

    res = scene_manager_shutdown(NULL);
    TEST_CHECK_TRUE(ctx, res != ENGINE_RESULT_OK);

    res = scene_manager_load_scene(NULL, NULL, NULL);
    TEST_CHECK_TRUE(ctx, res != ENGINE_RESULT_OK);

    res = scene_manager_save_scene(NULL, NULL, NULL, NULL);
    TEST_CHECK_TRUE(ctx, res != ENGINE_RESULT_OK);

    TEST_CHECK_TRUE(ctx, !scene_manager_is_loaded(NULL));
    TEST_CHECK_TRUE(ctx, scene_manager_get_active_name(NULL) == NULL);
}

static const TestCaseDesc k_mgr_cases[] = {
    {TEST_MGR_CASE_LIFECYCLE, test_scene_manager_lifecycle_and_vfs},
    {TEST_MGR_CASE_GUARDS, test_scene_manager_guards}
};

void test_scene_manager_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_MGR_SUITE_NAME;
    suite.cases = k_mgr_cases;
    suite.case_count = TEST_MGR_CASE_COUNT;
    test_runner_register_suite(runner, &suite);
}
