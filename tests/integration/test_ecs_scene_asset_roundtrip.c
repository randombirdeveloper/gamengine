#include "integration/test_ecs_scene_asset_roundtrip.h"
#include <string.h>
#include "assets/asset_registry.h"
#include "assets/loader_raw_binary.h"
#include "core/hash_fnv1a.h"
#include "ecs/ecs_world.h"
#include "framework/test_assertions.h"
#include "integration/test_ecs_scene_asset_roundtrip_defs.h"
#include "math/mat4.h"
#include "math/transform3d.h"
#include "scene/property_reflection.h"
#include "scene/scene_defs.h"
#include "scene/scene_hierarchy.h"
#include "scene/scene_serializer.h"
#include "vfs/vfs_backend_mock.h"
#include "vfs/vfs_context.h"

typedef struct AssetRefComponent {
    AssetHandle handle;
} AssetRefComponent;

static void register_roundtrip_components(
    EcsWorld *world,
    PropertyReflectionRegistry *refl,
    ComponentTypeId *out_tf_id,
    ComponentTypeId *out_hier_id,
    ComponentTypeId *out_wt_id,
    ComponentTypeId *out_asset_id)
{
    ComponentDescriptor tf_desc = {
        SCENE_COMPONENT_TRANSFORM3D_NAME, sizeof(Transform3D), _Alignof(Transform3D)
    };
    EngineResult res = ecs_world_register_component(world, &tf_desc, out_tf_id);
    engine_result_ignore(res);

    ComponentDescriptor hier_desc = {
        SCENE_COMPONENT_HIERARCHY_NAME, sizeof(HierarchyComponent), _Alignof(HierarchyComponent)
    };
    res = ecs_world_register_component(world, &hier_desc, out_hier_id);
    engine_result_ignore(res);

    ComponentDescriptor wt_desc = {
        SCENE_COMPONENT_WORLD_TRANSFORM_NAME, sizeof(WorldTransform), _Alignof(WorldTransform)
    };
    res = ecs_world_register_component(world, &wt_desc, out_wt_id);
    engine_result_ignore(res);

    ComponentDescriptor asset_desc = {
        TEST_RT_COMP_ASSET_REF, sizeof(AssetRefComponent), _Alignof(AssetRefComponent)
    };
    res = ecs_world_register_component(world, &asset_desc, out_asset_id);
    engine_result_ignore(res);

    static const PropertyFieldDesc tf_fields[] = {
        { "position", PROPERTY_FIELD_VEC3, offsetof(Transform3D, position), sizeof(Vec3) },
        { "rotation", PROPERTY_FIELD_QUAT, offsetof(Transform3D, rotation), sizeof(Quat) },
        { "scale", PROPERTY_FIELD_VEC3, offsetof(Transform3D, scale), sizeof(Vec3) }
    };
    ComponentReflectionDesc tf_refl = {
        SCENE_COMPONENT_TRANSFORM3D_NAME, TEST_RT_SCHEMA_VERSION,
        sizeof(Transform3D), _Alignof(Transform3D), tf_fields, 3U
    };
    res = property_reflection_register(refl, *out_tf_id, &tf_refl);
    engine_result_ignore(res);

    static const PropertyFieldDesc hier_fields[] = {
        { "parent", PROPERTY_FIELD_ENTITY_REF, offsetof(HierarchyComponent, parent), sizeof(EntityId) },
        { "depth_level", PROPERTY_FIELD_UINT32, offsetof(HierarchyComponent, depth_level), sizeof(uint32_t) }
    };
    ComponentReflectionDesc hier_refl = {
        SCENE_COMPONENT_HIERARCHY_NAME, TEST_RT_SCHEMA_VERSION,
        sizeof(HierarchyComponent), _Alignof(HierarchyComponent), hier_fields, 2U
    };
    res = property_reflection_register(refl, *out_hier_id, &hier_refl);
    engine_result_ignore(res);

    static const PropertyFieldDesc asset_fields[] = {
        { "slot_index", PROPERTY_FIELD_UINT32, offsetof(AssetRefComponent, handle.slot_index), sizeof(uint32_t) },
        { "generation", PROPERTY_FIELD_UINT32, offsetof(AssetRefComponent, handle.generation), sizeof(uint32_t) }
    };
    ComponentReflectionDesc asset_refl = {
        TEST_RT_COMP_ASSET_REF, TEST_RT_SCHEMA_VERSION,
        sizeof(AssetRefComponent), _Alignof(AssetRefComponent), asset_fields, 2U
    };
    res = property_reflection_register(refl, *out_asset_id, &asset_refl);
    engine_result_ignore(res);
}

