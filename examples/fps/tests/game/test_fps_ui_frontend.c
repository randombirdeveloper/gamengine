#include "game/test_fps_ui_frontend.h"
#include <math.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_ui_frontend.h"
#include "game/test_fps_ui_frontend_defs.h"

static void test_frontend(TestCaseContext *ctx)
{
    FpsUiMenu menu = CORE_ZERO_INIT;
    TEST_CHECK_OK(ctx, fps_ui_menu_init(&menu));
    TEST_CHECK_RESULT(ctx, fps_ui_frontend_layout(NULL, FLOAT_ZERO, FLOAT_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_frontend_layout(&menu, NAN, FLOAT_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    UiWidgetTree tree = CORE_ZERO_INIT;
    TEST_CHECK_OK(ctx, ui_widget_tree_init(&tree, ctx->allocator, NULL));
    FpsUiMenuDrawContext context = CORE_ZERO_INIT;
    static const Vec2 sizes[] = TEST_FRONTEND_SIZES;
    static const FpsMenuScreen screens[] = TEST_FRONTEND_SCREENS;
    for (size_t size = INDEX_FIRST; size < sizeof(sizes) / sizeof(sizes[INDEX_FIRST]); size += INDEX_STEP) {
        for (size_t screen = INDEX_FIRST; screen < sizeof(screens) / sizeof(screens[INDEX_FIRST]); screen += INDEX_STEP) {
            TEST_CHECK_OK(ctx, fps_ui_menu_set_screen(&menu, screens[screen]));
            if (screens[screen] == FPS_MENU_SCREEN_PAUSE) {
                TEST_CHECK_U32_EQ(ctx, (uint32_t)menu.items[menu.item_count - U32_ONE].action, (uint32_t)FPS_MENU_ACTION_OPEN_SAVE_SLOTS);
            }
            TEST_CHECK_OK(ctx, fps_ui_menu_layout(&menu, sizes[size].x, sizes[size].y));
            for (uint32_t item = U32_ZERO; item < menu.item_count; item += U32_ONE) {
                UiRect rect = menu.items[item].rect;
                TEST_CHECK_TRUE(ctx, rect.width > FLOAT_ZERO && rect.height > FLOAT_ZERO);
                TEST_CHECK_TRUE(ctx, rect.x >= FLOAT_ZERO && rect.y >= FLOAT_ZERO);
                TEST_CHECK_TRUE(ctx, rect.x + rect.width <= sizes[size].x && rect.y + rect.height <= sizes[size].y);
                TEST_CHECK_OK(ctx, fps_ui_menu_on_mouse_move(&menu, rect.x + rect.width * TEST_FRONTEND_HALF, rect.y + rect.height * TEST_FRONTEND_HALF));
                TEST_CHECK_U32_EQ(ctx, (uint32_t)menu.hovered_index, item);
            }
            ui_widget_tree_begin_frame(&tree);
            TEST_CHECK_OK(ctx, fps_ui_frontend_build(&menu, &tree, &context));
            TEST_CHECK_TRUE(ctx, tree.widget_count > U32_ZERO);
        }
    }
    TEST_CHECK_RESULT(ctx, fps_ui_frontend_build(NULL, &tree, &context), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_frontend_build(&menu, NULL, &context), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_frontend_build(&menu, &tree, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, ui_widget_tree_cleanup(&tree));
}

void test_fps_ui_frontend_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_FRONTEND_CASE, test_frontend}};
    TestSuiteDesc suite = {TEST_FRONTEND_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
