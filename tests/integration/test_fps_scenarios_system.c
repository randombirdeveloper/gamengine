#include "integration/test_fps_scenarios_system.h"
#include <string.h>
#include "core/core_defs.h"
#include "fixtures/fixture_fps_game.h"
#include "fixtures/fixture_fps_game_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_combat.h"
#include "game/fps_feedback_events.h"
#include "game/fps_game.h"
#include "game/fps_monster_defs.h"
#include "game/fps_training_target.h"
#include "game/fps_weapon_defs.h"
#include "integration/test_fps_scenarios_system_defs.h"

static void test_pause_clock_invariance(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    game->is_paused = true;
    Vec3 start_pos = game->player.position;
    uint32_t start_ammo = game->weapons.slots[FPS_WEAPON_AK47].current_mag;
    float start_elapsed = game->elapsed_seconds;
    for (uint32_t i = TEST_FPS_SCN_SYSTEM_U32_ZERO; i < TEST_FPS_SCN_SYSTEM_TICKS_30; i += TEST_FPS_SCN_SYSTEM_U32_ONE) {
        FpsGameInput input = {.move_forward = TEST_FPS_SCN_SYSTEM_F32_ONE, .fire = true, .switch_slot = FPS_WEAPON_AK47};
        TEST_CHECK_OK(ctx, fps_game_update(game, &input, TEST_FPS_SCN_SYSTEM_DT, NULL));
    }
    TEST_CHECK_FLOAT_NEAR(ctx, game->player.position.x, start_pos.x, 0.001f);
    TEST_CHECK_FLOAT_NEAR(ctx, game->player.position.z, start_pos.z, 0.001f);
    TEST_CHECK_U32_EQ(ctx, game->weapons.slots[FPS_WEAPON_AK47].current_mag, start_ammo);
    TEST_CHECK_FLOAT_NEAR(ctx, game->elapsed_seconds, start_elapsed, 0.001f);
    game->is_paused = false;
    FpsGameInput unpause_input = {.move_forward = TEST_FPS_SCN_SYSTEM_F32_ONE, .switch_slot = FPS_WEAPON_AK47};
    TEST_CHECK_OK(ctx, fps_game_update(game, &unpause_input, TEST_FPS_SCN_SYSTEM_DT, NULL));
    TEST_CHECK_TRUE(ctx, game->elapsed_seconds > start_elapsed);
    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static void test_variable_render_rate(TestCaseContext *ctx)
{
    FpsGame *game_a = NULL;
    FpsGame *game_b = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game_a));
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game_b));
    for (uint32_t i = TEST_FPS_SCN_SYSTEM_U32_ZERO; i < TEST_FPS_SCN_SYSTEM_TICKS_30; i += TEST_FPS_SCN_SYSTEM_U32_ONE) {
        FpsGameInput input = {.move_forward = 0.5f, .move_strafe = 0.2f, .switch_slot = FPS_WEAPON_AK47};
        TEST_CHECK_OK(ctx, fps_game_update(game_a, &input, TEST_FPS_SCN_SYSTEM_DT, NULL));
    }
    for (uint32_t b = TEST_FPS_SCN_SYSTEM_U32_ZERO; b < 6U; b += TEST_FPS_SCN_SYSTEM_U32_ONE) {
        for (uint32_t s = TEST_FPS_SCN_SYSTEM_U32_ZERO; s < 5U; s += TEST_FPS_SCN_SYSTEM_U32_ONE) {
            FpsGameInput input = {.move_forward = 0.5f, .move_strafe = 0.2f, .switch_slot = FPS_WEAPON_AK47};
            TEST_CHECK_OK(ctx, fps_game_update(game_b, &input, TEST_FPS_SCN_SYSTEM_DT, NULL));
        }
    }
    TEST_CHECK_FLOAT_NEAR(ctx, game_a->player.position.x, game_b->player.position.x, 0.0001f);
    TEST_CHECK_FLOAT_NEAR(ctx, game_a->player.position.z, game_b->player.position.z, 0.0001f);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)game_a->tick, (uint32_t)game_b->tick);
    TEST_CHECK_OK(ctx, fps_game_destroy(game_a));
    TEST_CHECK_OK(ctx, fps_game_destroy(game_b));
}

