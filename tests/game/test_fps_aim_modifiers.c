#include "game/test_fps_aim_modifiers.h"
#include <math.h>
#include "framework/test_assertions.h"
#include "game/fps_aim_modifiers.h"
#include "game/test_fps_aim_modifiers_defs.h"

static FpsAimWeaponScope create_test_scope(void)
{
    FpsAimWeaponScope scope = {0};
    scope.enabled = true;
    scope.stage_count = 1;
    scope.stages[0] = 1.35f;
    scope.blend_seconds = 0.20f;
    scope.stage_blend_seconds = 0.10f;
    scope.scope_sensitivity = 1.0f;
    scope.kick_scale = 0.8f;
    scope.move_scale = 0.65f;
    scope.bob_scale = 0.15f;
    scope.spread_scale = 0.45f;
    scope.move_spread_degrees = 0.40f;
    return scope;
}

static void test_calculate_modifiers(TestCaseContext *ctx)
{
    FpsAimState state = {0};
    FpsAimWeaponScope scope = create_test_scope();
    FpsAimModifiers mods = {0};

    state.blend = 0.0f;
    TEST_CHECK_OK(ctx, fps_aim_modifiers_calculate(&state, &scope, 0.0f, 7.5f, &mods));
    TEST_CHECK_TRUE(ctx, mods.spread_multiplier == 1.0f);
    TEST_CHECK_TRUE(ctx, mods.kick_multiplier == 1.0f);
    TEST_CHECK_TRUE(ctx, mods.move_speed_multiplier == 1.0f);
    TEST_CHECK_TRUE(ctx, !mods.suppress_sprint);

    state.blend = 1.0f;
    TEST_CHECK_OK(ctx, fps_aim_modifiers_calculate(&state, &scope, 0.0f, 7.5f, &mods));
    TEST_CHECK_TRUE(ctx, mods.spread_multiplier > 0.44f && mods.spread_multiplier < 0.46f);
    TEST_CHECK_TRUE(ctx, mods.kick_multiplier > 0.79f && mods.kick_multiplier < 0.81f);
    TEST_CHECK_TRUE(ctx, mods.move_speed_multiplier > 0.64f && mods.move_speed_multiplier < 0.66f);
    TEST_CHECK_TRUE(ctx, mods.bob_multiplier > 0.14f && mods.bob_multiplier < 0.16f);
    TEST_CHECK_TRUE(ctx, mods.suppress_sprint);

    TEST_CHECK_RESULT(ctx, fps_aim_modifiers_calculate(&state, &scope, 0.0f, 7.5f, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_disabled_scope(TestCaseContext *ctx)
{
    FpsAimState state = {0};
    FpsAimWeaponScope scope = create_test_scope();
    scope.enabled = false;
    FpsAimModifiers mods = {0};

    state.blend = 1.0f;
    TEST_CHECK_OK(ctx, fps_aim_modifiers_calculate(&state, &scope, 0.0f, 7.5f, &mods));
    TEST_CHECK_TRUE(ctx, mods.spread_multiplier == 1.0f);
    TEST_CHECK_TRUE(ctx, mods.kick_multiplier == 1.0f);
    TEST_CHECK_TRUE(ctx, mods.move_speed_multiplier == 1.0f);
    TEST_CHECK_TRUE(ctx, !mods.suppress_sprint);
}

static void test_movement_spread(TestCaseContext *ctx)
{
    FpsAimState state = {0};
    FpsAimWeaponScope scope = create_test_scope();
    FpsAimModifiers mods = {0};

    state.blend = 1.0f;
    TEST_CHECK_OK(ctx, fps_aim_modifiers_calculate(&state, &scope, 7.5f, 7.5f, &mods));
    TEST_CHECK_TRUE(ctx, mods.movement_spread_degrees > 0.39f && mods.movement_spread_degrees < 0.41f);

    TEST_CHECK_OK(ctx, fps_aim_modifiers_calculate(&state, &scope, 3.75f, 7.5f, &mods));
    TEST_CHECK_TRUE(ctx, mods.movement_spread_degrees > 0.19f && mods.movement_spread_degrees < 0.21f);
}

static const TestCaseDesc k_modifier_cases[] = {
    {TEST_FPS_AIM_MODIFIERS_CASE_CALCULATE, test_calculate_modifiers},
    {TEST_FPS_AIM_MODIFIERS_CASE_DISABLED, test_disabled_scope},
    {TEST_FPS_AIM_MODIFIERS_CASE_MOVEMENT, test_movement_spread}
};

void test_fps_aim_modifiers_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_FPS_AIM_MODIFIERS_SUITE;
    suite.cases = k_modifier_cases;
    suite.case_count = sizeof(k_modifier_cases) / sizeof(k_modifier_cases[0]);
    test_runner_register_suite(runner, &suite);
}
