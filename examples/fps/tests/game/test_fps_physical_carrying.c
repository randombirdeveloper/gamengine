#include "game/test_fps_physical_carrying.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "game/fps_physical_carrying.h"
#include "game/test_fps_physical_carrying_defs.h"

static bool test_mock_overlap_blocked(AABB3 world_aabb, void *user_context)
{
    (void)world_aabb;
    (void)user_context;
    return true;
}

static bool test_mock_overlap_clear(AABB3 world_aabb, void *user_context)
{
    (void)world_aabb;
    (void)user_context;
    return false;
}

static void test_init_and_register(TestCaseContext *ctx)
{
    FpsPhysicalCarryingManager mgr;
    TEST_CHECK_OK(ctx, fps_physical_carrying_init(&mgr));
    TEST_CHECK_U32_EQ(ctx, mgr.count, 0U);

    FpsPhysicalObjectDesc desc = {
        .position = vec3_create(TEST_PHYSICAL_SPAWN_X, TEST_PHYSICAL_SPAWN_Y, TEST_PHYSICAL_SPAWN_Z),
        .rotation = quat_identity(),
        .local_bounds = aabb3_from_center_extents(vec3_zero(), vec3_create(TEST_PHYSICAL_HALF_EXTENTS, TEST_PHYSICAL_HALF_EXTENTS, TEST_PHYSICAL_HALF_EXTENTS)),
        .mass = TEST_PHYSICAL_MASS,
        .kinetic_damage_factor = TEST_PHYSICAL_KINETIC_FACTOR
    };
    uint32_t id = 0U;
    TEST_CHECK_OK(ctx, fps_physical_carrying_register(&mgr, &desc, &id));
    TEST_CHECK_U32_EQ(ctx, mgr.count, 1U);
    TEST_CHECK_U32_EQ(ctx, id, 1U);
}

static void test_focus_and_pickup(TestCaseContext *ctx)
{
    FpsPhysicalCarryingManager mgr;
    TEST_CHECK_OK(ctx, fps_physical_carrying_init(&mgr));

    FpsPhysicalObjectDesc desc = {
        .position = vec3_create(TEST_PHYSICAL_SPAWN_X, TEST_PHYSICAL_SPAWN_Y, TEST_PHYSICAL_SPAWN_Z),
        .rotation = quat_identity(),
        .local_bounds = aabb3_from_center_extents(vec3_zero(), vec3_create(TEST_PHYSICAL_HALF_EXTENTS, TEST_PHYSICAL_HALF_EXTENTS, TEST_PHYSICAL_HALF_EXTENTS)),
        .mass = TEST_PHYSICAL_MASS,
        .kinetic_damage_factor = TEST_PHYSICAL_KINETIC_FACTOR
    };
    uint32_t id = 0U;
    TEST_CHECK_OK(ctx, fps_physical_carrying_register(&mgr, &desc, &id));

    TEST_CHECK_OK(ctx, fps_physical_carrying_focus(&mgr, id, TEST_ACTOR_PLAYER_ID));
    TEST_CHECK_U32_EQ(ctx, mgr.objects[0].state, FPS_CARRY_STATE_FOCUSED);

    TEST_CHECK_OK(ctx, fps_physical_carrying_start_pickup(&mgr, id, TEST_ACTOR_PLAYER_ID, TEST_PHYSICAL_PICKUP_TIME));
    TEST_CHECK_U32_EQ(ctx, mgr.objects[0].state, FPS_CARRY_STATE_PICKING_UP);
    TEST_CHECK_TRUE(ctx, !mgr.objects[0].collider_active);

    Vec3 socket = vec3_create(TEST_PHYSICAL_SOCKET_X, TEST_PHYSICAL_SOCKET_Y, TEST_PHYSICAL_SOCKET_Z);
    TEST_CHECK_OK(ctx, fps_physical_carrying_update(&mgr, TEST_ACTOR_PLAYER_ID, socket, quat_identity(), TEST_PHYSICAL_PICKUP_TIME + 0.1f));
    TEST_CHECK_U32_EQ(ctx, mgr.objects[0].state, FPS_CARRY_STATE_CARRIED);

    EngineResult res_dup = fps_physical_carrying_start_pickup(&mgr, id, TEST_ACTOR_OTHER_ID, TEST_PHYSICAL_PICKUP_TIME);
    TEST_CHECK_TRUE(ctx, res_dup != ENGINE_RESULT_OK);
}

