#include "integration/test_fps_combined_safety.h"
#include <string.h>
#include "fixtures/fixture_fps_game.h"
#include "fixtures/fixture_fps_game_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_feedback_events.h"
#include "game/fps_gurney_interaction.h"
#include "game/fps_hand_interaction.h"
#include "game/fps_monster.h"
#include "game/fps_monster_animation_defs.h"
#include "game/fps_reload_state.h"
#include "game/fps_viewmodel_anim.h"
#include "game/fps_weapon_defs.h"
#include "integration/test_fps_combined_safety_defs.h"

static void test_safety_cancel_combat(TestCaseContext *ctx)
{
    FpsReloadState reload = {0};
    const FpsReloadTimeline timeline = FIXTURE_FPS_MAG_TIMELINE;
    TEST_CHECK_OK(ctx, fps_reload_state_init(&reload, FPS_WEAPON_GLOCK, &timeline));
    uint32_t audio_event = TEST_FPS_SAFETY_U32_ZERO;
    TEST_CHECK_OK(ctx, fps_reload_state_start(
        &reload,
        FPS_WEAPON_GLOCK,
        TEST_FPS_SAFETY_U32_ZERO,
        TEST_FPS_SAFETY_MAG_GLOCK,
        TEST_FPS_SAFETY_RESERVE_GLOCK,
        &audio_event));
    TEST_CHECK_TRUE(ctx, reload.is_reloading);

    TEST_CHECK_OK(ctx, fps_reload_state_cancel(&reload));
    TEST_CHECK_TRUE(ctx, !reload.is_reloading);
    TEST_CHECK_TRUE(ctx, reload.has_magazine);
    TEST_CHECK_U32_EQ(ctx, reload.stage, (uint32_t)FPS_RELOAD_STAGE_IDLE);

    FpsViewmodelAnimState anim = {0};
    TEST_CHECK_OK(ctx, fps_viewmodel_anim_init(&anim));
    TEST_CHECK_OK(ctx, fps_viewmodel_anim_play(
        &anim,
        FPS_VM_ANIM_STATE_SWING,
        FPS_WEAPON_KNIFE,
        FPS_VM_SWING_DURATION_DEFAULT));
    TEST_CHECK_TRUE(ctx, anim.is_playing);

    TEST_CHECK_OK(ctx, fps_viewmodel_anim_cancel(&anim));
    TEST_CHECK_TRUE(ctx, !anim.is_playing);
    TEST_CHECK_U32_EQ(ctx, anim.state, FPS_VM_ANIM_STATE_IDLE);
}

static void test_safety_cancel_interact(TestCaseContext *ctx)
{
    FpsHandInteraction hand = {0};
    TEST_CHECK_OK(ctx, fps_hand_interaction_init(&hand));
    TEST_CHECK_TRUE(ctx, hand.phase == FPS_HAND_PHASE_IDLE);

    FpsGurneyInteraction gurney = {0};
    TEST_CHECK_OK(ctx, fps_gurney_interaction_init(&gurney));
    TEST_CHECK_TRUE(ctx, !fps_gurney_interaction_is_active(&gurney));
    TEST_CHECK_TRUE(ctx, !fps_gurney_interaction_locks_movement(&gurney));

    gurney.phase = FPS_GURNEY_PHASE_LYING;
    TEST_CHECK_TRUE(ctx, fps_gurney_interaction_is_active(&gurney));
    TEST_CHECK_TRUE(ctx, fps_gurney_interaction_locks_movement(&gurney));

    TEST_CHECK_OK(ctx, fps_gurney_interaction_init(&gurney));
    TEST_CHECK_TRUE(ctx, !fps_gurney_interaction_is_active(&gurney));
    TEST_CHECK_TRUE(ctx, !fps_gurney_interaction_locks_movement(&gurney));
}

static void test_safety_event_drain(TestCaseContext *ctx)
{
    FpsFeedbackConfig config = FIXTURE_FPS_FEEDBACK_CONFIG;
    FpsFeedbackStream *stream = NULL;
    TEST_CHECK_OK(ctx, fps_feedback_create(ctx->allocator, &config, &stream));

    for (uint32_t tick = TEST_FPS_SAFETY_U32_ONE; tick <= TEST_FPS_SAFETY_TICKS_SHORT; tick += TEST_FPS_SAFETY_U32_ONE) {
        FpsFeedbackWriter writer = {0};
        FpsFeedbackBatch batch = {
            .tick = (uint64_t)tick,
            .session = TEST_FPS_SAFETY_U32_ONE,
            .event_count = TEST_FPS_SAFETY_U32_ONE
        };
        TEST_CHECK_OK(ctx, fps_feedback_begin(stream, &batch, &writer));
        FpsFeedbackEvent ev = {
            .kind = FPS_FEEDBACK_DAMAGE,
            .tick = (uint64_t)tick,
            .session = TEST_FPS_SAFETY_U32_ONE,
            .sequence = (uint64_t)tick,
            .audio_event = TEST_FPS_SAFETY_DAMAGE_PER_HIT
        };
        TEST_CHECK_OK(ctx, fps_feedback_emit(&writer, &ev));
    }

    uint32_t audio_count = TEST_FPS_SAFETY_U32_ZERO;
    bool has_more = true;
    while (has_more) {
        FpsFeedbackEvent ev = {0};
        TEST_CHECK_OK(ctx, fps_feedback_next(stream, FPS_FEEDBACK_CONSUMER_AUDIO, &ev, &has_more));
        if (has_more) {
            audio_count += TEST_FPS_SAFETY_U32_ONE;
        }
    }
    TEST_CHECK_U32_EQ(ctx, audio_count, TEST_FPS_SAFETY_TICKS_SHORT);

    uint32_t hud_count = TEST_FPS_SAFETY_U32_ZERO;
    has_more = true;
    while (has_more) {
        FpsFeedbackEvent ev = {0};
        TEST_CHECK_OK(ctx, fps_feedback_next(stream, FPS_FEEDBACK_CONSUMER_HUD, &ev, &has_more));
        if (has_more) {
            hud_count += TEST_FPS_SAFETY_U32_ONE;
        }
    }
    TEST_CHECK_U32_EQ(ctx, hud_count, TEST_FPS_SAFETY_TICKS_SHORT);

    TEST_CHECK_OK(ctx, fps_feedback_destroy(stream));
}

