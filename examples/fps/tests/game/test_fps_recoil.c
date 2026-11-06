#include "game/test_fps_recoil.h"
#include <math.h>
#include "core/core_defs.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_defs.h"
#include "game/fps_game.h"
#include "game/fps_player.h"
#include "game/fps_recoil.h"
#include "game/fps_recoil_defs.h"
#include "game/fps_weapon.h"
#include "game/fps_weapon_defs.h"
#include "game/test_fps_recoil_defs.h"

static void test_climb(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    FpsWeaponProfile *ak = &game->weapons.settings.weapons[FPS_WEAPON_AK47];
    FpsRecoilState recoil = {0};
    TEST_CHECK_OK(ctx, fps_recoil_init(&recoil));
    TEST_CHECK_OK(ctx, fps_recoil_on_shot(&recoil, ak, FPS_WEAPON_AK47, &game->player));
    TEST_CHECK_TRUE(ctx, recoil.pitch_degrees > FLOAT_ZERO);
    TEST_CHECK_U32_EQ(ctx, recoil.shot_count_in_burst, U32_ONE);
    for (uint32_t i = U32_ONE; i < TEST_FPS_RECOIL_BURST_SHOTS; i += U32_ONE) {
        TEST_CHECK_OK(ctx, fps_recoil_on_shot(&recoil, ak, FPS_WEAPON_AK47, &game->player));
    }
    TEST_CHECK_TRUE(ctx, recoil.pitch_degrees <= ak->recoil_limit_degrees + TEST_FPS_RECOIL_STANCE_EPSILON);
    TEST_CHECK_U32_EQ(ctx, recoil.shot_count_in_burst, TEST_FPS_RECOIL_BURST_SHOTS);
    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static void test_knife(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    FpsWeaponProfile *knife = &game->weapons.settings.weapons[FPS_WEAPON_KNIFE];
    FpsRecoilState recoil = {0};
    TEST_CHECK_OK(ctx, fps_recoil_init(&recoil));
    TEST_CHECK_OK(ctx, fps_recoil_on_shot(&recoil, knife, FPS_WEAPON_KNIFE, &game->player));
    TEST_CHECK_TRUE(ctx, fabsf(recoil.pitch_degrees) <= TEST_FPS_RECOIL_STANCE_EPSILON);
    TEST_CHECK_TRUE(ctx, fabsf(recoil.yaw_degrees) <= TEST_FPS_RECOIL_STANCE_EPSILON);
    TEST_CHECK_TRUE(ctx, fabsf(recoil.current_spread_degrees) <= TEST_FPS_RECOIL_STANCE_EPSILON);
    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static void test_stance_move(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    FpsWeaponProfile *ak = &game->weapons.settings.weapons[FPS_WEAPON_AK47];
    FpsRecoilState recoil = {0};
    TEST_CHECK_OK(ctx, fps_recoil_init(&recoil));
    game->player.stance = FPS_STANCE_STAND;
    game->player.is_grounded = true;
    game->player.is_moving = false;
    game->player.is_sprinting = false;
    float stand_spread = fps_recoil_compute_effective_spread(&recoil, ak, &game->player);
    game->player.stance = FPS_STANCE_CROUCH;
    float crouch_spread = fps_recoil_compute_effective_spread(&recoil, ak, &game->player);
    game->player.stance = FPS_STANCE_PRONE;
    float prone_spread = fps_recoil_compute_effective_spread(&recoil, ak, &game->player);
    TEST_CHECK_TRUE(ctx, prone_spread < crouch_spread);
    TEST_CHECK_TRUE(ctx, crouch_spread < stand_spread);
    game->player.stance = FPS_STANCE_STAND;
    game->player.is_moving = true;
    float walk_spread = fps_recoil_compute_effective_spread(&recoil, ak, &game->player);
    TEST_CHECK_TRUE(ctx, walk_spread > stand_spread);
    game->player.is_sprinting = true;
    float sprint_spread = fps_recoil_compute_effective_spread(&recoil, ak, &game->player);
    TEST_CHECK_TRUE(ctx, sprint_spread > walk_spread);
    game->player.is_grounded = false;
    float air_spread = fps_recoil_compute_effective_spread(&recoil, ak, &game->player);
    TEST_CHECK_TRUE(ctx, air_spread > sprint_spread);
    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static void test_slot_switch(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    FpsWeaponProfile *ak = &game->weapons.settings.weapons[FPS_WEAPON_AK47];
    TEST_CHECK_OK(ctx, fps_recoil_on_shot(&game->weapons.recoil, ak, FPS_WEAPON_AK47, &game->player));
    game->weapons.slots[FPS_WEAPON_AK47].fire_timer = ak->fire_interval_seconds;
    game->weapons.slots[FPS_WEAPON_AK47].is_reloading = true;
    game->weapons.slots[FPS_WEAPON_AK47].reload_timer = ak->reload_seconds;
    TEST_CHECK_TRUE(ctx, game->weapons.recoil.pitch_degrees > FLOAT_ZERO);
    uint32_t switch_audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_weapon_switch_slot(&game->weapons, FPS_WEAPON_GLOCK, &switch_audio));
    TEST_CHECK_TRUE(ctx, game->weapons.slots[FPS_WEAPON_AK47].fire_timer > FLOAT_ZERO);
    TEST_CHECK_FALSE(ctx, game->weapons.slots[FPS_WEAPON_AK47].is_reloading);
    TEST_CHECK_TRUE(ctx, fabsf(game->weapons.recoil.pitch_degrees) <= TEST_FPS_RECOIL_STANCE_EPSILON);
    TEST_CHECK_TRUE(ctx, fabsf(game->weapons.recoil.yaw_degrees) <= TEST_FPS_RECOIL_STANCE_EPSILON);
    TEST_CHECK_U32_EQ(ctx, game->weapons.recoil.shot_count_in_burst, U32_ZERO);
    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static void test_deterministic(TestCaseContext *ctx)
{
    Vec2 off_a1 = fps_recoil_compute_pellet_spread_offset(TEST_FPS_RECOIL_SHOT_ID_A,
        FPS_WEAPON_SHOTGUN, TEST_FPS_RECOIL_PELLET_ONE, TEST_FPS_RECOIL_PELLET_COUNT_EIGHT, TEST_FPS_RECOIL_SPREAD_RAD);
    Vec2 off_a2 = fps_recoil_compute_pellet_spread_offset(TEST_FPS_RECOIL_SHOT_ID_A,
        FPS_WEAPON_SHOTGUN, TEST_FPS_RECOIL_PELLET_ONE, TEST_FPS_RECOIL_PELLET_COUNT_EIGHT, TEST_FPS_RECOIL_SPREAD_RAD);
    TEST_CHECK_TRUE(ctx, fabsf(off_a1.x - off_a2.x) <= TEST_FPS_RECOIL_STANCE_EPSILON);
    TEST_CHECK_TRUE(ctx, fabsf(off_a1.y - off_a2.y) <= TEST_FPS_RECOIL_STANCE_EPSILON);
    Vec2 off_b = fps_recoil_compute_pellet_spread_offset(TEST_FPS_RECOIL_SHOT_ID_B,
        FPS_WEAPON_SHOTGUN, TEST_FPS_RECOIL_PELLET_SEVEN, TEST_FPS_RECOIL_PELLET_COUNT_EIGHT, TEST_FPS_RECOIL_SPREAD_RAD);
    TEST_CHECK_TRUE(ctx, fabsf(off_a1.x - off_b.x) > TEST_FPS_RECOIL_STANCE_EPSILON ||
        fabsf(off_a1.y - off_b.y) > TEST_FPS_RECOIL_STANCE_EPSILON);
    Vec2 center = fps_recoil_compute_pellet_spread_offset(TEST_FPS_RECOIL_SHOT_ID_A,
        FPS_WEAPON_SHOTGUN, TEST_FPS_RECOIL_PELLET_ZERO, TEST_FPS_RECOIL_PELLET_COUNT_EIGHT, TEST_FPS_RECOIL_SPREAD_RAD);
    TEST_CHECK_TRUE(ctx, fabsf(center.x) <= TEST_FPS_RECOIL_STANCE_EPSILON);
    TEST_CHECK_TRUE(ctx, fabsf(center.y) <= TEST_FPS_RECOIL_STANCE_EPSILON);
}

static void test_recovery(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    FpsWeaponProfile *ak = &game->weapons.settings.weapons[FPS_WEAPON_AK47];
    FpsRecoilState recoil = {0};
    TEST_CHECK_OK(ctx, fps_recoil_init(&recoil));
    for (uint32_t i = U32_ZERO; i < TEST_FPS_RECOIL_TEN_SHOTS; i += U32_ONE) {
        TEST_CHECK_OK(ctx, fps_recoil_on_shot(&recoil, ak, FPS_WEAPON_AK47, &game->player));
    }
    float pitch_before = recoil.pitch_degrees;
    TEST_CHECK_OK(ctx, fps_recoil_update(&recoil, ak, TEST_FPS_RECOIL_TINY_DT));
    TEST_CHECK_TRUE(ctx, recoil.pitch_degrees < pitch_before);
    TEST_CHECK_OK(ctx, fps_recoil_update(&recoil, ak, TEST_FPS_RECOIL_LONG_RECOVERY_SECS));
    TEST_CHECK_TRUE(ctx, fabsf(recoil.pitch_degrees) <= TEST_FPS_RECOIL_STANCE_EPSILON);
    TEST_CHECK_TRUE(ctx, fabsf(recoil.yaw_degrees) <= TEST_FPS_RECOIL_STANCE_EPSILON);
    TEST_CHECK_U32_EQ(ctx, recoil.shot_count_in_burst, U32_ZERO);
    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static void test_crosshair(TestCaseContext *ctx)
{
    int32_t gap_zero = fps_recoil_crosshair_gap(FLOAT_ZERO);
    TEST_CHECK_TRUE(ctx, gap_zero == FPS_RECOIL_CROSSHAIR_BASE_GAP);
    int32_t gap_mid = fps_recoil_crosshair_gap(TEST_FPS_RECOIL_SPREAD_DEG);
    TEST_CHECK_TRUE(ctx, gap_mid > gap_zero);
    int32_t gap_max = fps_recoil_crosshair_gap(TEST_FPS_RECOIL_HUGE_SPREAD);
    TEST_CHECK_TRUE(ctx, gap_max <= FPS_RECOIL_CROSSHAIR_MAX_GAP);
}

static void test_invalid(TestCaseContext *ctx)
{
    FpsRecoilState recoil = {0};
    TEST_CHECK_RESULT(ctx, fps_recoil_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_recoil_reset(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_recoil_on_shot(NULL, NULL, U32_ZERO, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_recoil_on_shot(&recoil, NULL, U32_ZERO, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_recoil_update(NULL, NULL, FLOAT_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_recoil_update(&recoil, NULL, FLOAT_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(ctx, fabsf(fps_recoil_compute_effective_spread(NULL, NULL, NULL)) <= TEST_FPS_RECOIL_STANCE_EPSILON);
}

static void test_profiles_distinct(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    FpsWeaponSettings *s = &game->weapons.settings;
    FpsRecoilState r_ak = {0};
    FpsRecoilState r_p90 = {0};
    FpsRecoilState r_glock = {0};
    FpsRecoilState r_shot = {0};
    FpsRecoilState r_snip = {0};
    TEST_CHECK_OK(ctx, fps_recoil_init(&r_ak));
    TEST_CHECK_OK(ctx, fps_recoil_init(&r_p90));
    TEST_CHECK_OK(ctx, fps_recoil_init(&r_glock));
    TEST_CHECK_OK(ctx, fps_recoil_init(&r_shot));
    TEST_CHECK_OK(ctx, fps_recoil_init(&r_snip));
    TEST_CHECK_OK(ctx, fps_recoil_on_shot(&r_ak, &s->weapons[FPS_WEAPON_AK47], FPS_WEAPON_AK47, &game->player));
    TEST_CHECK_OK(ctx, fps_recoil_on_shot(&r_p90, &s->weapons[FPS_WEAPON_P90], FPS_WEAPON_P90, &game->player));
    TEST_CHECK_OK(ctx, fps_recoil_on_shot(&r_glock, &s->weapons[FPS_WEAPON_GLOCK], FPS_WEAPON_GLOCK, &game->player));
    TEST_CHECK_OK(ctx, fps_recoil_on_shot(&r_shot, &s->weapons[FPS_WEAPON_SHOTGUN], FPS_WEAPON_SHOTGUN, &game->player));
    TEST_CHECK_OK(ctx, fps_recoil_on_shot(&r_snip, &s->weapons[FPS_WEAPON_SNIPER], FPS_WEAPON_SNIPER, &game->player));
    TEST_CHECK_TRUE(ctx, r_p90.pitch_degrees < r_ak.pitch_degrees);
    TEST_CHECK_TRUE(ctx, r_ak.pitch_degrees < r_shot.pitch_degrees);
    TEST_CHECK_TRUE(ctx, r_shot.pitch_degrees < r_snip.pitch_degrees);
    TEST_CHECK_TRUE(ctx, fabsf(r_snip.yaw_degrees) > TEST_FPS_RECOIL_STANCE_EPSILON);
    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

void test_fps_recoil_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_FPS_RECOIL_CASE_CLIMB, test_climb},
        {TEST_FPS_RECOIL_CASE_KNIFE, test_knife},
        {TEST_FPS_RECOIL_CASE_STANCE_MOVE, test_stance_move},
        {TEST_FPS_RECOIL_CASE_SLOT_SWITCH, test_slot_switch},
        {TEST_FPS_RECOIL_CASE_DETERMINISTIC, test_deterministic},
        {TEST_FPS_RECOIL_CASE_RECOVERY, test_recovery},
        {TEST_FPS_RECOIL_CASE_CROSSHAIR, test_crosshair},
        {TEST_FPS_RECOIL_CASE_INVALID, test_invalid},
        {TEST_FPS_RECOIL_CASE_PROFILES, test_profiles_distinct}
    };
    TestSuiteDesc suite = {TEST_FPS_RECOIL_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
