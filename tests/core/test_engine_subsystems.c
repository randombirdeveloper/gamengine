#include "core/test_engine_subsystems.h"
#include "core/core_defs.h"
#include "core/engine_subsystems.h"
#include "core/test_engine_subsystems_defs.h"
#include "framework/test_assertions.h"
#include "math/transform3d.h"
#include "physics/physics_2d/collider_2d_component.h"
#include "renderer/core/camera_defs.h"

static void test_engine_subsystems_guards_fn(TestCaseContext *ctx)
{
    EngineSubsystems sub = {0};
    TEST_CHECK_RESULT(ctx, engine_subsystems_init(NULL, ctx->allocator, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, engine_subsystems_init(&sub, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, engine_subsystems_cleanup(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_engine_subsystems_lifecycle_fn(TestCaseContext *ctx)
{
    EngineSubsystems sub = {0};
    TEST_CHECK_OK(ctx, engine_subsystems_init(&sub, ctx->allocator, NULL));
    TEST_CHECK_TRUE(ctx, sub.is_initialized);
    TEST_CHECK_OK(ctx, engine_subsystems_cleanup(&sub));
    TEST_CHECK_FALSE(ctx, sub.is_initialized);
}

static void test_engine_subsystems_player_priority_fn(TestCaseContext *ctx)
{
    EngineSubsystems sub = {0};
    TEST_CHECK_OK(ctx, engine_subsystems_init(&sub, ctx->allocator, NULL));
    EntityId enemy_id = {0};
    EntityId crate_id = {0};
    EntityId player_id = {0};
    TEST_CHECK_OK(ctx, ecs_world_spawn(&sub.ecs, &enemy_id));
    TEST_CHECK_OK(ctx, ecs_world_spawn(&sub.ecs, &crate_id));
    TEST_CHECK_OK(ctx, ecs_world_spawn(&sub.ecs, &player_id));

    Transform3D tf = transform3d_identity();
    RigidBody2DComponent rb = {0};
    TEST_CHECK_OK(ctx, rigidbody_2d_init(&rb, BODY_TYPE_2D_DYNAMIC, TEST_SUB_MOVE_ONE));

    tf.position.x = TEST_SUB_ENEMY_X;
    rb.is_player = false;
    rb.is_enemy = true;
    TEST_CHECK_OK(ctx, ecs_world_attach(&sub.ecs, enemy_id, sub.transform_type, &tf));
    TEST_CHECK_OK(ctx, ecs_world_attach(&sub.ecs, enemy_id, sub.rb2d_type, &rb));

    tf.position.x = TEST_SUB_CRATE_X;
    rb.is_player = false;
    rb.is_enemy = false;
    TEST_CHECK_OK(ctx, ecs_world_attach(&sub.ecs, crate_id, sub.transform_type, &tf));
    TEST_CHECK_OK(ctx, ecs_world_attach(&sub.ecs, crate_id, sub.rb2d_type, &rb));

    tf.position.x = TEST_SUB_PLAYER_X;
    rb.is_player = true;
    rb.is_enemy = false;
    TEST_CHECK_OK(ctx, ecs_world_attach(&sub.ecs, player_id, sub.transform_type, &tf));
    TEST_CHECK_OK(ctx, ecs_world_attach(&sub.ecs, player_id, sub.rb2d_type, &rb));

    float found_x = TEST_SUB_MOVE_ZERO;
    TEST_CHECK_TRUE(ctx, engine_subsystems_find_player_x(&sub, &found_x));
    TEST_CHECK_FLOAT_NEAR(ctx, found_x, TEST_SUB_PLAYER_X, TEST_SUB_EPSILON);

    engine_subsystems_step_2d_player(&sub, TEST_SUB_MOVE_ONE, TEST_SUB_MOVE_ZERO, false, TEST_SUB_DT);
    const RigidBody2DComponent *enemy_rb = (const RigidBody2DComponent *)ecs_world_get(&sub.ecs, enemy_id, sub.rb2d_type);
    const RigidBody2DComponent *crate_rb = (const RigidBody2DComponent *)ecs_world_get(&sub.ecs, crate_id, sub.rb2d_type);
    const RigidBody2DComponent *player_rb = (const RigidBody2DComponent *)ecs_world_get(&sub.ecs, player_id, sub.rb2d_type);
    TEST_CHECK_NOT_NULL(ctx, enemy_rb);
    TEST_CHECK_NOT_NULL(ctx, crate_rb);
    TEST_CHECK_NOT_NULL(ctx, player_rb);
    if (enemy_rb != NULL && crate_rb != NULL && player_rb != NULL) {
        TEST_CHECK_FLOAT_NEAR(ctx, enemy_rb->linear_velocity.x, -ENGINE_SUBSYSTEMS_PLAYER_MOVE_SPEED * ENGINE_SUBSYSTEMS_HALF_SCALE, TEST_SUB_EPSILON);
        TEST_CHECK_FLOAT_NEAR(ctx, crate_rb->linear_velocity.x, TEST_SUB_MOVE_ZERO, TEST_SUB_EPSILON);
        TEST_CHECK_FLOAT_NEAR(ctx, player_rb->linear_velocity.x, ENGINE_SUBSYSTEMS_PLAYER_MOVE_SPEED, TEST_SUB_EPSILON);
    }
    TEST_CHECK_OK(ctx, engine_subsystems_cleanup(&sub));
}

static void test_engine_subsystems_perspective_3d_fn(TestCaseContext *ctx)
{
    EngineSubsystems sub = {0};
    TEST_CHECK_OK(ctx, engine_subsystems_init(&sub, ctx->allocator, NULL));
    EntityId cam_id = {0};
    TEST_CHECK_OK(ctx, ecs_world_spawn(&sub.ecs, &cam_id));
    Transform3D tf = transform3d_identity();
    tf.position.x = TEST_SUB_CAM_3D_X;
    tf.position.z = TEST_SUB_CAM_3D_Z;
    CameraComponent cam = { .projection_type = CAMERA_PROJECTION_PERSPECTIVE, .fov_y_degrees = CAMERA_DEFAULT_FOV_Y_DEGREES, .is_active = true };
    TEST_CHECK_OK(ctx, ecs_world_attach(&sub.ecs, cam_id, sub.transform_type, &tf));
    TEST_CHECK_OK(ctx, ecs_world_attach(&sub.ecs, cam_id, sub.camera_type, &cam));

    float found_x = TEST_SUB_MOVE_ZERO;
    TEST_CHECK_TRUE(ctx, engine_subsystems_find_player_x(&sub, &found_x));
    TEST_CHECK_FLOAT_NEAR(ctx, found_x, TEST_SUB_CAM_3D_X, TEST_SUB_EPSILON);

    engine_subsystems_step_2d_player(&sub, TEST_SUB_MOVE_ONE, TEST_SUB_MOVE_ONE, false, TEST_SUB_DT);
    const Transform3D *cam_tf = (const Transform3D *)ecs_world_get(&sub.ecs, cam_id, sub.transform_type);
    TEST_CHECK_NOT_NULL(ctx, cam_tf);
    if (cam_tf != NULL) {
        TEST_CHECK_TRUE(ctx, cam_tf->position.x > TEST_SUB_CAM_3D_X);
        TEST_CHECK_TRUE(ctx, cam_tf->position.z > TEST_SUB_CAM_3D_Z);
    }
    TEST_CHECK_OK(ctx, engine_subsystems_cleanup(&sub));
}

static const TestCaseDesc k_subsystems_cases[] = {
    {TEST_ENGINE_SUBSYSTEMS_CASE_GUARDS, test_engine_subsystems_guards_fn},
    {TEST_ENGINE_SUBSYSTEMS_CASE_LIFECYCLE, test_engine_subsystems_lifecycle_fn},
    {TEST_ENGINE_SUBSYSTEMS_CASE_PLAYER_PRIORITY, test_engine_subsystems_player_priority_fn},
    {TEST_ENGINE_SUBSYSTEMS_CASE_PERSPECTIVE_3D, test_engine_subsystems_perspective_3d_fn}
};

void test_engine_subsystems_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_ENGINE_SUBSYSTEMS_SUITE_NAME;
    suite.cases = k_subsystems_cases;
    suite.case_count = sizeof(k_subsystems_cases) / sizeof(k_subsystems_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
