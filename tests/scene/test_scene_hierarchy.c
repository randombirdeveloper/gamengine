#include "scene/test_scene_hierarchy.h"
#include "scene/test_scene_hierarchy_defs.h"
#include "ecs/ecs_world.h"
#include "framework/test_assertions.h"
#include "math/scalar_ops.h"
#include "math/transform3d.h"
#include "scene/scene_hierarchy.h"

static void test_hierarchy_attach_detach(TestCaseContext *ctx)
{
    EcsWorld world = {0};
    EngineResult res = ecs_world_init(&world, ctx->allocator, TEST_HIER_ENTITY_CAPACITY);
    TEST_CHECK_OK(ctx, res);

    ComponentDescriptor hier_desc = {
        SCENE_COMPONENT_HIERARCHY_NAME,
        sizeof(HierarchyComponent),
        _Alignof(HierarchyComponent)
    };
    ComponentTypeId hier_tid = 0U;
    res = ecs_world_register_component(&world, &hier_desc, &hier_tid);
    TEST_CHECK_OK(ctx, res);

    EntityId root = {0};
    EntityId child = {0};
    EntityId grandchild = {0};
    TEST_CHECK_OK(ctx, ecs_world_spawn(&world, &root));
    TEST_CHECK_OK(ctx, ecs_world_spawn(&world, &child));
    TEST_CHECK_OK(ctx, ecs_world_spawn(&world, &grandchild));

    res = scene_hierarchy_attach_child(&world, hier_tid, root, child);
    TEST_CHECK_OK(ctx, res);
    res = scene_hierarchy_attach_child(&world, hier_tid, child, grandchild);
    TEST_CHECK_OK(ctx, res);

    const HierarchyComponent *c_comp = (const HierarchyComponent *)ecs_world_get(
        &world, child, hier_tid);
    TEST_CHECK_NOT_NULL(ctx, c_comp);
    TEST_CHECK_TRUE(ctx, entity_id_equal(c_comp->parent, root));
    TEST_CHECK_U32_EQ(ctx, c_comp->depth_level, TEST_HIER_DEPTH_ONE);

    const HierarchyComponent *gc_comp = (const HierarchyComponent *)ecs_world_get(
        &world, grandchild, hier_tid);
    TEST_CHECK_NOT_NULL(ctx, gc_comp);
    TEST_CHECK_TRUE(ctx, entity_id_equal(gc_comp->parent, child));
    TEST_CHECK_U32_EQ(ctx, gc_comp->depth_level, TEST_HIER_DEPTH_TWO);

    res = scene_hierarchy_detach_child(&world, hier_tid, child);
    TEST_CHECK_OK(ctx, res);

    c_comp = (const HierarchyComponent *)ecs_world_get(&world, child, hier_tid);
    TEST_CHECK_NOT_NULL(ctx, c_comp);
    TEST_CHECK_TRUE(ctx, entity_id_equal(c_comp->parent, ENTITY_ID_INVALID));
    TEST_CHECK_U32_EQ(ctx, c_comp->depth_level, TEST_HIER_DEPTH_ROOT);

    ecs_world_cleanup(&world);
}

static void test_hierarchy_propagate(TestCaseContext *ctx)
{
    EcsWorld world = {0};
    EngineResult res = ecs_world_init(&world, ctx->allocator, TEST_HIER_ENTITY_CAPACITY);
    TEST_CHECK_OK(ctx, res);

    ComponentDescriptor hier_desc = {
        SCENE_COMPONENT_HIERARCHY_NAME,
        sizeof(HierarchyComponent),
        _Alignof(HierarchyComponent)
    };
    ComponentTypeId hier_tid = 0U;
    TEST_CHECK_OK(ctx, ecs_world_register_component(&world, &hier_desc, &hier_tid));

    ComponentDescriptor tf_desc = {
        SCENE_COMPONENT_TRANSFORM3D_NAME,
        sizeof(Transform3D),
        _Alignof(Transform3D)
    };
    ComponentTypeId tf_tid = 0U;
    TEST_CHECK_OK(ctx, ecs_world_register_component(&world, &tf_desc, &tf_tid));

    ComponentDescriptor wt_desc = {
        SCENE_COMPONENT_WORLD_TRANSFORM_NAME,
        sizeof(WorldTransform),
        _Alignof(WorldTransform)
    };
    ComponentTypeId wt_tid = 0U;
    TEST_CHECK_OK(ctx, ecs_world_register_component(&world, &wt_desc, &wt_tid));

    EntityId root = {0};
    EntityId child = {0};
    TEST_CHECK_OK(ctx, ecs_world_spawn(&world, &root));
    TEST_CHECK_OK(ctx, ecs_world_spawn(&world, &child));

    Transform3D root_tf = transform3d_identity();
    root_tf.position.x = TEST_HIER_ROOT_POS_X;
    root_tf.position.y = TEST_HIER_ROOT_POS_Y;
    root_tf.position.z = TEST_HIER_ROOT_POS_Z;

    Transform3D child_tf = transform3d_identity();
    child_tf.position.x = TEST_HIER_CHILD_POS_X;
    child_tf.position.y = TEST_HIER_CHILD_POS_Y;
    child_tf.position.z = TEST_HIER_CHILD_POS_Z;

    WorldTransform wt_zero = {0};

    TEST_CHECK_OK(ctx, ecs_world_attach(&world, root, tf_tid, &root_tf));
    TEST_CHECK_OK(ctx, ecs_world_attach(&world, root, wt_tid, &wt_zero));

    TEST_CHECK_OK(ctx, ecs_world_attach(&world, child, tf_tid, &child_tf));
    TEST_CHECK_OK(ctx, ecs_world_attach(&world, child, wt_tid, &wt_zero));

    TEST_CHECK_OK(ctx, scene_hierarchy_attach_child(&world, hier_tid, root, child));

    res = scene_hierarchy_propagate_transforms(
        &world, hier_tid, tf_tid, wt_tid, ctx->allocator);
    TEST_CHECK_OK(ctx, res);

    const WorldTransform *child_wt = (const WorldTransform *)ecs_world_get(
        &world, child, wt_tid);
    TEST_CHECK_NOT_NULL(ctx, child_wt);

    float child_x = child_wt->matrix.m[12];
    float diff = math_abs_f32(child_x - TEST_HIER_EXPECTED_CHILD_WORLD_X);
    TEST_CHECK_TRUE(ctx, diff < TEST_HIER_EPSILON);

    ecs_world_cleanup(&world);
}

static const TestCaseDesc k_hier_cases[] = {
    {TEST_HIER_CASE_ATTACH_DETACH, test_hierarchy_attach_detach},
    {TEST_HIER_CASE_PROPAGATE, test_hierarchy_propagate}
};

void test_scene_hierarchy_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_HIER_SUITE_NAME;
    suite.cases = k_hier_cases;
    suite.case_count = TEST_HIER_CASE_COUNT;
    test_runner_register_suite(runner, &suite);
}
