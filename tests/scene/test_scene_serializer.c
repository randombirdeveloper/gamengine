#include "scene/test_scene_serializer.h"
#include "scene/test_scene_serializer_defs.h"
#include <string.h>
#include "ecs/ecs_world.h"
#include "framework/test_assertions.h"
#include "math/scalar_ops.h"
#include "math/transform3d.h"
#include "scene/property_reflection.h"
#include "scene/scene_hierarchy.h"
#include "scene/scene_serializer.h"

static void test_serializer_save_and_load_buffer(TestCaseContext *ctx)
{
    EcsWorld world_a = {0};
    TEST_CHECK_OK(ctx, ecs_world_init(&world_a, ctx->allocator, TEST_SER_ENTITY_CAPACITY));

    PropertyReflectionRegistry refl = {0};
    TEST_CHECK_OK(ctx, property_reflection_registry_init(&refl, ctx->allocator));

    static const PropertyFieldDesc tf_fields[] = {
        { TEST_SER_FIELD_POS, PROPERTY_FIELD_VEC3, offsetof(Transform3D, position), sizeof(Vec3) },
        { TEST_SER_FIELD_ROT, PROPERTY_FIELD_QUAT, offsetof(Transform3D, rotation), sizeof(Quat) },
        { TEST_SER_FIELD_SCALE, PROPERTY_FIELD_VEC3, offsetof(Transform3D, scale), sizeof(Vec3) }
    };
    ComponentReflectionDesc tf_refl = {
        SCENE_COMPONENT_TRANSFORM3D_NAME,
        TEST_SER_SCHEMA_VERSION,
        sizeof(Transform3D),
        _Alignof(Transform3D),
        tf_fields,
        3U
    };

    static const PropertyFieldDesc hier_fields[] = {
        { TEST_SER_FIELD_PARENT, PROPERTY_FIELD_ENTITY_REF, offsetof(HierarchyComponent, parent), sizeof(EntityId) },
        { TEST_SER_FIELD_FIRST_CHILD, PROPERTY_FIELD_ENTITY_REF, offsetof(HierarchyComponent, first_child), sizeof(EntityId) },
        { TEST_SER_FIELD_NEXT_SIBLING, PROPERTY_FIELD_ENTITY_REF, offsetof(HierarchyComponent, next_sibling), sizeof(EntityId) },
        { TEST_SER_FIELD_DEPTH, PROPERTY_FIELD_UINT32, offsetof(HierarchyComponent, depth_level), sizeof(uint32_t) }
    };
    ComponentReflectionDesc hier_refl = {
        SCENE_COMPONENT_HIERARCHY_NAME,
        TEST_SER_SCHEMA_VERSION,
        sizeof(HierarchyComponent),
        _Alignof(HierarchyComponent),
        hier_fields,
        4U
    };

    ComponentDescriptor tf_desc = {
        SCENE_COMPONENT_TRANSFORM3D_NAME, sizeof(Transform3D), _Alignof(Transform3D)
    };
    ComponentTypeId tf_tid = 0U;
    TEST_CHECK_OK(ctx, ecs_world_register_component(&world_a, &tf_desc, &tf_tid));
    TEST_CHECK_OK(ctx, property_reflection_register(&refl, tf_tid, &tf_refl));

    ComponentDescriptor hier_desc = {
        SCENE_COMPONENT_HIERARCHY_NAME, sizeof(HierarchyComponent), _Alignof(HierarchyComponent)
    };
    ComponentTypeId hier_tid = 0U;
    TEST_CHECK_OK(ctx, ecs_world_register_component(&world_a, &hier_desc, &hier_tid));
    TEST_CHECK_OK(ctx, property_reflection_register(&refl, hier_tid, &hier_refl));

    EntityId parent_ent = {0};
    EntityId child_ent = {0};
    TEST_CHECK_OK(ctx, ecs_world_spawn(&world_a, &parent_ent));
    TEST_CHECK_OK(ctx, ecs_world_spawn(&world_a, &child_ent));

    Transform3D parent_tf = transform3d_identity();
    parent_tf.position.x = TEST_SER_PARENT_POS_X;
    parent_tf.position.y = TEST_SER_PARENT_POS_Y;
    parent_tf.position.z = TEST_SER_PARENT_POS_Z;

    Transform3D child_tf = transform3d_identity();
    child_tf.position.x = TEST_SER_CHILD_POS_X;
    child_tf.position.y = TEST_SER_CHILD_POS_Y;
    child_tf.position.z = TEST_SER_CHILD_POS_Z;

    TEST_CHECK_OK(ctx, ecs_world_attach(&world_a, parent_ent, tf_tid, &parent_tf));
    TEST_CHECK_OK(ctx, ecs_world_attach(&world_a, child_ent, tf_tid, &child_tf));
    TEST_CHECK_OK(ctx, scene_hierarchy_attach_child(&world_a, hier_tid, parent_ent, child_ent));

    SceneSerializeOptions opts = {0};
    opts.scene_name = TEST_SER_SCENE_NAME;
    opts.schema_version = TEST_SER_SCHEMA_VERSION;

    void *buffer = NULL;
    size_t size = 0U;
    EngineResult res = scene_serializer_save_to_buffer(
        &world_a, &refl, &opts, ctx->allocator, &buffer, &size);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_NOT_NULL(ctx, buffer);
    TEST_CHECK_TRUE(ctx, size > sizeof(SceneHeader));

    EcsWorld world_b = {0};
    TEST_CHECK_OK(ctx, ecs_world_init(&world_b, ctx->allocator, TEST_SER_ENTITY_CAPACITY));
    ComponentTypeId tf_b = 0U;
    ComponentTypeId hier_b = 0U;
    TEST_CHECK_OK(ctx, ecs_world_register_component(&world_b, &tf_desc, &tf_b));
    TEST_CHECK_OK(ctx, ecs_world_register_component(&world_b, &hier_desc, &hier_b));

    res = scene_serializer_load_from_buffer(&world_b, &refl, buffer, size, ctx->allocator);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_SIZE_EQ(ctx, ecs_world_entity_count(&world_b), 2U);

    EntityId loaded_parent = {0U, 1U};
    EntityId loaded_child = {1U, 1U};

    const Transform3D *loaded_ptf = (const Transform3D *)ecs_world_get(&world_b, loaded_parent, tf_b);
    TEST_CHECK_NOT_NULL(ctx, loaded_ptf);
    TEST_CHECK_TRUE(ctx, math_abs_f32(loaded_ptf->position.x - TEST_SER_PARENT_POS_X) < TEST_SER_EPSILON);

    const Transform3D *loaded_ctf = (const Transform3D *)ecs_world_get(&world_b, loaded_child, tf_b);
    TEST_CHECK_NOT_NULL(ctx, loaded_ctf);
    TEST_CHECK_TRUE(ctx, math_abs_f32(loaded_ctf->position.x - TEST_SER_CHILD_POS_X) < TEST_SER_EPSILON);

    const HierarchyComponent *loaded_chier = (const HierarchyComponent *)ecs_world_get(
        &world_b, loaded_child, hier_b);
    TEST_CHECK_NOT_NULL(ctx, loaded_chier);
    TEST_CHECK_TRUE(ctx, entity_id_equal(loaded_chier->parent, loaded_parent));

    engine_result_ignore(allocator_free(ctx->allocator, buffer, size));
    property_reflection_registry_shutdown(&refl);
    ecs_world_cleanup(&world_a);
    ecs_world_cleanup(&world_b);
}