static void test_restart_clean_teardown(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    uint32_t gen_before = game->session_generation;
    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_weapon_switch_slot(&game->weapons, FPS_WEAPON_GLOCK, &audio));
    FpsGameInput fire_input = {.fire = true, .switch_slot = FPS_WEAPON_GLOCK};
    TEST_CHECK_OK(ctx, fps_game_update(game, &fire_input, TEST_FPS_SCN_SYSTEM_DT, NULL));
    FpsGameInput reload_input = {.reload = true, .switch_slot = FPS_WEAPON_GLOCK};
    TEST_CHECK_OK(ctx, fps_game_update(game, &reload_input, TEST_FPS_SCN_SYSTEM_DT, NULL));
    TEST_CHECK_TRUE(ctx, game->weapons.slots[FPS_WEAPON_GLOCK].is_reloading);
    TEST_CHECK_OK(ctx, fps_game_restart(game));
    TEST_CHECK_TRUE(ctx, game->session_generation > gen_before);
    TEST_CHECK_U32_EQ(ctx, game->player.health, TEST_FPS_SCN_SYSTEM_PLAYER_HP);
    TEST_CHECK_FALSE(ctx, game->weapons.slots[FPS_WEAPON_GLOCK].is_reloading);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)game->tick, TEST_FPS_SCN_SYSTEM_U32_ZERO);
    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static void test_victory_training_isolation(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    Vec3 mission_pos = game->player.position;
    mission_pos.z += TEST_FPS_SCN_SYSTEM_OFFSET_Z;
    Vec3 target_pos = game->player.position;
    target_pos.x += TEST_FPS_SCN_SYSTEM_OFFSET_X;
    target_pos.z += TEST_FPS_SCN_SYSTEM_OFFSET_Z;
    TEST_CHECK_OK(ctx, fps_monster_init(&game->monsters[0], FPS_MONSTER_ZOMBIE, mission_pos, 0.0f));
    game->monsters[0].health = TEST_FPS_SCN_SYSTEM_MONSTER_HP;
    TEST_CHECK_OK(ctx, fps_training_target_init(&game->monsters[1], target_pos, TEST_FPS_SCN_SYSTEM_TARGET_HP));
    game->monster_count = 2U;
    FpsDamageRequest dmg_target = {
        .source_id = TEST_FPS_SCN_SYSTEM_SOURCE_TARGET,
        .weapon = FPS_WEAPON_AK47, .monster_index = 1,
        .target_generation = game->monsters[1].generation,
        .session_generation = game->session_generation, .damage = TEST_FPS_SCN_SYSTEM_DMG_150
    };
    TEST_CHECK_OK(ctx, fps_combat_apply_damage(game, &dmg_target, NULL));
    TEST_CHECK_OK(ctx, fps_training_target_reset(&game->monsters[1]));
    TEST_CHECK_U32_EQ(ctx, game->kill_count, 0U);
    TEST_CHECK_FALSE(ctx, game->is_victory);
    FpsDamageRequest dmg_mission = {
        .source_id = TEST_FPS_SCN_SYSTEM_SOURCE_MISSION,
        .weapon = FPS_WEAPON_AK47, .monster_index = 0,
        .target_generation = game->monsters[0].generation,
        .session_generation = game->session_generation, .damage = TEST_FPS_SCN_SYSTEM_DMG_100
    };
    TEST_CHECK_OK(ctx, fps_combat_apply_damage(game, &dmg_mission, NULL));
    FpsGameInput step_input = {.switch_slot = FPS_WEAPON_AK47};
    TEST_CHECK_OK(ctx, fps_game_update(game, &step_input, TEST_FPS_SCN_SYSTEM_DT, NULL));
    TEST_CHECK_U32_EQ(ctx, game->kill_count, 1U);
    TEST_CHECK_TRUE(ctx, game->is_victory);
    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static void test_stress_event_invariants(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    Vec3 target_pos = vec3_create(TEST_FPS_SCN_SYSTEM_F32_ZERO, TEST_FPS_SCN_SYSTEM_F32_ZERO, TEST_FPS_SCN_SYSTEM_TARGET_Z);
    TEST_CHECK_OK(ctx, fps_monster_init(&game->monsters[TEST_FPS_SCN_SYSTEM_U32_ZERO], FPS_MONSTER_ZOMBIE, target_pos, TEST_FPS_SCN_SYSTEM_F32_ZERO));
    game->monster_count = TEST_FPS_SCN_SYSTEM_U32_ONE;
    const FpsFeedbackConfig fb_config = FIXTURE_FPS_FEEDBACK_CONFIG;
    FpsFeedbackStream *stream = NULL;
    TEST_CHECK_OK(ctx, fps_feedback_create(ctx->allocator, &fb_config, &stream));
    uint32_t audio_events = TEST_FPS_SCN_SYSTEM_U32_ZERO;
    uint32_t vfx_events = TEST_FPS_SCN_SYSTEM_U32_ZERO;
    uint32_t hud_events = TEST_FPS_SCN_SYSTEM_U32_ZERO;
    for (uint32_t t = TEST_FPS_SCN_SYSTEM_U32_ONE; t <= TEST_FPS_SCN_SYSTEM_TICKS_STRESS; t += TEST_FPS_SCN_SYSTEM_U32_ONE) {
        FpsFeedbackBatch batch = { (uint64_t)t, game->session_generation, fb_config.per_tick };
        FpsFeedbackWriter writer = {0};
        TEST_CHECK_OK(ctx, fps_feedback_begin(stream, &batch, &writer));
        FpsGameInput input = {
            .move_forward = (t % TEST_FPS_SCN_SYSTEM_MOD_2 == TEST_FPS_SCN_SYSTEM_U32_ZERO) ? TEST_FPS_SCN_SYSTEM_MOVE_POS : TEST_FPS_SCN_SYSTEM_MOVE_NEG,
            .fire = (t % TEST_FPS_SCN_SYSTEM_MOD_4 == TEST_FPS_SCN_SYSTEM_U32_ZERO),
            .reload = (t % TEST_FPS_SCN_SYSTEM_MOD_40 == TEST_FPS_SCN_SYSTEM_U32_ZERO),
            .switch_slot = (t % TEST_FPS_SCN_SYSTEM_MOD_100 == TEST_FPS_SCN_SYSTEM_U32_ZERO) ? FPS_WEAPON_GLOCK : FPS_WEAPON_AK47
        };
        TEST_CHECK_OK(ctx, fps_game_update(game, &input, TEST_FPS_SCN_SYSTEM_DT, &writer));
        FpsFeedbackEvent ev = {0};
        bool has_ev = false;
        while (fps_feedback_next(stream, FPS_FEEDBACK_CONSUMER_AUDIO, &ev, &has_ev) == ENGINE_RESULT_OK && has_ev) {
            audio_events += TEST_FPS_SCN_SYSTEM_U32_ONE;
        }
        while (fps_feedback_next(stream, FPS_FEEDBACK_CONSUMER_VFX, &ev, &has_ev) == ENGINE_RESULT_OK && has_ev) {
            vfx_events += TEST_FPS_SCN_SYSTEM_U32_ONE;
        }
        while (fps_feedback_next(stream, FPS_FEEDBACK_CONSUMER_HUD, &ev, &has_ev) == ENGINE_RESULT_OK && has_ev) {
            hud_events += TEST_FPS_SCN_SYSTEM_U32_ONE;
        }
    }
    TEST_CHECK_TRUE(ctx, audio_events > TEST_FPS_SCN_SYSTEM_U32_ZERO);
    TEST_CHECK_TRUE(ctx, vfx_events > TEST_FPS_SCN_SYSTEM_U32_ZERO);
    TEST_CHECK_TRUE(ctx, hud_events > TEST_FPS_SCN_SYSTEM_U32_ZERO);
    TEST_CHECK_TRUE(ctx, game->kill_count <= TEST_FPS_SCN_SYSTEM_U32_ONE);
    TEST_CHECK_TRUE(ctx, game->weapons.slots[FPS_WEAPON_AK47].current_mag <= TEST_FPS_SCN_SYSTEM_AK_CAP);
    TEST_CHECK_TRUE(ctx, game->weapons.slots[FPS_WEAPON_GLOCK].current_mag <= TEST_FPS_SCN_SYSTEM_GLOCK_CAP);
    TEST_CHECK_OK(ctx, fps_feedback_destroy(stream));
    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static const TestCaseDesc CASES[] = {
    { TEST_FPS_SCN_SYSTEM_CASE_PAUSE, test_pause_clock_invariance },
    { TEST_FPS_SCN_SYSTEM_CASE_RENDER_STEP, test_variable_render_rate },
    { TEST_FPS_SCN_SYSTEM_CASE_RESTART, test_restart_clean_teardown },
    { TEST_FPS_SCN_SYSTEM_CASE_VICTORY, test_victory_training_isolation },
    { TEST_FPS_SCN_SYSTEM_CASE_STRESS, test_stress_event_invariants }
};

void test_fps_scenarios_system_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_FPS_SCN_SYSTEM_SUITE,
        .cases = CASES,
        .case_count = sizeof(CASES) / sizeof(CASES[INDEX_FIRST])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
