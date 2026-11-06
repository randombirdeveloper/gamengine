#include "game/test_fps_ui_settings_view_draw.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "framework/test_runner.h"
#include "game/fps_ui_settings_view.h"
#include "game/fps_ui_settings_view_draw.h"
#include "game/test_fps_ui_settings_view_draw_defs.h"

static void test_draw_build_all_tabs(TestCaseContext *ctx)
{
    FpsUiSettingsView view = {0};
    TEST_CHECK_OK(ctx, fps_ui_settings_view_init(&view, NULL));
    TEST_CHECK_OK(ctx, fps_ui_settings_view_layout(&view, TEST_DRAW_VIEW_W, TEST_DRAW_VIEW_H));

    UiWidgetTree tree = {0};
    TEST_CHECK_OK(ctx, ui_widget_tree_init(&tree, ctx->allocator, NULL));

    RhiTextureHandle white = { .slot_index = U32_ONE, .generation = U32_ONE };
    FpsUiMenuDrawContext mctx = {
        .white_texture = white,
        .font_texture_regular = white,
        .font_regular = NULL,
        .texts = NULL,
        .action_map = NULL,
        .i18n = NULL
    };

    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_ui_settings_view_draw_build_widgets(NULL, &tree, &mctx)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_ui_settings_view_draw_build_widgets(&view, NULL, &mctx)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_ui_settings_view_draw_build_widgets(&view, &tree, NULL)));

    for (uint32_t t = U32_ZERO; t < FPS_SETTINGS_TAB_COUNT; t += U32_ONE) {
        TEST_CHECK_OK(ctx, fps_ui_settings_view_set_tab(&view, (FpsSettingsTab)t));
        TEST_CHECK_OK(ctx, fps_ui_settings_view_draw_build_widgets(&view, &tree, &mctx));
        TEST_CHECK_TRUE(ctx, tree.widget_count > U32_ZERO);
    }

    TEST_CHECK_OK(ctx, ui_widget_tree_cleanup(&tree));
}

void test_fps_ui_settings_view_draw_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        { TEST_FPS_UI_SETTINGS_VIEW_DRAW_CASE_BUILD, test_draw_build_all_tabs }
    };
    TestSuiteDesc suite = {
        .suite_name = TEST_FPS_UI_SETTINGS_VIEW_DRAW_SUITE,
        .cases = cases,
        .case_count = sizeof(cases) / sizeof(cases[INDEX_FIRST])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
