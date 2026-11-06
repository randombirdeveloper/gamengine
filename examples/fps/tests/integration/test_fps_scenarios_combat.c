#include "integration/test_fps_scenarios_combat.h"
#include "core/core_defs.h"
#include "fixtures/fixture_fps_game.h"
#include "fixtures/fixture_fps_game_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_combat.h"
#include "game/fps_feedback_events.h"
#include "game/fps_game.h"
#include "game/fps_monster_defs.h"
#include "game/fps_shot.h"
#include "game/fps_weapon_defs.h"
#include "game/fps_weapon_settings_defs.h"
#include "integration/test_fps_scenarios_combat_defs.h"

static void test_glock_single_shot(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_weapon_switch_slot(&game->weapons, FPS_WEAPON_GLOCK, &audio));
    Vec3 target_pos = game->player.position;
    target_pos.z += TEST_FPS_SCN_COMBAT_TARGET_Z;
    TEST_CHECK_OK(ctx, fps_monster_init(&game->monsters[TEST_FPS_SCN_COMBAT_U32_ZERO], FPS_MONSTER_ZOMBIE, target_pos, TEST_FPS_SCN_COMBAT_F32_ZERO));
    game->monster_count = TEST_FPS_SCN_COMBAT_U32_ONE;
    FpsGameInput input = {.fire = true, .switch_slot = FPS_WEAPON_GLOCK};
    TEST_CHECK_OK(ctx, fps_game_update(game, &input, TEST_FPS_SCN_COMBAT_DT, NULL));
    TEST_CHECK_U32_EQ(ctx, game->weapons.slots[FPS_WEAPON_GLOCK].current_mag, TEST_FPS_SCN_COMBAT_GLOCK_EXPECTED);
    TEST_CHECK_TRUE(ctx, game->monsters[TEST_FPS_SCN_COMBAT_U32_ZERO].health < TEST_FPS_SCN_COMBAT_TARGET_HP);
    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static void test_ak_burst_recoil(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_weapon_switch_slot(&game->weapons, FPS_WEAPON_AK47, &audio));
    Vec3 target_pos = game->player.position;
    target_pos.z += TEST_FPS_SCN_COMBAT_TARGET_Z;
    TEST_CHECK_OK(ctx, fps_monster_init(&game->monsters[TEST_FPS_SCN_COMBAT_U32_ZERO], FPS_MONSTER_ZOMBIE, target_pos, TEST_FPS_SCN_COMBAT_F32_ZERO));
    game->monsters[TEST_FPS_SCN_COMBAT_U32_ZERO].health = TEST_FPS_SCN_COMBAT_HIGH_HP;
    game->monster_count = TEST_FPS_SCN_COMBAT_U32_ONE;
    float start_pitch = game->player.pitch_degrees;
    for (uint32_t i = TEST_FPS_SCN_COMBAT_U32_ZERO; i < TEST_FPS_SCN_COMBAT_BURST_SHOTS; i += TEST_FPS_SCN_COMBAT_U32_ONE) {
        game->weapons.slots[FPS_WEAPON_AK47].fire_timer = TEST_FPS_SCN_COMBAT_DT_ZERO;
        FpsGameInput input = {.fire = true, .switch_slot = FPS_WEAPON_AK47};
        TEST_CHECK_OK(ctx, fps_game_update(game, &input, TEST_FPS_SCN_COMBAT_DT, NULL));
    }
    TEST_CHECK_U32_EQ(ctx, game->weapons.slots[FPS_WEAPON_AK47].current_mag, TEST_FPS_SCN_COMBAT_AK_EXPECTED);
    TEST_CHECK_TRUE(ctx, game->player.pitch_degrees > start_pitch || game->weapons.recoil.pitch_degrees > 0.0f);
    uint32_t total_ammo = game->weapons.slots[FPS_WEAPON_AK47].current_mag + game->weapons.slots[FPS_WEAPON_AK47].reserve_ammo;
    TEST_CHECK_U32_EQ(ctx, total_ammo, TEST_FPS_SCN_COMBAT_AK_EXPECTED + TEST_FPS_SCN_COMBAT_AK_RESERVE);
    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static void test_shotgun_pellets_kill(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_weapon_switch_slot(&game->weapons, FPS_WEAPON_SHOTGUN, &audio));
    Vec3 target_pos = game->player.position;
    target_pos.z += TEST_FPS_SCN_COMBAT_TARGET_Z;
    TEST_CHECK_OK(ctx, fps_monster_init(&game->monsters[TEST_FPS_SCN_COMBAT_U32_ZERO], FPS_MONSTER_ZOMBIE, target_pos, TEST_FPS_SCN_COMBAT_F32_ZERO));
    game->monsters[TEST_FPS_SCN_COMBAT_U32_ZERO].health = 10U;
    game->monster_count = TEST_FPS_SCN_COMBAT_U32_ONE;
    FpsDamageRequest dmg = {
        .source_id = 1U, .weapon = FPS_WEAPON_SHOTGUN, .monster_index = 0,
        .target_generation = game->monsters[0].generation,
        .session_generation = game->session_generation, .damage = 50U
    };
    TEST_CHECK_OK(ctx, fps_combat_apply_damage(game, &dmg, NULL));
    TEST_CHECK_U32_EQ(ctx, game->monsters[TEST_FPS_SCN_COMBAT_U32_ZERO].health, TEST_FPS_SCN_COMBAT_U32_ZERO);
    TEST_CHECK_U32_EQ(ctx, game->kill_count, TEST_FPS_SCN_COMBAT_U32_ONE);
    for (uint32_t t = TEST_FPS_SCN_COMBAT_U32_ZERO; t < TEST_FPS_SCN_COMBAT_U32_FIVE; t += TEST_FPS_SCN_COMBAT_U32_ONE) {
        FpsGameInput idle_input = {.switch_slot = FPS_WEAPON_SHOTGUN};
        TEST_CHECK_OK(ctx, fps_game_update(game, &idle_input, TEST_FPS_SCN_COMBAT_DT, NULL));
    }
    TEST_CHECK_U32_EQ(ctx, game->kill_count, TEST_FPS_SCN_COMBAT_U32_ONE);
    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static void test_wall_cover_occlusion(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    game->hospital.doors[TEST_FPS_SCN_COMBAT_U32_ZERO].is_open = false;
    Vec3 target_pos = game->player.position;
    target_pos.z += TEST_FPS_SCN_COMBAT_COVER_TARGET_Z;
    TEST_CHECK_OK(ctx, fps_monster_init(&game->monsters[TEST_FPS_SCN_COMBAT_U32_ZERO], FPS_MONSTER_ZOMBIE, target_pos, TEST_FPS_SCN_COMBAT_F32_ZERO));
    game->monster_count = TEST_FPS_SCN_COMBAT_U32_ONE;
    uint32_t initial_health = game->monsters[TEST_FPS_SCN_COMBAT_U32_ZERO].health;
    FpsGameInput input = {.fire = true, .switch_slot = FPS_WEAPON_AK47};
    TEST_CHECK_OK(ctx, fps_game_update(game, &input, TEST_FPS_SCN_COMBAT_DT, NULL));
    TEST_CHECK_U32_EQ(ctx, game->monsters[TEST_FPS_SCN_COMBAT_U32_ZERO].health, initial_health);
    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static void test_reload_cancel_matrix(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_weapon_switch_slot(&game->weapons, FPS_WEAPON_GLOCK, &audio));
    FpsGameInput fire_input = {.fire = true, .switch_slot = FPS_WEAPON_GLOCK};
    TEST_CHECK_OK(ctx, fps_game_update(game, &fire_input, TEST_FPS_SCN_COMBAT_DT, NULL));
    TEST_CHECK_U32_EQ(ctx, game->weapons.slots[FPS_WEAPON_GLOCK].current_mag, TEST_FPS_SCN_COMBAT_GLOCK_EXPECTED);
    FpsGameInput reload_input = {.reload = true, .switch_slot = FPS_WEAPON_GLOCK};
    TEST_CHECK_OK(ctx, fps_game_update(game, &reload_input, TEST_FPS_SCN_COMBAT_DT, NULL));
    TEST_CHECK_TRUE(ctx, game->weapons.slots[FPS_WEAPON_GLOCK].is_reloading);
    FpsGameInput switch_input = {.switch_slot = FPS_WEAPON_AK47};
    TEST_CHECK_OK(ctx, fps_game_update(game, &switch_input, TEST_FPS_SCN_COMBAT_DT, NULL));
    TEST_CHECK_FALSE(ctx, game->weapons.slots[FPS_WEAPON_GLOCK].is_reloading);
    TEST_CHECK_U32_EQ(ctx, game->weapons.slots[FPS_WEAPON_GLOCK].current_mag, TEST_FPS_SCN_COMBAT_GLOCK_EXPECTED);
    TEST_CHECK_U32_EQ(ctx, game->weapons.active_slot, FPS_WEAPON_AK47);
    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static void test_duplicate_shot_safety(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    Vec3 target_pos = game->player.position;
    target_pos.z += TEST_FPS_SCN_COMBAT_TARGET_Z;
    TEST_CHECK_OK(ctx, fps_monster_init(&game->monsters[TEST_FPS_SCN_COMBAT_U32_ZERO], FPS_MONSTER_ZOMBIE, target_pos, TEST_FPS_SCN_COMBAT_F32_ZERO));
    game->monsters[TEST_FPS_SCN_COMBAT_U32_ZERO].health = TEST_FPS_SCN_COMBAT_TARGET_HP;
    game->monster_count = TEST_FPS_SCN_COMBAT_U32_ONE;
    FpsDamageRequest dmg = {
        .source_id = TEST_FPS_SCN_COMBAT_SOURCE_ID_42, .weapon = FPS_WEAPON_GLOCK, .monster_index = 0,
        .target_generation = game->monsters[0].generation,
        .session_generation = game->session_generation, .damage = TEST_FPS_SCN_COMBAT_DMG_25
    };
    TEST_CHECK_OK(ctx, fps_combat_apply_damage(game, &dmg, NULL));
    uint32_t hp_after_first = game->monsters[TEST_FPS_SCN_COMBAT_U32_ZERO].health;
    TEST_CHECK_U32_EQ(ctx, hp_after_first, TEST_FPS_SCN_COMBAT_TARGET_HP - TEST_FPS_SCN_COMBAT_DMG_25);
    TEST_CHECK_OK(ctx, fps_combat_apply_damage(game, &dmg, NULL));
    TEST_CHECK_U32_EQ(ctx, game->monsters[TEST_FPS_SCN_COMBAT_U32_ZERO].health, hp_after_first);
    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static const TestCaseDesc CASES[] = {
    { TEST_FPS_SCN_COMBAT_CASE_GLOCK, test_glock_single_shot },
    { TEST_FPS_SCN_COMBAT_CASE_BURST, test_ak_burst_recoil },
    { TEST_FPS_SCN_COMBAT_CASE_SHOTGUN, test_shotgun_pellets_kill },
    { TEST_FPS_SCN_COMBAT_CASE_COVER, test_wall_cover_occlusion },
    { TEST_FPS_SCN_COMBAT_CASE_RELOAD_CANCEL, test_reload_cancel_matrix },
    { TEST_FPS_SCN_COMBAT_CASE_DUPLICATE_SHOT, test_duplicate_shot_safety }
};

void test_fps_scenarios_combat_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_FPS_SCN_COMBAT_SUITE,
        .cases = CASES,
        .case_count = sizeof(CASES) / sizeof(CASES[INDEX_FIRST])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