static void test_scene_asset_roundtrip_vfs_resolve(TestCaseContext *ctx)
{
    VfsContext vfs;
    TEST_CHECK_OK(ctx, vfs_context_create(ctx->allocator, &vfs));
    VfsBackendMock *mock = NULL;
    TEST_CHECK_OK(ctx, vfs_backend_mock_create(ctx->allocator, false, &mock));
    TEST_CHECK_OK(ctx, vfs_context_mount(&vfs, string_view_from_cstr("assets"), 0, vfs_backend_mock_as_backend(mock), true));

    uint8_t raw_payload[4U] = { 0x55U, 0xAAU, 0x55U, 0xAAU };
    ByteSpan span = { raw_payload, 4U };
    TEST_CHECK_OK(ctx, vfs_backend_mock_put_file(mock, string_view_from_cstr("hero.bin"), span, 1U));

    AssetManifest manifest;
    TEST_CHECK_OK(ctx, asset_manifest_create(ctx->allocator, 4U, &manifest));
    AssetManifestRecord rec_hero = {
        .asset_id = hash_fnv1a64_string_view(string_view_from_cstr(TEST_RT_ASSET_HERO_NAME)),
        .asset_type = ASSET_TYPE_RAW_BINARY,
        .logical_name_length = strlen(TEST_RT_ASSET_HERO_NAME),
        .uri_length = strlen(TEST_RT_ASSET_HERO_URI)
    };
    asset_string_copy(rec_hero.logical_name, sizeof(rec_hero.logical_name), TEST_RT_ASSET_HERO_NAME, rec_hero.logical_name_length);
    asset_string_copy(rec_hero.uri, sizeof(rec_hero.uri), TEST_RT_ASSET_HERO_URI, rec_hero.uri_length);
    TEST_CHECK_OK(ctx, asset_manifest_add_record(&manifest, &rec_hero));

    AssetRegistry registry;
    TEST_CHECK_OK(ctx, asset_registry_create(ctx->allocator, &vfs, &manifest, 4U, &registry));
    AssetLoaderVTable raw_vtable;
    TEST_CHECK_OK(ctx, loader_raw_binary_create_vtable(&raw_vtable));
    TEST_CHECK_OK(ctx, asset_registry_register_loader(&registry, &raw_vtable));

    AssetHandle hero_handle = ASSET_HANDLE_INVALID;
    TEST_CHECK_OK(ctx, asset_registry_acquire_by_name(&registry, string_view_from_cstr(TEST_RT_ASSET_HERO_NAME), &hero_handle));
    TEST_CHECK_TRUE(ctx, asset_handle_is_valid(hero_handle));

    EcsWorld world1;
    TEST_CHECK_OK(ctx, ecs_world_init(&world1, ctx->allocator, TEST_RT_SMALL_ENTITY_CAPACITY));
    PropertyReflectionRegistry refl1;
    TEST_CHECK_OK(ctx, property_reflection_registry_init(&refl1, ctx->allocator));
    ComponentTypeId tf_id = 0U;
    ComponentTypeId hier_id = 0U;
    ComponentTypeId wt_id = 0U;
    ComponentTypeId asset_id = 0U;
    register_roundtrip_components(&world1, &refl1, &tf_id, &hier_id, &wt_id, &asset_id);

    EntityId root_e = {0};
    TEST_CHECK_OK(ctx, ecs_world_spawn(&world1, &root_e));
    Transform3D root_tf = transform3d_identity();
    root_tf.position = (Vec3){ TEST_RT_POS_X, TEST_RT_POS_Y, TEST_RT_POS_Z };
    WorldTransform wt_zero = {0};
    TEST_CHECK_OK(ctx, ecs_world_attach(&world1, root_e, tf_id, &root_tf));
    TEST_CHECK_OK(ctx, ecs_world_attach(&world1, root_e, wt_id, &wt_zero));
    AssetRefComponent root_asset = { .handle = hero_handle };
    TEST_CHECK_OK(ctx, ecs_world_attach(&world1, root_e, asset_id, &root_asset));

    EntityId child_e = {0};
    TEST_CHECK_OK(ctx, ecs_world_spawn(&world1, &child_e));
    Transform3D child_tf = transform3d_identity();
    child_tf.position = (Vec3){ TEST_RT_CHILD_OFFSET_X, TEST_RT_CHILD_OFFSET_Y, TEST_RT_CHILD_OFFSET_Z };
    TEST_CHECK_OK(ctx, ecs_world_attach(&world1, child_e, tf_id, &child_tf));
    TEST_CHECK_OK(ctx, ecs_world_attach(&world1, child_e, wt_id, &wt_zero));
    TEST_CHECK_OK(ctx, scene_hierarchy_attach_child(&world1, hier_id, root_e, child_e));

    TEST_CHECK_OK(ctx, scene_hierarchy_propagate_transforms(&world1, hier_id, tf_id, wt_id, ctx->allocator));
    const WorldTransform *child_wt = (const WorldTransform *)ecs_world_get(&world1, child_e, wt_id);
    TEST_CHECK_NOT_NULL(ctx, child_wt);
    TEST_CHECK_FLOAT_NEAR(ctx, child_wt->matrix.m[12], TEST_RT_EXPECTED_WORLD_X, TEST_RT_NEAR_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, child_wt->matrix.m[13], TEST_RT_EXPECTED_WORLD_Y, TEST_RT_NEAR_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, child_wt->matrix.m[14], TEST_RT_EXPECTED_WORLD_Z, TEST_RT_NEAR_EPSILON);

    void *saved_buf = NULL;
    size_t saved_size = 0U;
    SceneSerializeOptions opts = { "world_scene", TEST_RT_SCHEMA_VERSION };
    TEST_CHECK_OK(ctx, scene_serializer_save_to_buffer(&world1, &refl1, &opts, ctx->allocator, &saved_buf, &saved_size));
    TEST_CHECK_NOT_NULL(ctx, saved_buf);
    TEST_CHECK_TRUE(ctx, saved_size > 0U);

    EcsWorld world2;
    TEST_CHECK_OK(ctx, ecs_world_init(&world2, ctx->allocator, TEST_RT_SMALL_ENTITY_CAPACITY));
    PropertyReflectionRegistry refl2;
    TEST_CHECK_OK(ctx, property_reflection_registry_init(&refl2, ctx->allocator));
    ComponentTypeId tf2_id = 0U;
    ComponentTypeId hier2_id = 0U;
    ComponentTypeId wt2_id = 0U;
    ComponentTypeId asset2_id = 0U;
    register_roundtrip_components(&world2, &refl2, &tf2_id, &hier2_id, &wt2_id, &asset2_id);

    TEST_CHECK_OK(ctx, scene_serializer_load_from_buffer(&world2, &refl2, saved_buf, saved_size, ctx->allocator));
    engine_result_ignore(allocator_free(ctx->allocator, saved_buf, saved_size));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)ecs_world_entity_count(&world2), 2U);

    ecs_world_cleanup(&world1);
    TEST_CHECK_OK(ctx, property_reflection_registry_shutdown(&refl1));
    ecs_world_cleanup(&world2);
    TEST_CHECK_OK(ctx, property_reflection_registry_shutdown(&refl2));

    TEST_CHECK_OK(ctx, asset_registry_release(&registry, hero_handle));
    TEST_CHECK_OK(ctx, asset_registry_destroy(&registry));
    TEST_CHECK_OK(ctx, asset_manifest_destroy(&manifest));
    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
}