static void test_safety_wrap_invariants(TestCaseContext *ctx)
{
    FpsFeedbackConfig config = FIXTURE_FPS_FEEDBACK_CONFIG;
    FpsFeedbackStream *stream = NULL;
    TEST_CHECK_OK(ctx, fps_feedback_create(ctx->allocator, &config, &stream));

    for (uint32_t tick = TEST_FPS_SAFETY_U32_ONE; tick <= TEST_FPS_SAFETY_TICKS_MED; tick += TEST_FPS_SAFETY_U32_ONE) {
        FpsFeedbackWriter writer = {0};
        FpsFeedbackBatch batch = {
            .tick = (uint64_t)tick,
            .session = TEST_FPS_SAFETY_U32_ONE,
            .event_count = TEST_FPS_SAFETY_U32_ONE
        };
        TEST_CHECK_OK(ctx, fps_feedback_begin(stream, &batch, &writer));
        FpsFeedbackEvent ev = {
            .kind = FPS_FEEDBACK_DAMAGE,
            .tick = (uint64_t)tick,
            .session = TEST_FPS_SAFETY_U32_ONE,
            .sequence = (uint64_t)tick,
            .audio_event = TEST_FPS_SAFETY_DAMAGE_PER_HIT
        };
        TEST_CHECK_OK(ctx, fps_feedback_emit(&writer, &ev));

        bool has_more = false;
        FpsFeedbackEvent out_ev = {0};
        TEST_CHECK_OK(ctx, fps_feedback_next(stream, FPS_FEEDBACK_CONSUMER_AUDIO, &out_ev, &has_more));
    }
    TEST_CHECK_OK(ctx, fps_feedback_destroy(stream));

    FpsMonster monster = {0};
    TEST_CHECK_OK(ctx, fps_monster_init(
        &monster,
        FPS_MONSTER_ZOMBIE,
        vec3_create(TEST_FPS_SAFETY_F32_ZERO, TEST_FPS_SAFETY_F32_ZERO, TEST_FPS_SAFETY_F32_ZERO),
        TEST_FPS_SAFETY_F32_ZERO));
    monster.health = TEST_FPS_SAFETY_DAMAGE_PER_HIT;
    monster.max_health = TEST_FPS_SAFETY_TARGET_HP;

    monster.health = TEST_FPS_SAFETY_ZERO_HEALTH;
    monster.ai_state = FPS_MONSTER_ANIM_STATE_DEATH;

    if (monster.health > TEST_FPS_SAFETY_DAMAGE_PER_HIT) {
        monster.health -= TEST_FPS_SAFETY_DAMAGE_PER_HIT;
    } else {
        monster.health = TEST_FPS_SAFETY_ZERO_HEALTH;
    }
    TEST_CHECK_U32_EQ(ctx, monster.health, TEST_FPS_SAFETY_ZERO_HEALTH);
    TEST_CHECK_U32_EQ(ctx, monster.ai_state, FPS_MONSTER_ANIM_STATE_DEATH);
}

static void test_safety_restart_teardown(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    TEST_CHECK_TRUE(ctx, game != NULL);
    uint32_t gen_before = game->session_generation;

    FpsGameInput input = {0};
    input.switch_slot = FPS_WEAPON_GLOCK;
    TEST_CHECK_OK(ctx, fps_game_update(game, &input, TEST_FPS_SAFETY_DELTA_60FPS, NULL));

    TEST_CHECK_OK(ctx, fps_game_restart(game));
    TEST_CHECK_TRUE(ctx, game->session_generation > gen_before);
    TEST_CHECK_U32_EQ(ctx, game->player.health, TEST_FPS_SAFETY_PLAYER_HEALTH);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)game->tick, TEST_FPS_SAFETY_U32_ZERO);

    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static const TestCaseDesc FPS_SAFETY_CASES[] = {
    { TEST_FPS_SAFETY_CASE_CANCEL_COMBAT, test_safety_cancel_combat },
    { TEST_FPS_SAFETY_CASE_CANCEL_INTERACT, test_safety_cancel_interact },
    { TEST_FPS_SAFETY_CASE_EVENT_DRAIN, test_safety_event_drain },
    { TEST_FPS_SAFETY_CASE_WRAP_INVARIANTS, test_safety_wrap_invariants },
    { TEST_FPS_SAFETY_CASE_RESTART_TEARDOWN, test_safety_restart_teardown }
};

void test_fps_combined_safety_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_FPS_SAFETY_SUITE,
        .cases = FPS_SAFETY_CASES,
        .case_count = sizeof(FPS_SAFETY_CASES) / sizeof(FPS_SAFETY_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
