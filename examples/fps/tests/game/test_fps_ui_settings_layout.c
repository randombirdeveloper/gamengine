#include "game/test_fps_ui_settings_layout.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_ui_settings_layout.h"
#include "game/test_fps_input_settings_defs.h"
#include "game/test_fps_ui_settings_layout_defs.h"

static void test_layout(TestCaseContext *ctx)
{
    FpsUiSettingsView view = CORE_ZERO_INIT;
    TEST_CHECK_RESULT(ctx, fps_ui_settings_layout(NULL, FLOAT_ZERO, FLOAT_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, fps_ui_settings_view_init(&view, NULL));
    TEST_CHECK_OK(ctx, fps_ui_settings_view_set_tab(&view, FPS_SETTINGS_TAB_CONTROLS));
    TEST_CHECK_OK(ctx, fps_ui_settings_layout(&view, TEST_INPUT_SETTINGS_CANVAS_WIDTH, TEST_INPUT_SETTINGS_CANVAS_HEIGHT));
    for (uint32_t row = U32_ZERO; row < view.row_count; row += U32_ONE) {
        TEST_CHECK_TRUE(ctx, view.row_rects[row].height > FLOAT_ZERO);
        TEST_CHECK_TRUE(ctx, view.row_rects[row].y + view.row_rects[row].height < view.back_btn_rect.y);
    }
    TEST_CHECK_OK(ctx, fps_ui_settings_view_adjust_right(&view));
    TEST_CHECK_FALSE(ctx, view.is_dirty);
    TEST_CHECK_OK(ctx, fps_ui_settings_layout(&view, FLOAT_ZERO, FLOAT_ZERO));
}

void test_fps_ui_settings_layout_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_SETTINGS_LAYOUT_CASE, test_layout}};
    TestSuiteDesc suite = {TEST_SETTINGS_LAYOUT_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