static void test_serializer_corrupt_and_guards(TestCaseContext *ctx)
{
    PropertyReflectionRegistry refl = {0};
    TEST_CHECK_OK(ctx, property_reflection_registry_init(&refl, ctx->allocator));

    EcsWorld world = {0};
    TEST_CHECK_OK(ctx, ecs_world_init(&world, ctx->allocator, TEST_SER_ENTITY_CAPACITY));

    uint8_t corrupt_buf[64] = {0};
    EngineResult res = scene_serializer_load_from_buffer(
        &world, &refl, corrupt_buf, sizeof(corrupt_buf), ctx->allocator);
    TEST_CHECK_TRUE(ctx, res != ENGINE_RESULT_OK);

    res = scene_serializer_load_from_buffer(NULL, &refl, corrupt_buf, sizeof(corrupt_buf), ctx->allocator);
    TEST_CHECK_TRUE(ctx, res != ENGINE_RESULT_OK);

    res = scene_serializer_save_to_buffer(NULL, &refl, NULL, ctx->allocator, NULL, NULL);
    TEST_CHECK_TRUE(ctx, res != ENGINE_RESULT_OK);

    property_reflection_registry_shutdown(&refl);
    ecs_world_cleanup(&world);
}

static const TestCaseDesc k_ser_cases[] = {
    {TEST_SER_CASE_SAVE_LOAD, test_serializer_save_and_load_buffer},
    {TEST_SER_CASE_CORRUPT, test_serializer_corrupt_and_guards}
};

void test_scene_serializer_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_SER_SUITE_NAME;
    suite.cases = k_ser_cases;
    suite.case_count = TEST_SER_CASE_COUNT;
    test_runner_register_suite(runner, &suite);
}