static void test_drop_validation(TestCaseContext *ctx)
{
    FpsPhysicalCarryingManager mgr;
    TEST_CHECK_OK(ctx, fps_physical_carrying_init(&mgr));

    FpsPhysicalObjectDesc desc = {
        .position = vec3_create(TEST_PHYSICAL_SPAWN_X, TEST_PHYSICAL_SPAWN_Y, TEST_PHYSICAL_SPAWN_Z),
        .rotation = quat_identity(),
        .local_bounds = aabb3_from_center_extents(vec3_zero(), vec3_create(TEST_PHYSICAL_HALF_EXTENTS, TEST_PHYSICAL_HALF_EXTENTS, TEST_PHYSICAL_HALF_EXTENTS)),
        .mass = TEST_PHYSICAL_MASS,
        .kinetic_damage_factor = TEST_PHYSICAL_KINETIC_FACTOR
    };
    uint32_t id = 0U;
    TEST_CHECK_OK(ctx, fps_physical_carrying_register(&mgr, &desc, &id));
    TEST_CHECK_OK(ctx, fps_physical_carrying_start_pickup(&mgr, id, TEST_ACTOR_PLAYER_ID, 0.0f));

    bool dropped = false;
    Vec3 drop_pos = vec3_create(TEST_PHYSICAL_DROP_X, TEST_PHYSICAL_DROP_Y, TEST_PHYSICAL_DROP_Z);
    TEST_CHECK_OK(ctx, fps_physical_carrying_try_drop(&mgr, TEST_ACTOR_PLAYER_ID, drop_pos, test_mock_overlap_blocked, NULL, &dropped));
    TEST_CHECK_TRUE(ctx, !dropped);
    TEST_CHECK_U32_EQ(ctx, mgr.objects[0].carrier_actor_id, TEST_ACTOR_PLAYER_ID);

    TEST_CHECK_OK(ctx, fps_physical_carrying_try_drop(&mgr, TEST_ACTOR_PLAYER_ID, drop_pos, test_mock_overlap_clear, NULL, &dropped));
    TEST_CHECK_TRUE(ctx, dropped);
    TEST_CHECK_U32_EQ(ctx, mgr.objects[0].state, FPS_CARRY_STATE_WORLD);
    TEST_CHECK_TRUE(ctx, mgr.objects[0].collider_active);
}

static void test_throw_and_impact(TestCaseContext *ctx)
{
    FpsPhysicalCarryingManager mgr;
    TEST_CHECK_OK(ctx, fps_physical_carrying_init(&mgr));

    FpsPhysicalObjectDesc desc = {
        .position = vec3_create(0.0f, 1.0f, 0.0f),
        .rotation = quat_identity(),
        .local_bounds = aabb3_from_center_extents(vec3_zero(), vec3_create(TEST_PHYSICAL_HALF_EXTENTS, TEST_PHYSICAL_HALF_EXTENTS, TEST_PHYSICAL_HALF_EXTENTS)),
        .mass = TEST_PHYSICAL_MASS,
        .kinetic_damage_factor = TEST_PHYSICAL_KINETIC_FACTOR
    };
    uint32_t id = 0U;
    TEST_CHECK_OK(ctx, fps_physical_carrying_register(&mgr, &desc, &id));
    TEST_CHECK_OK(ctx, fps_physical_carrying_start_pickup(&mgr, id, TEST_ACTOR_PLAYER_ID, 0.0f));
    Vec3 socket = vec3_create(0.0f, 1.5f, 0.0f);
    TEST_CHECK_OK(ctx, fps_physical_carrying_update(&mgr, TEST_ACTOR_PLAYER_ID, socket, quat_identity(), 0.01f));

    float potential = 0.0f;
    Vec3 throw_vel = vec3_create(TEST_PHYSICAL_THROW_VEL_X, TEST_PHYSICAL_THROW_VEL_Y, TEST_PHYSICAL_THROW_VEL_Z);
    TEST_CHECK_OK(ctx, fps_physical_carrying_throw(&mgr, TEST_ACTOR_PLAYER_ID, throw_vel, &potential));
    TEST_CHECK_TRUE(ctx, potential > 0.0f);
    TEST_CHECK_U32_EQ(ctx, mgr.objects[0].state, FPS_CARRY_STATE_THROWING);
    TEST_CHECK_TRUE(ctx, mgr.objects[0].collider_active);

    TEST_CHECK_OK(ctx, fps_physical_carrying_step_physics(&mgr, 0.1f, TEST_PHYSICAL_GRAVITY));
    TEST_CHECK_TRUE(ctx, mgr.objects[0].position.z > 0.0f);

    float dmg = 0.0f;
    Vec3 enemy_pos = mgr.objects[0].position;
    TEST_CHECK_OK(ctx, fps_physical_carrying_check_impact(&mgr, id, enemy_pos, TEST_PHYSICAL_TARGET_RADIUS, &dmg));
    TEST_CHECK_TRUE(ctx, dmg > 0.0f);
    TEST_CHECK_U32_EQ(ctx, mgr.objects[0].state, FPS_CARRY_STATE_WORLD);
}

static void test_null_guards(TestCaseContext *ctx)
{
    TEST_CHECK_TRUE(ctx, fps_physical_carrying_init(NULL) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(ctx, fps_physical_carrying_register(NULL, NULL, NULL) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(ctx, fps_physical_carrying_focus(NULL, 1U, 1U) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(ctx, fps_physical_carrying_throw(NULL, 1U, vec3_zero(), NULL) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_physical_cases[] = {
    {TEST_FPS_PHYSICAL_INIT_REGISTER, test_init_and_register},
    {TEST_FPS_PHYSICAL_FOCUS_PICKUP, test_focus_and_pickup},
    {TEST_FPS_PHYSICAL_DROP_VALIDATION, test_drop_validation},
    {TEST_FPS_PHYSICAL_THROW_AND_IMPACT, test_throw_and_impact},
    {TEST_FPS_PHYSICAL_NULL_GUARDS, test_null_guards}
};

void test_fps_physical_carrying_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_FPS_PHYSICAL_SUITE;
    suite.cases = k_physical_cases;
    suite.case_count = sizeof(k_physical_cases) / sizeof(k_physical_cases[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
