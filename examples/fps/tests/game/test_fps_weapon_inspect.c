#include "game/test_fps_weapon_inspect.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "game/fps_weapon_inspect.h"
#include "game/test_fps_weapon_inspect_defs.h"

static void test_init_and_start(TestCaseContext *ctx)
{
    FpsWeaponInspect inspect;
    TEST_CHECK_OK(ctx, fps_weapon_inspect_init(&inspect));
    TEST_CHECK_U32_EQ(ctx, inspect.state, FPS_INSPECT_STATE_IDLE);
    TEST_CHECK_TRUE(ctx, !fps_weapon_inspect_is_inspecting(&inspect));

    Vec3 base = vec3_create(TEST_INSPECT_BASE_POS_X, TEST_INSPECT_BASE_POS_Y, TEST_INSPECT_BASE_POS_Z);
    TEST_CHECK_OK(ctx, fps_weapon_inspect_start(&inspect, TEST_INSPECT_WEAPON_TYPE, base, quat_identity()));
    TEST_CHECK_U32_EQ(ctx, inspect.state, FPS_INSPECT_STATE_WINDUP);
    TEST_CHECK_TRUE(ctx, fps_weapon_inspect_is_inspecting(&inspect));
}

static void test_lifecycle_sequence(TestCaseContext *ctx)
{
    FpsWeaponInspect inspect;
    TEST_CHECK_OK(ctx, fps_weapon_inspect_init(&inspect));

    Vec3 base = vec3_create(TEST_INSPECT_BASE_POS_X, TEST_INSPECT_BASE_POS_Y, TEST_INSPECT_BASE_POS_Z);
    TEST_CHECK_OK(ctx, fps_weapon_inspect_start(&inspect, TEST_INSPECT_WEAPON_TYPE, base, quat_identity()));

    TEST_CHECK_OK(ctx, fps_weapon_inspect_update(&inspect, base, quat_identity(), inspect.tuning.windup_duration + 0.01f));
    TEST_CHECK_U32_EQ(ctx, inspect.state, FPS_INSPECT_STATE_SPIN);

    TEST_CHECK_OK(ctx, fps_weapon_inspect_update(&inspect, base, quat_identity(), inspect.tuning.spin_duration + 0.01f));
    TEST_CHECK_U32_EQ(ctx, inspect.state, FPS_INSPECT_STATE_CATCH);

    TEST_CHECK_OK(ctx, fps_weapon_inspect_update(&inspect, base, quat_identity(), inspect.tuning.catch_duration + 0.01f));
    TEST_CHECK_U32_EQ(ctx, inspect.state, FPS_INSPECT_STATE_RECOVER);

    TEST_CHECK_OK(ctx, fps_weapon_inspect_update(&inspect, base, quat_identity(), inspect.tuning.recover_duration + 0.01f));
    TEST_CHECK_U32_EQ(ctx, inspect.state, FPS_INSPECT_STATE_IDLE);
    TEST_CHECK_TRUE(ctx, !fps_weapon_inspect_is_inspecting(&inspect));
}

