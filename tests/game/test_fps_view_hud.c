#include "game/test_fps_view_hud.h"
#include "fixtures/fixture_fps_game.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_player.h"
#include "game/dungeon_font.h"
#include "game/fps_view_hud.h"
#include "game/fps_weapon.h"
#include "game/test_fps_view_hud_defs.h"

static void test_fps_view_hud_draw_case(TestCaseContext *ctx)
{
    uint32_t pixels[TEST_HUD_TEST_PIXELS] = {0};
    fps_view_hud_draw_crosshair(pixels, TEST_HUD_TEST_DIM, TEST_HUD_TEST_DIM, false);
    fps_view_hud_draw_crosshair(pixels, TEST_HUD_TEST_DIM, TEST_HUD_TEST_DIM, true);
    TEST_CHECK_TRUE(ctx, pixels[(TEST_HUD_TEST_DIM / U32_TWO) * TEST_HUD_TEST_DIM + TEST_HUD_TEST_DIM / U32_TWO + FPS_VIEW_CROSSHAIR_GAP] != U32_ZERO);

    FpsPlayer player;
    Vec3 spawn = {FPS_VIEW_F32_ZERO, FPS_VIEW_F32_ZERO, FPS_VIEW_F32_ZERO};
    TEST_CHECK_OK(ctx, fps_player_init(&player, spawn));

    FpsWeaponInventory weapons;
    TEST_CHECK_OK(ctx, fixture_fps_weapon_init(&weapons));

    fps_view_hud_draw_status(pixels, TEST_HUD_TEST_DIM, TEST_HUD_TEST_DIM, &player, &weapons, TEST_HUD_SCORE_SAMPLE, TEST_HUD_KILLS_SAMPLE, NULL);
    fps_view_hud_draw_banner(pixels, TEST_HUD_TEST_DIM, TEST_HUD_TEST_DIM, true, false, NULL);
    fps_view_hud_draw_banner(pixels, TEST_HUD_TEST_DIM, TEST_HUD_TEST_DIM, false, true, NULL);
    fps_view_hud_draw_banner(pixels, TEST_HUD_TEST_DIM, TEST_HUD_TEST_DIM, false, false, NULL);
    fps_view_hud_draw_pause_menu(pixels, TEST_HUD_TEST_DIM, TEST_HUD_TEST_DIM, NULL);

    uint32_t layout[TEST_HUD_LAYOUT_WIDTH * TEST_HUD_LAYOUT_HEIGHT] = {0};
    FpsHudTexts texts = {0};
    texts.is_loaded = true;
    memcpy(texts.values[FPS_HUD_STAND], TEST_HUD_STANCE_LABEL, sizeof(TEST_HUD_STANCE_LABEL));
    fps_view_hud_draw_status(layout, TEST_HUD_LAYOUT_WIDTH, TEST_HUD_LAYOUT_HEIGHT, &player, &weapons, U32_ZERO, U32_ZERO, &texts);
    uint32_t label_pixels = U32_ZERO;
    uint32_t label_top = FPS_VIEW_HUD_MARGIN + FPS_VIEW_HUD_TXT_NAME_Y;
    uint32_t label_left = FPS_VIEW_HUD_MARGIN + FPS_VIEW_HUD_TXT_STANCE_X;
    for (uint32_t row = label_top; row < label_top + (uint32_t)DUNGEON_FONT_CHAR_HEIGHT; row += U32_ONE) {
        for (uint32_t column = label_left; column < label_left + (uint32_t)DUNGEON_FONT_CHAR_WIDTH; column += U32_ONE) {
            if (layout[row * TEST_HUD_LAYOUT_WIDTH + column] == FPS_VIEW_COLOR_STANCE_STAND) { label_pixels += U32_ONE; }
        }
    }
    TEST_CHECK_TRUE(ctx, label_pixels > U32_ZERO);
}

static void test_fps_view_hud_null_guards_case(TestCaseContext *ctx)
{
    fps_view_hud_draw_crosshair(NULL, U32_ZERO, U32_ZERO, false);
    fps_view_hud_draw_status(NULL, U32_ZERO, U32_ZERO, NULL, NULL, U32_ZERO, U32_ZERO, NULL);
    fps_view_hud_draw_enemy_health(NULL, NULL, NULL, vec3_zero(), U32_ZERO, U32_ZERO);
    fps_view_hud_draw_banner(NULL, U32_ZERO, U32_ZERO, false, false, NULL);
    fps_view_hud_draw_pause_menu(NULL, U32_ZERO, U32_ZERO, NULL);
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
