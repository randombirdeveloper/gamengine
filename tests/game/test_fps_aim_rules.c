#include "game/test_fps_aim_rules.h"
#include "framework/test_assertions.h"
#include "game/fps_aim_rules.h"
#include "game/test_fps_aim_rules_defs.h"

static void test_rules_allow(TestCaseContext *ctx)
{
    FpsAimRuleContext rctx = {0};
    FpsAimWeaponScope scope = {0};
    scope.enabled = true;
    scope.allow_airborne = false;
    scope.exit_on_reload = true;

    FpsAimRuleAction action = fps_aim_rules_evaluate(&rctx, &scope);
    TEST_CHECK_TRUE(ctx, action == FPS_AIM_RULE_ALLOW);

    TEST_CHECK_TRUE(ctx, fps_aim_rules_evaluate(NULL, &scope) == FPS_AIM_RULE_FORCE_EXIT);
}

static void test_rules_lifecycle(TestCaseContext *ctx)
{
    FpsAimRuleContext rctx = {0};
    FpsAimWeaponScope scope = {0};

    rctx.is_dead = true;
    TEST_CHECK_TRUE(ctx, fps_aim_rules_evaluate(&rctx, &scope) == FPS_AIM_RULE_FORCE_EXIT);
    rctx.is_dead = false;

    rctx.is_paused = true;
    TEST_CHECK_TRUE(ctx, fps_aim_rules_evaluate(&rctx, &scope) == FPS_AIM_RULE_FORCE_EXIT);
    rctx.is_paused = false;

    rctx.is_game_over = true;
    TEST_CHECK_TRUE(ctx, fps_aim_rules_evaluate(&rctx, &scope) == FPS_AIM_RULE_FORCE_EXIT);
    rctx.is_game_over = false;

    rctx.is_victory = true;
    TEST_CHECK_TRUE(ctx, fps_aim_rules_evaluate(&rctx, &scope) == FPS_AIM_RULE_FORCE_EXIT);
}

static void test_rules_actions(TestCaseContext *ctx)
{
    FpsAimRuleContext rctx = {0};
    FpsAimWeaponScope scope = {0};

    rctx.slot_switch_active = true;
    TEST_CHECK_TRUE(ctx, fps_aim_rules_evaluate(&rctx, &scope) == FPS_AIM_RULE_FORCE_EXIT);
    rctx.slot_switch_active = false;

    rctx.weapon_trick_active = true;
    TEST_CHECK_TRUE(ctx, fps_aim_rules_evaluate(&rctx, &scope) == FPS_AIM_RULE_FORCE_EXIT);
    rctx.weapon_trick_active = false;

    rctx.melee_active = true;
    TEST_CHECK_TRUE(ctx, fps_aim_rules_evaluate(&rctx, &scope) == FPS_AIM_RULE_FORCE_EXIT);
}

static void test_rules_gurney_hand(TestCaseContext *ctx)
{
    FpsAimRuleContext rctx = {0};
    FpsAimWeaponScope scope = {0};

    rctx.gurney_phase = 1;
    TEST_CHECK_TRUE(ctx, fps_aim_rules_evaluate(&rctx, &scope) == FPS_AIM_RULE_FORCE_EXIT);
    rctx.gurney_phase = 0;

    rctx.hand_interaction_phase = 2;
    TEST_CHECK_TRUE(ctx, fps_aim_rules_evaluate(&rctx, &scope) == FPS_AIM_RULE_FORCE_EXIT);
}

static void test_rules_airborne(TestCaseContext *ctx)
{
    FpsAimRuleContext rctx = {0};
    FpsAimWeaponScope scope = {0};
    rctx.is_airborne = true;

    scope.allow_airborne = false;
    TEST_CHECK_TRUE(ctx, fps_aim_rules_evaluate(&rctx, &scope) == FPS_AIM_RULE_FORCE_EXIT);

    scope.allow_airborne = true;
    TEST_CHECK_TRUE(ctx, fps_aim_rules_evaluate(&rctx, &scope) == FPS_AIM_RULE_ALLOW);
}

static void test_rules_reload(TestCaseContext *ctx)
{
    FpsAimRuleContext rctx = {0};
    FpsAimWeaponScope scope = {0};
    rctx.reload_active = true;

    scope.exit_on_reload = true;
    TEST_CHECK_TRUE(ctx, fps_aim_rules_evaluate(&rctx, &scope) == FPS_AIM_RULE_FORCE_EXIT);

    scope.exit_on_reload = false;
    TEST_CHECK_TRUE(ctx, fps_aim_rules_evaluate(&rctx, &scope) == FPS_AIM_RULE_ALLOW);
}

static const TestCaseDesc k_rules_cases[] = {
    {TEST_FPS_AIM_RULES_CASE_ALLOW, test_rules_allow},
    {TEST_FPS_AIM_RULES_CASE_LIFECYCLE, test_rules_lifecycle},
    {TEST_FPS_AIM_RULES_CASE_ACTIONS, test_rules_actions},
    {TEST_FPS_AIM_RULES_CASE_GURNEY_HAND, test_rules_gurney_hand},
    {TEST_FPS_AIM_RULES_CASE_AIRBORNE, test_rules_airborne},
    {TEST_FPS_AIM_RULES_CASE_RELOAD, test_rules_reload}
};

void test_fps_aim_rules_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_FPS_AIM_RULES_SUITE;
    suite.cases = k_rules_cases;
    suite.case_count = sizeof(k_rules_cases) / sizeof(k_rules_cases[0]);
    test_runner_register_suite(runner, &suite);
}