static void test_interrupts_on_actions(TestCaseContext *ctx)
{
    FpsWeaponInspect inspect;
    TEST_CHECK_OK(ctx, fps_weapon_inspect_init(&inspect));

    Vec3 base = vec3_create(TEST_INSPECT_BASE_POS_X, TEST_INSPECT_BASE_POS_Y, TEST_INSPECT_BASE_POS_Z);

    TEST_CHECK_OK(ctx, fps_weapon_inspect_start(&inspect, TEST_INSPECT_WEAPON_TYPE, base, quat_identity()));
    TEST_CHECK_OK(ctx, fps_weapon_inspect_interrupt(&inspect, FPS_INSPECT_INTERRUPT_FIRE));
    TEST_CHECK_U32_EQ(ctx, inspect.state, FPS_INSPECT_STATE_IDLE);

    TEST_CHECK_OK(ctx, fps_weapon_inspect_start(&inspect, TEST_INSPECT_WEAPON_TYPE, base, quat_identity()));
    TEST_CHECK_OK(ctx, fps_weapon_inspect_interrupt(&inspect, FPS_INSPECT_INTERRUPT_RELOAD));
    TEST_CHECK_U32_EQ(ctx, inspect.state, FPS_INSPECT_STATE_IDLE);

    TEST_CHECK_OK(ctx, fps_weapon_inspect_start(&inspect, TEST_INSPECT_WEAPON_TYPE, base, quat_identity()));
    TEST_CHECK_OK(ctx, fps_weapon_inspect_interrupt(&inspect, FPS_INSPECT_INTERRUPT_SWAP));
    TEST_CHECK_U32_EQ(ctx, inspect.state, FPS_INSPECT_STATE_IDLE);

    TEST_CHECK_OK(ctx, fps_weapon_inspect_start(&inspect, TEST_INSPECT_WEAPON_TYPE, base, quat_identity()));
    TEST_CHECK_OK(ctx, fps_weapon_inspect_interrupt(&inspect, FPS_INSPECT_INTERRUPT_DAMAGE));
    TEST_CHECK_U32_EQ(ctx, inspect.state, FPS_INSPECT_STATE_IDLE);

    TEST_CHECK_OK(ctx, fps_weapon_inspect_start(&inspect, TEST_INSPECT_WEAPON_TYPE, base, quat_identity()));
    TEST_CHECK_OK(ctx, fps_weapon_inspect_interrupt(&inspect, FPS_INSPECT_INTERRUPT_SPRINT));
    TEST_CHECK_U32_EQ(ctx, inspect.state, FPS_INSPECT_STATE_IDLE);
}

static void test_base_tracking_no_drift(TestCaseContext *ctx)
{
    FpsWeaponInspect inspect;
    TEST_CHECK_OK(ctx, fps_weapon_inspect_init(&inspect));

    Vec3 base1 = vec3_create(0.1f, -0.2f, 0.4f);
    TEST_CHECK_OK(ctx, fps_weapon_inspect_start(&inspect, TEST_INSPECT_WEAPON_TYPE, base1, quat_identity()));

    Vec3 base2 = vec3_create(0.2f, -0.1f, 0.5f);
    TEST_CHECK_OK(ctx, fps_weapon_inspect_update(&inspect, base2, quat_identity(), 0.05f));

    Vec3 out_pos = vec3_zero();
    Quat out_rot = quat_identity();
    TEST_CHECK_OK(ctx, fps_weapon_inspect_get_pose(&inspect, &out_pos, &out_rot));
    TEST_CHECK_TRUE(ctx, out_pos.x == base2.x);
    TEST_CHECK_TRUE(ctx, out_pos.z == base2.z);

    TEST_CHECK_OK(ctx, fps_weapon_inspect_interrupt(&inspect, FPS_INSPECT_INTERRUPT_FIRE));
    TEST_CHECK_OK(ctx, fps_weapon_inspect_get_pose(&inspect, &out_pos, &out_rot));
    TEST_CHECK_TRUE(ctx, out_pos.x == base2.x);
    TEST_CHECK_TRUE(ctx, out_pos.y == base2.y);
    TEST_CHECK_TRUE(ctx, out_pos.z == base2.z);
}

static void test_null_guards(TestCaseContext *ctx)
{
    TEST_CHECK_TRUE(ctx, fps_weapon_inspect_init(NULL) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(ctx, fps_weapon_inspect_start(NULL, 1U, vec3_zero(), quat_identity()) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(ctx, fps_weapon_inspect_interrupt(NULL, 1U) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(ctx, fps_weapon_inspect_update(NULL, vec3_zero(), quat_identity(), 0.01f) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(ctx, fps_weapon_inspect_get_pose(NULL, NULL, NULL) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_inspect_cases[] = {
    {TEST_FPS_INSPECT_INIT_START, test_init_and_start},
    {TEST_FPS_INSPECT_LIFECYCLE, test_lifecycle_sequence},
    {TEST_FPS_INSPECT_INTERRUPTS, test_interrupts_on_actions},
    {TEST_FPS_INSPECT_BASE_TRACKING, test_base_tracking_no_drift},
    {TEST_FPS_INSPECT_NULL_GUARDS, test_null_guards}
};

void test_fps_weapon_inspect_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_FPS_INSPECT_SUITE;
    suite.cases = k_inspect_cases;
    suite.case_count = sizeof(k_inspect_cases) / sizeof(k_inspect_cases[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
