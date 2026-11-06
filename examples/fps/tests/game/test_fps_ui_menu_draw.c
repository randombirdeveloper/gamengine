#include "game/test_fps_ui_menu_draw.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"
#include "framework/test_runner.h"
#include "game/fps_ui_menu.h"
#include "game/fps_ui_menu_draw.h"
#include "game/test_fps_ui_menu_draw_defs.h"
#include "ui/ui_widget_tree.h"

static void test_menu_draw_invalid_args(TestCaseContext *ctx)
{
    FpsUiMenu menu = {0};
    UiWidgetTree tree = {0};
    FpsUiMenuDrawContext draw_ctx = {0};
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_ui_menu_draw_build_widgets(NULL, &tree, &draw_ctx)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_ui_menu_draw_build_widgets(&menu, NULL, &draw_ctx)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_ui_menu_draw_build_widgets(&menu, &tree, NULL)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_ui_menu_draw_build_widgets(&menu, &tree, &draw_ctx)));
}

static void test_menu_draw_screens(TestCaseContext *ctx)
{
    Allocator *allocator = ctx->allocator;
    FpsUiMenu menu = {0};
    TEST_CHECK_OK(ctx, fps_ui_menu_init(&menu));
    TEST_CHECK_OK(ctx, fps_ui_menu_set_screen(&menu, FPS_MENU_SCREEN_PAUSE));
    TEST_CHECK_OK(ctx, fps_ui_menu_layout(&menu, TEST_FPS_UI_MENU_DRAW_CANVAS_W, TEST_FPS_UI_MENU_DRAW_CANVAS_H));

    UiWidgetTree tree = {0};
    TEST_CHECK_OK(ctx, ui_widget_tree_init(&tree, allocator, NULL));

    FpsUiMenuDrawContext draw_ctx = {0};
    draw_ctx.white_texture = RHI_TEXTURE_HANDLE_INVALID;

    TEST_CHECK_OK(ctx, fps_ui_menu_draw_build_widgets(&menu, &tree, &draw_ctx));
    TEST_CHECK_TRUE(ctx, tree.widget_count > U32_ZERO);

    ui_widget_tree_clear(&tree);
    TEST_CHECK_OK(ctx, fps_ui_menu_set_screen(&menu, FPS_MENU_SCREEN_HELP));
    TEST_CHECK_OK(ctx, fps_ui_menu_layout(&menu, TEST_FPS_UI_MENU_DRAW_CANVAS_W, TEST_FPS_UI_MENU_DRAW_CANVAS_H));
    TEST_CHECK_OK(ctx, fps_ui_menu_draw_build_widgets(&menu, &tree, &draw_ctx));
    TEST_CHECK_TRUE(ctx, tree.widget_count > U32_ZERO);

    ui_widget_tree_clear(&tree);
    TEST_CHECK_OK(ctx, fps_ui_menu_set_screen(&menu, FPS_MENU_SCREEN_GAME_OVER));
    TEST_CHECK_OK(ctx, fps_ui_menu_layout(&menu, TEST_FPS_UI_MENU_DRAW_CANVAS_W, TEST_FPS_UI_MENU_DRAW_CANVAS_H));
    TEST_CHECK_OK(ctx, fps_ui_menu_draw_build_widgets(&menu, &tree, &draw_ctx));
    TEST_CHECK_TRUE(ctx, tree.widget_count > U32_ZERO);

    ui_widget_tree_cleanup(&tree);
}

void test_fps_ui_menu_draw_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        { TEST_FPS_UI_MENU_DRAW_CASE_INVALID, test_menu_draw_invalid_args },
        { TEST_FPS_UI_MENU_DRAW_CASE_SCREENS, test_menu_draw_screens }
    };
    TestSuiteDesc suite = {
        .suite_name = TEST_FPS_UI_MENU_DRAW_SUITE,
        .cases = cases,
        .case_count = sizeof(cases) / sizeof(cases[INDEX_FIRST])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
