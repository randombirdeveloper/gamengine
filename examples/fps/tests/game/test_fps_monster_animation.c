#include "game/test_fps_monster_animation.h"
#include <string.h>
#include <math.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_defs.h"
#include "game/fps_monster_animation.h"
#include "game/test_fps_monster_animation_defs.h"

static void test_state_transitions_and_reset(TestCaseContext *ctx)
{
    FpsMonsterAnimController ctrl = {0};
    TEST_CHECK_OK(ctx, fps_monster_anim_init(&ctrl));
    TEST_CHECK_U32_EQ(ctx, ctrl.anim_state, FPS_MONSTER_ANIM_STATE_IDLE);

    bool deal_dmg = false;
    bool score_death = false;
    TEST_CHECK_OK(ctx, fps_monster_anim_update(&ctrl, FPS_AI_STATE_CHASE, TEST_MONSTER_ANIM_DT_STEP, false, &deal_dmg, &score_death));
    TEST_CHECK_U32_EQ(ctx, ctrl.anim_state, FPS_MONSTER_ANIM_STATE_CHASE);
    TEST_CHECK_FALSE(ctx, deal_dmg);
    TEST_CHECK_FALSE(ctx, score_death);

    TEST_CHECK_OK(ctx, fps_monster_anim_update(&ctrl, FPS_AI_STATE_HURT, TEST_MONSTER_ANIM_DT_STEP, false, &deal_dmg, &score_death));
    TEST_CHECK_U32_EQ(ctx, ctrl.anim_state, FPS_MONSTER_ANIM_STATE_HIT);

    TEST_CHECK_OK(ctx, fps_monster_anim_reset(&ctrl));
    TEST_CHECK_U32_EQ(ctx, ctrl.anim_state, FPS_MONSTER_ANIM_STATE_IDLE);
}

static void test_attack_marker_single_damage(TestCaseContext *ctx)
{
    FpsMonsterAnimController ctrl = {0};
    TEST_CHECK_OK(ctx, fps_monster_anim_init(&ctrl));

    bool deal_dmg = false;
    bool score_death = false;
    TEST_CHECK_OK(ctx, fps_monster_anim_update(&ctrl, FPS_AI_STATE_ATTACK, TEST_MONSTER_ANIM_DT_STEP, true, &deal_dmg, &score_death));
    TEST_CHECK_U32_EQ(ctx, ctrl.anim_state, FPS_MONSTER_ANIM_STATE_ATTACK);
    TEST_CHECK_FALSE(ctx, deal_dmg);

    TEST_CHECK_OK(ctx, fps_monster_anim_update(&ctrl, FPS_AI_STATE_ATTACK, TEST_MONSTER_ANIM_DT_LARGE, true, &deal_dmg, &score_death));
    TEST_CHECK_TRUE(ctx, deal_dmg);

    TEST_CHECK_OK(ctx, fps_monster_anim_update(&ctrl, FPS_AI_STATE_ATTACK, TEST_MONSTER_ANIM_DT_STEP, true, &deal_dmg, &score_death));
    TEST_CHECK_FALSE(ctx, deal_dmg);
}

static void test_death_single_scoring(TestCaseContext *ctx)
{
    FpsMonsterAnimController ctrl = {0};
    TEST_CHECK_OK(ctx, fps_monster_anim_init(&ctrl));

    bool deal_dmg = false;
    bool score_death = false;
    TEST_CHECK_OK(ctx, fps_monster_anim_update(&ctrl, FPS_AI_STATE_DEAD, TEST_MONSTER_ANIM_DT_STEP, false, &deal_dmg, &score_death));
    TEST_CHECK_U32_EQ(ctx, ctrl.anim_state, FPS_MONSTER_ANIM_STATE_DEATH);
    TEST_CHECK_TRUE(ctx, score_death);

    TEST_CHECK_OK(ctx, fps_monster_anim_update(&ctrl, FPS_AI_STATE_DEAD, TEST_MONSTER_ANIM_DT_STEP, false, &deal_dmg, &score_death));
    TEST_CHECK_FALSE(ctx, score_death);
}

static void test_invalid_argument_guards(TestCaseContext *ctx)
{
    FpsMonsterAnimController ctrl = {0};
    FpsMonsterAnimationTiming timing = {FPS_F32_HALF, FPS_F32_ONE, FPS_F32_HALF, FPS_F32_ONE};
    TEST_CHECK_OK(ctx, fps_monster_anim_set_timing(&ctrl, &timing));
    TEST_CHECK_RESULT(ctx, fps_monster_anim_set_timing(NULL, &timing), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_monster_anim_set_timing(&ctrl, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    timing.attack_marker = FPS_F32_TWO;
    TEST_CHECK_RESULT(ctx, fps_monster_anim_set_timing(&ctrl, &timing), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    timing.attack_marker = NAN;
    TEST_CHECK_RESULT(ctx, fps_monster_anim_set_timing(&ctrl, &timing), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    bool deal_dmg = false;
    bool score_death = false;

    TEST_CHECK_RESULT(ctx, fps_monster_anim_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_monster_anim_reset(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_monster_anim_update(NULL, FPS_AI_STATE_IDLE, TEST_MONSTER_ANIM_DT_STEP, false, &deal_dmg, &score_death), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_monster_anim_update(&ctrl, FPS_AI_STATE_IDLE, TEST_MONSTER_ANIM_DT_INVALID, false, &deal_dmg, &score_death), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_monster_anim_update(&ctrl, FPS_AI_STATE_IDLE, TEST_MONSTER_ANIM_DT_STEP, false, NULL, &score_death), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_monster_anim_update(&ctrl, FPS_AI_STATE_IDLE, TEST_MONSTER_ANIM_DT_STEP, false, &deal_dmg, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

void test_fps_monster_animation_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_MONSTER_ANIM_CASE_TRANSITIONS, test_state_transitions_and_reset},
        {TEST_MONSTER_ANIM_CASE_ATTACK_WINDOW, test_attack_marker_single_damage},
        {TEST_MONSTER_ANIM_CASE_DEATH, test_death_single_scoring},
        {TEST_MONSTER_ANIM_CASE_GUARDS, test_invalid_argument_guards}
    };
    TestSuiteDesc suite = {TEST_MONSTER_ANIM_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
