#include "game/test_fps_ui_feedback.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "game/fps_ui_feedback.h"
#include "game/fps_weapon_defs.h"
#include "game/test_fps_ui_feedback_defs.h"

static void test_feedback_init_and_guards(TestCaseContext *ctx)
{
    FpsUiFeedbackState state = {0};
    TEST_CHECK_RESULT(ctx, fps_ui_feedback_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, fps_ui_feedback_init(&state));
    TEST_CHECK_TRUE(ctx, state.is_initialized);

    float alpha = TEST_FPS_UI_FEEDBACK_DT_ZERO;
    TEST_CHECK_RESULT(ctx, fps_ui_feedback_get_tooltip_alpha(NULL, &alpha), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_feedback_get_tooltip_alpha(&state, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    bool active = false;
    Vec4 col = {0};
    TEST_CHECK_RESULT(ctx, fps_ui_feedback_get_hit_marker(NULL, &active, &col), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_feedback_get_hit_marker(&state, NULL, &col), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_feedback_get_hit_marker(&state, &active, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, fps_ui_feedback_get_damage_flash_alpha(NULL, &alpha), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_feedback_get_damage_flash_alpha(&state, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, fps_ui_feedback_get_slot_switch_alpha(NULL, &alpha), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_feedback_get_slot_switch_alpha(&state, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    FpsRenderSnapshot snapshot = {0};
    TEST_CHECK_RESULT(ctx, fps_ui_feedback_update(NULL, &snapshot, TEST_FPS_UI_FEEDBACK_DT_STEP, false), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_feedback_update(&state, NULL, TEST_FPS_UI_FEEDBACK_DT_STEP, false), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_feedback_update(&state, &snapshot, TEST_FPS_UI_FEEDBACK_DT_NEG, false), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_feedback_tooltip_fade(TestCaseContext *ctx)
{
    FpsUiFeedbackState state = {0};
    TEST_CHECK_OK(ctx, fps_ui_feedback_init(&state));
    FpsRenderSnapshot s = {0};

    float a = TEST_FPS_UI_FEEDBACK_DT_ZERO;
    TEST_CHECK_OK(ctx, fps_ui_feedback_get_tooltip_alpha(&state, &a));
    TEST_CHECK_TRUE(ctx, a <= TEST_FPS_UI_FEEDBACK_EPSILON);

    s.tooltip.is_visible = true;
    TEST_CHECK_OK(ctx, fps_ui_feedback_update(&state, &s, TEST_FPS_UI_FEEDBACK_DT_STEP, false));
    TEST_CHECK_OK(ctx, fps_ui_feedback_get_tooltip_alpha(&state, &a));
    TEST_CHECK_TRUE(ctx, a > TEST_FPS_UI_FEEDBACK_DT_ZERO);

    TEST_CHECK_OK(ctx, fps_ui_feedback_update(&state, &s, FPS_UI_FEEDBACK_FADE_IN_TIME, false));
    TEST_CHECK_OK(ctx, fps_ui_feedback_get_tooltip_alpha(&state, &a));
    TEST_CHECK_TRUE(ctx, a >= FPS_UI_FEEDBACK_F32_ONE - TEST_FPS_UI_FEEDBACK_EPSILON);

    s.tooltip.is_visible = false;
    TEST_CHECK_OK(ctx, fps_ui_feedback_update(&state, &s, FPS_UI_FEEDBACK_FADE_OUT_TIME, false));
    TEST_CHECK_OK(ctx, fps_ui_feedback_get_tooltip_alpha(&state, &a));
    TEST_CHECK_TRUE(ctx, a <= TEST_FPS_UI_FEEDBACK_EPSILON);
}

static void test_feedback_kill_hit_transitions(TestCaseContext *ctx)
{
    FpsUiFeedbackState state = {0};
    TEST_CHECK_OK(ctx, fps_ui_feedback_init(&state));
    FpsRenderSnapshot s = {0};
    s.player.health = TEST_FPS_UI_FEEDBACK_HEALTH_FULL;
    TEST_CHECK_OK(ctx, fps_ui_feedback_update(&state, &s, TEST_FPS_UI_FEEDBACK_DT_STEP, false));

    bool active = false;
    Vec4 col = {0};
    TEST_CHECK_OK(ctx, fps_ui_feedback_get_hit_marker(&state, &active, &col));
    TEST_CHECK_TRUE(ctx, !active);

    s.kill_count = TEST_FPS_UI_FEEDBACK_KILL_ONE;
    TEST_CHECK_OK(ctx, fps_ui_feedback_update(&state, &s, TEST_FPS_UI_FEEDBACK_DT_STEP, false));
    TEST_CHECK_OK(ctx, fps_ui_feedback_get_hit_marker(&state, &active, &col));
    TEST_CHECK_TRUE(ctx, active);
    TEST_CHECK_TRUE(ctx, col.x == FPS_UI_FEEDBACK_COLOR_KILL.x);

    TEST_CHECK_OK(ctx, fps_ui_feedback_update(&state, &s, FPS_UI_FEEDBACK_KILL_TIME, false));
    TEST_CHECK_OK(ctx, fps_ui_feedback_get_hit_marker(&state, &active, &col));
    TEST_CHECK_TRUE(ctx, !active);

    TEST_CHECK_RESULT(ctx, fps_ui_feedback_on_damage(NULL, TEST_FPS_UI_FEEDBACK_KILL_ONE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, fps_ui_feedback_on_damage(&state, TEST_FPS_UI_FEEDBACK_KILL_ONE));
    TEST_CHECK_OK(ctx, fps_ui_feedback_get_hit_marker(&state, &active, &col));
    TEST_CHECK_TRUE(ctx, active);
    TEST_CHECK_TRUE(ctx, col.x == FPS_UI_FEEDBACK_COLOR_HIT.x);
}

static void test_feedback_damage_and_slot(TestCaseContext *ctx)
{
    FpsUiFeedbackState state = {0};
    TEST_CHECK_OK(ctx, fps_ui_feedback_init(&state));
    FpsRenderSnapshot s = {0};
    s.player.health = TEST_FPS_UI_FEEDBACK_HEALTH_FULL;
    s.weapons.active_slot = TEST_FPS_UI_FEEDBACK_SLOT_ZERO;
    TEST_CHECK_OK(ctx, fps_ui_feedback_update(&state, &s, TEST_FPS_UI_FEEDBACK_DT_STEP, false));

    float dmg_a = TEST_FPS_UI_FEEDBACK_DT_ZERO;
    float slot_a = TEST_FPS_UI_FEEDBACK_DT_ZERO;
    TEST_CHECK_OK(ctx, fps_ui_feedback_get_damage_flash_alpha(&state, &dmg_a));
    TEST_CHECK_OK(ctx, fps_ui_feedback_get_slot_switch_alpha(&state, &slot_a));
    TEST_CHECK_TRUE(ctx, dmg_a <= TEST_FPS_UI_FEEDBACK_EPSILON);
    TEST_CHECK_TRUE(ctx, slot_a <= TEST_FPS_UI_FEEDBACK_EPSILON);

    s.player.health = TEST_FPS_UI_FEEDBACK_HEALTH_HURT;
    s.weapons.active_slot = TEST_FPS_UI_FEEDBACK_SLOT_ONE;
    TEST_CHECK_OK(ctx, fps_ui_feedback_update(&state, &s, TEST_FPS_UI_FEEDBACK_DT_STEP, false));

    TEST_CHECK_OK(ctx, fps_ui_feedback_get_damage_flash_alpha(&state, &dmg_a));
    TEST_CHECK_OK(ctx, fps_ui_feedback_get_slot_switch_alpha(&state, &slot_a));
    TEST_CHECK_TRUE(ctx, dmg_a > TEST_FPS_UI_FEEDBACK_DT_ZERO);
    TEST_CHECK_TRUE(ctx, slot_a > TEST_FPS_UI_FEEDBACK_DT_ZERO);

    TEST_CHECK_OK(ctx, fps_ui_feedback_update(&state, &s, FPS_UI_FEEDBACK_DAMAGE_FLASH_TIME, false));
    TEST_CHECK_OK(ctx, fps_ui_feedback_get_damage_flash_alpha(&state, &dmg_a));
    TEST_CHECK_TRUE(ctx, dmg_a <= TEST_FPS_UI_FEEDBACK_EPSILON);
}

static void test_feedback_low_ammo(TestCaseContext *ctx)
{
    FpsWeaponSettings settings = {0};
    settings.weapons[FPS_WEAPON_GLOCK].magazine_capacity = TEST_FPS_UI_FEEDBACK_MAG_FULL;
    settings.weapons[FPS_WEAPON_KNIFE].magazine_capacity = TEST_FPS_UI_FEEDBACK_MAG_EMPTY;

    FpsWeaponSlot slot = {0};
    slot.current_mag = TEST_FPS_UI_FEEDBACK_MAG_FULL;

    TEST_CHECK_TRUE(ctx, !fps_ui_feedback_is_low_ammo(&slot, &settings, FPS_WEAPON_GLOCK));
    TEST_CHECK_TRUE(ctx, !fps_ui_feedback_is_low_ammo(&slot, &settings, FPS_WEAPON_KNIFE));
    TEST_CHECK_TRUE(ctx, !fps_ui_feedback_is_low_ammo(NULL, &settings, FPS_WEAPON_GLOCK));
    TEST_CHECK_TRUE(ctx, !fps_ui_feedback_is_low_ammo(&slot, NULL, FPS_WEAPON_GLOCK));

    slot.current_mag = TEST_FPS_UI_FEEDBACK_MAG_LOW;
    TEST_CHECK_TRUE(ctx, fps_ui_feedback_is_low_ammo(&slot, &settings, FPS_WEAPON_GLOCK));

    slot.current_mag = TEST_FPS_UI_FEEDBACK_MAG_EMPTY;
    TEST_CHECK_TRUE(ctx, fps_ui_feedback_is_low_ammo(&slot, &settings, FPS_WEAPON_GLOCK));
}

static void test_feedback_reduced_motion(TestCaseContext *ctx)
{
    FpsUiFeedbackState state = {0};
    TEST_CHECK_OK(ctx, fps_ui_feedback_init(&state));
    TEST_CHECK_RESULT(ctx, fps_ui_feedback_set_reduced_motion(NULL, true), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, fps_ui_feedback_set_reduced_motion(&state, true));

    FpsRenderSnapshot s = {0};
    s.tooltip.is_visible = true;
    TEST_CHECK_OK(ctx, fps_ui_feedback_update(&state, &s, TEST_FPS_UI_FEEDBACK_DT_STEP, false));

    float a = TEST_FPS_UI_FEEDBACK_DT_ZERO;
    TEST_CHECK_OK(ctx, fps_ui_feedback_get_tooltip_alpha(&state, &a));
    TEST_CHECK_TRUE(ctx, a >= FPS_UI_FEEDBACK_F32_ONE - TEST_FPS_UI_FEEDBACK_EPSILON);

    s.tooltip.is_visible = false;
    TEST_CHECK_OK(ctx, fps_ui_feedback_update(&state, &s, TEST_FPS_UI_FEEDBACK_DT_STEP, false));
    TEST_CHECK_OK(ctx, fps_ui_feedback_get_tooltip_alpha(&state, &a));
    TEST_CHECK_TRUE(ctx, a <= TEST_FPS_UI_FEEDBACK_EPSILON);
}

static const TestCaseDesc FPS_UI_FEEDBACK_CASES[] = {
    { TEST_FPS_UI_FEEDBACK_CASE_GUARDS, test_feedback_init_and_guards },
    { TEST_FPS_UI_FEEDBACK_CASE_FADE, test_feedback_tooltip_fade },
    { TEST_FPS_UI_FEEDBACK_CASE_KILL, test_feedback_kill_hit_transitions },
    { TEST_FPS_UI_FEEDBACK_CASE_DAMAGE, test_feedback_damage_and_slot },
    { TEST_FPS_UI_FEEDBACK_CASE_AMMO, test_feedback_low_ammo },
    { TEST_FPS_UI_FEEDBACK_CASE_MOTION, test_feedback_reduced_motion }
};

void test_fps_ui_feedback_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_FPS_UI_FEEDBACK_SUITE,
        .cases = FPS_UI_FEEDBACK_CASES,
        .case_count = sizeof(FPS_UI_FEEDBACK_CASES) / sizeof(FPS_UI_FEEDBACK_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
