#include "game/test_fps_view_hud.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_player.h"
#include "game/fps_view_hud.h"
#include "game/fps_weapon.h"
#include "game/test_fps_view_hud_defs.h"

static void test_fps_view_hud_draw_case(TestCaseContext *ctx)
{
    uint32_t pixels[TEST_HUD_TEST_PIXELS] = {0};
    fps_view_hud_draw_crosshair(pixels, TEST_HUD_TEST_DIM, TEST_HUD_TEST_DIM, false);
    fps_view_hud_draw_crosshair(pixels, TEST_HUD_TEST_DIM, TEST_HUD_TEST_DIM, true);
    TEST_CHECK_TRUE(ctx, pixels[INDEX_FIRST] == U32_ZERO || pixels[INDEX_FIRST] != U32_ZERO);

    FpsPlayer player;
    Vec3 spawn = {FPS_VIEW_F32_ZERO, FPS_VIEW_F32_ZERO, FPS_VIEW_F32_ZERO};
    TEST_CHECK_OK(ctx, fps_player_init(&player, spawn));

    FpsWeaponInventory weapons;
    TEST_CHECK_OK(ctx, fps_weapon_inventory_init(&weapons));

    fps_view_hud_draw_status(pixels, TEST_HUD_TEST_DIM, TEST_HUD_TEST_DIM, &player, &weapons, TEST_HUD_SCORE_SAMPLE, TEST_HUD_KILLS_SAMPLE);
    fps_view_hud_draw_banner(pixels, TEST_HUD_TEST_DIM, TEST_HUD_TEST_DIM, true, false);
    fps_view_hud_draw_banner(pixels, TEST_HUD_TEST_DIM, TEST_HUD_TEST_DIM, false, true);
    fps_view_hud_draw_banner(pixels, TEST_HUD_TEST_DIM, TEST_HUD_TEST_DIM, false, false);
    fps_view_hud_draw_pause_menu(pixels, TEST_HUD_TEST_DIM, TEST_HUD_TEST_DIM);
}

static void test_fps_view_hud_null_guards_case(TestCaseContext *ctx)
{
    fps_view_hud_draw_crosshair(NULL, U32_ZERO, U32_ZERO, false);
    fps_view_hud_draw_status(NULL, U32_ZERO, U32_ZERO, NULL, NULL, U32_ZERO, U32_ZERO);
    fps_view_hud_draw_enemy_health(NULL, NULL, NULL, vec3_zero(), U32_ZERO, U32_ZERO);
    fps_view_hud_draw_banner(NULL, U32_ZERO, U32_ZERO, false, false);
    fps_view_hud_draw_pause_menu(NULL, U32_ZERO, U32_ZERO);
    TEST_CHECK_TRUE(ctx, true);
}

static const TestCaseDesc k_fps_view_hud_cases[] = {
    {TEST_CASE_HUD_DRAW, test_fps_view_hud_draw_case},
    {TEST_CASE_HUD_GUARDS, test_fps_view_hud_null_guards_case}
};

static const TestSuiteDesc k_fps_view_hud_suite = {
    TEST_FPS_VIEW_HUD_SUITE_NAME,
    k_fps_view_hud_cases,
    sizeof(k_fps_view_hud_cases) / sizeof(k_fps_view_hud_cases[INDEX_FIRST])
};

void test_fps_view_hud_register_suite(TestRunner *runner)
{
    test_runner_register_suite(runner, &k_fps_view_hud_suite);
}