static void test_hierarchy_propagation_50k_scale(TestCaseContext *ctx)
{
    EcsWorld world;
    TEST_CHECK_OK(ctx, ecs_world_init(&world, ctx->allocator, TEST_RT_50K_ENTITY_CAPACITY));

    ComponentDescriptor hier_desc = {
        SCENE_COMPONENT_HIERARCHY_NAME, sizeof(HierarchyComponent), _Alignof(HierarchyComponent)
    };
    ComponentTypeId hier_id = 0U;
    TEST_CHECK_OK(ctx, ecs_world_register_component(&world, &hier_desc, &hier_id));

    ComponentDescriptor tf_desc = {
        SCENE_COMPONENT_TRANSFORM3D_NAME, sizeof(Transform3D), _Alignof(Transform3D)
    };
    ComponentTypeId tf_id = 0U;
    TEST_CHECK_OK(ctx, ecs_world_register_component(&world, &tf_desc, &tf_id));

    ComponentDescriptor wt_desc = {
        SCENE_COMPONENT_WORLD_TRANSFORM_NAME, sizeof(WorldTransform), _Alignof(WorldTransform)
    };
    ComponentTypeId wt_id = 0U;
    TEST_CHECK_OK(ctx, ecs_world_register_component(&world, &wt_desc, &wt_id));

    WorldTransform wt_zero = {0};
    EntityId sample_leaf = {0};

    for (size_t r = 0U; r < TEST_RT_50K_ROOT_COUNT; ++r) {
        EntityId root = {0};
        EngineResult res = ecs_world_spawn(&world, &root);
        engine_result_ignore(res);
        Transform3D root_tf = transform3d_identity();
        root_tf.position = (Vec3){ (float)r, TEST_RT_FLOAT_ZERO, TEST_RT_FLOAT_ZERO };
        res = ecs_world_attach(&world, root, tf_id, &root_tf);
        engine_result_ignore(res);
        res = ecs_world_attach(&world, root, wt_id, &wt_zero);
        engine_result_ignore(res);

        for (size_t c = 0U; c < TEST_RT_50K_CHILDREN_PER_ROOT; ++c) {
            EntityId child = {0};
            res = ecs_world_spawn(&world, &child);
            engine_result_ignore(res);
            Transform3D child_tf = transform3d_identity();
            child_tf.position = (Vec3){ TEST_RT_FLOAT_ZERO, TEST_RT_SAMPLE_WORLD_Y, TEST_RT_FLOAT_ZERO };
            res = ecs_world_attach(&world, child, tf_id, &child_tf);
            engine_result_ignore(res);
            res = ecs_world_attach(&world, child, wt_id, &wt_zero);
            engine_result_ignore(res);
            res = scene_hierarchy_attach_child(&world, hier_id, root, child);
            engine_result_ignore(res);

            for (size_t g = 0U; g < TEST_RT_50K_GRANDCHILDREN_PER_CHILD; ++g) {
                EntityId grandchild = {0};
                res = ecs_world_spawn(&world, &grandchild);
                engine_result_ignore(res);
                Transform3D gc_tf = transform3d_identity();
                gc_tf.position = (Vec3){ TEST_RT_FLOAT_ZERO, TEST_RT_FLOAT_ZERO, TEST_RT_SAMPLE_WORLD_Z };
                res = ecs_world_attach(&world, grandchild, tf_id, &gc_tf);
                engine_result_ignore(res);
                res = ecs_world_attach(&world, grandchild, wt_id, &wt_zero);
                engine_result_ignore(res);
                res = scene_hierarchy_attach_child(&world, hier_id, child, grandchild);
                engine_result_ignore(res);
                if (r == TEST_RT_SAMPLE_ROOT && c == 0U && g == 0U) {
                    sample_leaf = grandchild;
                }
            }
        }
    }

    TEST_CHECK_U32_EQ(ctx, (uint32_t)ecs_world_entity_count(&world), TEST_RT_50K_TOTAL_ENTITIES);
    TEST_CHECK_OK(ctx, scene_hierarchy_propagate_transforms(&world, hier_id, tf_id, wt_id, ctx->allocator));

    const WorldTransform *leaf_wt = (const WorldTransform *)ecs_world_get(&world, sample_leaf, wt_id);
    TEST_CHECK_NOT_NULL(ctx, leaf_wt);
    TEST_CHECK_FLOAT_NEAR(ctx, leaf_wt->matrix.m[12], TEST_RT_SAMPLE_WORLD_X, TEST_RT_NEAR_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, leaf_wt->matrix.m[13], TEST_RT_SAMPLE_WORLD_Y, TEST_RT_NEAR_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, leaf_wt->matrix.m[14], TEST_RT_SAMPLE_WORLD_Z, TEST_RT_NEAR_EPSILON);

    ecs_world_cleanup(&world);
}

static const TestCaseDesc ROUNDTRIP_TEST_CASES[] = {
    { TEST_ROUNDTRIP_CASE_VFS, test_scene_asset_roundtrip_vfs_resolve },
    { TEST_ROUNDTRIP_CASE_50K, test_hierarchy_propagation_50k_scale }
};

void test_ecs_scene_asset_roundtrip_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_ROUNDTRIP_SUITE_NAME;
    suite.cases = ROUNDTRIP_TEST_CASES;
    suite.case_count = sizeof(ROUNDTRIP_TEST_CASES) / sizeof(ROUNDTRIP_TEST_CASES[0]);
    test_runner_register_suite(runner, &suite);
}
