#include "game/test_fps_aim.h"
#include "framework/test_assertions.h"
#include "game/fps_aim.h"
#include "game/fps_defs.h"
#include "game/test_fps_aim_defs.h"

static FpsAimWeaponScope create_test_scope(void)
{
    FpsAimWeaponScope scope = {0};
    scope.enabled = true;
    scope.overlay = false;
    scope.stage_count = 2;
    scope.stages[0] = 1.35f;
    scope.stages[1] = 2.50f;
    scope.blend_seconds = 0.20f;
    scope.stage_blend_seconds = 0.10f;
    scope.scope_sensitivity = 1.0f;
    scope.kick_scale = 0.8f;
    scope.move_scale = 0.7f;
    scope.bob_scale = 0.15f;
    scope.spread_scale = 0.5f;
    scope.move_spread_degrees = 0.5f;
    scope.exit_on_reload = true;
    scope.allow_airborne = false;
    return scope;
}

static void test_init_and_reset(TestCaseContext *ctx)
{
    FpsAimState state;
    TEST_CHECK_OK(ctx, fps_aim_state_init(&state));
    TEST_CHECK_TRUE(ctx, state.phase == FPS_AIM_PHASE_IDLE);
    TEST_CHECK_TRUE(ctx, state.blend == FPS_AIM_BLEND_MIN);
    TEST_CHECK_TRUE(ctx, state.zoom_stage == 0);
    TEST_CHECK_FALSE(ctx, state.toggle_latched);

    state.blend = 0.5f;
    state.phase = FPS_AIM_PHASE_AIMED;
    state.toggle_latched = true;
    TEST_CHECK_OK(ctx, fps_aim_state_reset(&state));
    TEST_CHECK_TRUE(ctx, state.phase == FPS_AIM_PHASE_IDLE);
    TEST_CHECK_TRUE(ctx, state.blend == FPS_AIM_BLEND_MIN);
    TEST_CHECK_FALSE(ctx, state.toggle_latched);

    TEST_CHECK_RESULT(ctx, fps_aim_state_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_aim_state_reset(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_hold_progression(TestCaseContext *ctx)
{
    FpsAimState state;
    TEST_CHECK_OK(ctx, fps_aim_state_init(&state));
    FpsAimWeaponScope scope = create_test_scope();
    FpsAimSettings settings = {FPS_AIM_MODE_HOLD, 0.1f, 0.15f, 1.0f};
    FpsAimInput input = {0};
    input.aim_held = true;

    TEST_CHECK_OK(ctx, fps_aim_update(&state, &input, &scope, &settings, 0, false, false, 0.10f));
    TEST_CHECK_TRUE(ctx, state.phase == FPS_AIM_PHASE_ENTERING);
    TEST_CHECK_TRUE(ctx, state.blend > 0.49f && state.blend < 0.51f);

    TEST_CHECK_OK(ctx, fps_aim_update(&state, &input, &scope, &settings, 0, false, false, 0.15f));
    TEST_CHECK_TRUE(ctx, state.phase == FPS_AIM_PHASE_AIMED);
    TEST_CHECK_TRUE(ctx, state.blend == FPS_AIM_BLEND_MAX);

    input.aim_held = false;
    TEST_CHECK_OK(ctx, fps_aim_update(&state, &input, &scope, &settings, 0, false, false, 0.10f));
    TEST_CHECK_TRUE(ctx, state.phase == FPS_AIM_PHASE_EXITING);
    TEST_CHECK_TRUE(ctx, state.blend > 0.49f && state.blend < 0.51f);

    TEST_CHECK_OK(ctx, fps_aim_update(&state, &input, &scope, &settings, 0, false, false, 0.15f));
    TEST_CHECK_TRUE(ctx, state.phase == FPS_AIM_PHASE_IDLE);
    TEST_CHECK_TRUE(ctx, state.blend == FPS_AIM_BLEND_MIN);
}

static void test_toggle_latching(TestCaseContext *ctx)
{
    FpsAimState state;
    TEST_CHECK_OK(ctx, fps_aim_state_init(&state));
    FpsAimWeaponScope scope = create_test_scope();
    FpsAimSettings settings = {FPS_AIM_MODE_TOGGLE, 0.1f, 0.15f, 1.0f};
    FpsAimInput input = {0};
    input.aim_pressed = true;

    TEST_CHECK_OK(ctx, fps_aim_update(&state, &input, &scope, &settings, 0, false, false, 0.10f));
    TEST_CHECK_TRUE(ctx, state.toggle_latched);

    input.aim_pressed = false;
    TEST_CHECK_OK(ctx, fps_aim_update(&state, &input, &scope, &settings, 0, false, false, 0.15f));
    TEST_CHECK_TRUE(ctx, state.blend == FPS_AIM_BLEND_MAX);
    TEST_CHECK_TRUE(ctx, state.phase == FPS_AIM_PHASE_AIMED);

    input.aim_pressed = true;
    TEST_CHECK_OK(ctx, fps_aim_update(&state, &input, &scope, &settings, 0, false, false, 0.10f));
    TEST_CHECK_FALSE(ctx, state.toggle_latched);

    input.aim_pressed = false;
    TEST_CHECK_OK(ctx, fps_aim_update(&state, &input, &scope, &settings, 0, false, false, 0.15f));
    TEST_CHECK_TRUE(ctx, state.blend == FPS_AIM_BLEND_MIN);
    TEST_CHECK_TRUE(ctx, state.phase == FPS_AIM_PHASE_IDLE);
}

static void test_zoom_stages(TestCaseContext *ctx)
{
    FpsAimState state;
    TEST_CHECK_OK(ctx, fps_aim_state_init(&state));
    FpsAimWeaponScope scope = create_test_scope();
    FpsAimSettings settings = {FPS_AIM_MODE_HOLD, 0.1f, 0.15f, 1.0f};
    FpsAimInput input = {0};
    input.aim_held = true;

    TEST_CHECK_OK(ctx, fps_aim_update(&state, &input, &scope, &settings, 0, false, false, 0.20f));
    TEST_CHECK_TRUE(ctx, state.zoom_stage == 0);

    input.zoom_cycle = true;
    TEST_CHECK_OK(ctx, fps_aim_update(&state, &input, &scope, &settings, 0, false, false, 0.016f));
    TEST_CHECK_TRUE(ctx, state.zoom_stage == 1);

    TEST_CHECK_OK(ctx, fps_aim_update(&state, &input, &scope, &settings, 0, false, false, 0.016f));
    TEST_CHECK_TRUE(ctx, state.zoom_stage == 0);

    input.zoom_cycle = false;
    input.zoom_step = 1;
    TEST_CHECK_OK(ctx, fps_aim_update(&state, &input, &scope, &settings, 0, false, false, 0.016f));
    TEST_CHECK_TRUE(ctx, state.zoom_stage == 1);

    input.zoom_step = 1;
    TEST_CHECK_OK(ctx, fps_aim_update(&state, &input, &scope, &settings, 0, false, false, 0.016f));
    TEST_CHECK_TRUE(ctx, state.zoom_stage == 1);

    input.zoom_step = -1;
    TEST_CHECK_OK(ctx, fps_aim_update(&state, &input, &scope, &settings, 0, false, false, 0.016f));
    TEST_CHECK_TRUE(ctx, state.zoom_stage == 0);
}

static void test_disabled_scope(TestCaseContext *ctx)
{
    FpsAimState state;
    TEST_CHECK_OK(ctx, fps_aim_state_init(&state));
    FpsAimWeaponScope scope = create_test_scope();
    scope.enabled = false;
    FpsAimSettings settings = {FPS_AIM_MODE_HOLD, 0.1f, 0.15f, 1.0f};
    FpsAimInput input = {0};
    input.aim_held = true;

    TEST_CHECK_OK(ctx, fps_aim_update(&state, &input, &scope, &settings, 0, false, false, 0.10f));
    TEST_CHECK_TRUE(ctx, state.phase == FPS_AIM_PHASE_IDLE);
    TEST_CHECK_TRUE(ctx, state.blend == FPS_AIM_BLEND_MIN);
}

static void test_weapon_switch(TestCaseContext *ctx)
{
    FpsAimState state;
    TEST_CHECK_OK(ctx, fps_aim_state_init(&state));
    FpsAimWeaponScope scope = create_test_scope();
    FpsAimSettings settings = {FPS_AIM_MODE_HOLD, 0.1f, 0.15f, 1.0f};
    FpsAimInput input = {0};
    input.aim_held = true;

    TEST_CHECK_OK(ctx, fps_aim_update(&state, &input, &scope, &settings, 0, false, false, 0.20f));
    TEST_CHECK_TRUE(ctx, state.phase == FPS_AIM_PHASE_AIMED);

    TEST_CHECK_OK(ctx, fps_aim_update(&state, &input, &scope, &settings, 1, false, false, 0.016f));
    TEST_CHECK_TRUE(ctx, state.blend == FPS_AIM_BLEND_MIN);
    TEST_CHECK_TRUE(ctx, state.weapon_type_latched == 1);
}

static void test_magnification(TestCaseContext *ctx)
{
    FpsAimState state;
    TEST_CHECK_OK(ctx, fps_aim_state_init(&state));
    FpsAimWeaponScope scope = create_test_scope();
    state.zoom_stage = 0;
    state.blend = 0.0f;
    float mag0 = fps_aim_get_current_magnification(&state, &scope);
    TEST_CHECK_TRUE(ctx, mag0 == 1.0f);

    state.blend = 1.0f;
    float mag1 = fps_aim_get_current_magnification(&state, &scope);
    TEST_CHECK_TRUE(ctx, mag1 > 1.34f && mag1 < 1.36f);

    state.zoom_stage = 1;
    float mag2 = fps_aim_get_current_magnification(&state, &scope);
    TEST_CHECK_TRUE(ctx, mag2 > 2.49f && mag2 < 2.51f);
}

static void test_default_weapon_scopes(TestCaseContext *ctx)
{
    FpsAimWeaponScope ak_scope;
    TEST_CHECK_OK(ctx, fps_aim_get_default_weapon_scope(FPS_WEAPON_AK47, &ak_scope));
    TEST_CHECK_TRUE(ctx, ak_scope.enabled);
    TEST_CHECK_FALSE(ctx, ak_scope.overlay);
    TEST_CHECK_TRUE(ctx, ak_scope.stage_count == 1);
    TEST_CHECK_TRUE(ctx, ak_scope.stages[0] > 1.34f && ak_scope.stages[0] < 1.36f);

    FpsAimWeaponScope sniper_scope;
    TEST_CHECK_OK(ctx, fps_aim_get_default_weapon_scope(FPS_WEAPON_SNIPER, &sniper_scope));
    TEST_CHECK_TRUE(ctx, sniper_scope.enabled);
    TEST_CHECK_TRUE(ctx, sniper_scope.overlay);
    TEST_CHECK_TRUE(ctx, sniper_scope.stage_count == 2);
    TEST_CHECK_TRUE(ctx, sniper_scope.stages[0] > 3.99f && sniper_scope.stages[0] < 4.01f);
    TEST_CHECK_TRUE(ctx, sniper_scope.stages[1] > 7.99f && sniper_scope.stages[1] < 8.01f);

    FpsAimWeaponScope knife_scope;
    TEST_CHECK_OK(ctx, fps_aim_get_default_weapon_scope(FPS_WEAPON_KNIFE, &knife_scope));
    TEST_CHECK_FALSE(ctx, knife_scope.enabled);

    FpsAimWeaponScope shotgun_scope;
    TEST_CHECK_OK(ctx, fps_aim_get_default_weapon_scope(FPS_WEAPON_SHOTGUN, &shotgun_scope));
    TEST_CHECK_FALSE(ctx, shotgun_scope.enabled);

    TEST_CHECK_RESULT(ctx, fps_aim_get_default_weapon_scope(0, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_aim_cases[] = {
    {TEST_FPS_AIM_CASE_INIT_RESET, test_init_and_reset},
    {TEST_FPS_AIM_CASE_HOLD, test_hold_progression},
    {TEST_FPS_AIM_CASE_TOGGLE, test_toggle_latching},
    {TEST_FPS_AIM_CASE_ZOOM, test_zoom_stages},
    {TEST_FPS_AIM_CASE_DISABLED, test_disabled_scope},
    {TEST_FPS_AIM_CASE_WEAPON_SWITCH, test_weapon_switch},
    {TEST_FPS_AIM_CASE_MAGNIFICATION, test_magnification},
    {TEST_FPS_AIM_CASE_DEFAULT_SCOPES, test_default_weapon_scopes}
};

void test_fps_aim_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_FPS_AIM_SUITE;
    suite.cases = k_aim_cases;
    suite.case_count = sizeof(k_aim_cases) / sizeof(k_aim_cases[0]);
    test_runner_register_suite(runner, &suite);
}
